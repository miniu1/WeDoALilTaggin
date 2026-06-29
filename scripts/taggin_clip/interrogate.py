#!/usr/bin/env python3
"""CLIP zero-shot + manual-tag prototype interrogator for Taggin."""
from __future__ import annotations

import argparse
import json
import os
import sys

from profile_utils import apply_profile_defaults, default_profiles_path


def load_tags(path: str) -> list[str]:
    tags: list[str] = []
    with open(path, encoding="utf-8") as stream:
        for line in stream:
            tag = line.strip()
            if tag:
                tags.append(tag)
    return tags


def load_prompt_bank(path: str) -> dict[str, list[str]]:
    if not path or not os.path.isfile(path):
        return {}
    with open(path, encoding="utf-8") as stream:
        data = json.load(stream)
    if not isinstance(data, dict):
        return {}
    bank: dict[str, list[str]] = {}
    for key, value in data.items():
        if isinstance(value, list):
            bank[key] = [str(v) for v in value if str(v).strip()]
        elif isinstance(value, str) and value.strip():
            bank[key] = [value]
    return bank


def load_exemplar_manifest(path: str) -> dict[str, list[str]]:
    """Group manual image paths by tag from Taggin manifest JSON."""
    if not path or not os.path.isfile(path):
        return {}
    with open(path, encoding="utf-8") as stream:
        data = json.load(stream)
    if not isinstance(data, dict):
        return {}
    by_tag: dict[str, list[str]] = {}
    pairs = data.get("pairs", [])
    if not isinstance(pairs, list):
        return {}
    for item in pairs:
        if not isinstance(item, dict):
            continue
        tag = str(item.get("tag", "")).strip()
        image = str(item.get("image", "")).strip()
        if not tag or not image or not os.path.isfile(image):
            continue
        bucket = by_tag.setdefault(tag, [])
        if image not in bucket:
            bucket.append(image)
    return by_tag


def tag_to_prompts(tag: str, bank: dict[str, list[str]]) -> list[str]:
    if tag in bank and bank[tag]:
        return bank[tag]
    human = tag.replace("_", " ")
    return [
        human,
        f"a photo of {human}",
        f"an image of {human}",
    ]


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def encode_image_paths(model, preprocess, device, paths: list[str]):
    import torch
    from PIL import Image

    tensors = []
    for path in paths:
        image = preprocess(Image.open(path).convert("RGB"))
        tensors.append(image)
    if not tensors:
        return None
    batch = torch.stack(tensors, dim=0).to(device)
    with torch.no_grad():
        features = model.encode_image(batch)
        features = features / features.norm(dim=-1, keepdim=True)
    return features


def prototype_score(image_features, exemplar_features) -> float:
    import torch

    sims = (image_features @ exemplar_features.T).squeeze(0)
    return float(sims.max().item())


def main() -> int:
    parser = argparse.ArgumentParser(description="CLIP tag interrogation for Taggin")
    parser.add_argument("--image", required=True)
    parser.add_argument("--tags-file", required=True)
    parser.add_argument("--prompt-bank", default="")
    parser.add_argument("--manifest", default="", help="Manual tag exemplar manifest JSON")
    parser.add_argument("--lora", default="")
    parser.add_argument("--model", default="ViT-B-32")
    parser.add_argument("--pretrained", default="openai")
    parser.add_argument("--threshold", type=float, default=0.15)
    parser.add_argument(
        "--relative-margin",
        type=float,
        default=0.08,
        help=(
            "After thresholding, drop CLIP tags scoring more than this below "
            "the top tag (reduces cross-tag prototype false positives)."
        ),
    )
    parser.add_argument(
        "--prototype-floor",
        type=float,
        default=0.72,
        help=(
            "Minimum raw prototype similarity for exemplar-backed tags. "
            "Unrelated images often sit ~0.55–0.70 in CLIP space; true matches "
            "are usually higher."
        ),
    )
    parser.add_argument(
        "--ambiguity-spread",
        type=float,
        default=0.05,
        help=(
            "If all exemplar tags' raw prototype scores fall within this spread, "
            "suppress every CLIP suggestion (nothing clearly wins)."
        ),
    )
    parser.add_argument(
        "--profiles-file",
        default="",
        help=(
            "Optional profiles.json path. When set, filter defaults are loaded "
            "for --model before CLI overrides are applied."
        ),
    )
    parser.add_argument("--device", default="cuda")
    parser.add_argument(
        "--debug",
        action="store_true",
        help="Include all CLIP tag scores (including below threshold) in output",
    )
    args = parser.parse_args()

    profiles_path = args.profiles_file or default_profiles_path()
    active_profile = apply_profile_defaults(args, profiles_path)

    if not os.path.isfile(args.image):
        emit({"error": f"Image not found: {args.image}", "suggestions": []})
        return 1
    if not os.path.isfile(args.tags_file):
        emit({"error": f"Tags file not found: {args.tags_file}", "suggestions": []})
        return 1

    tags = load_tags(args.tags_file)
    if not tags:
        emit({"suggestions": []})
        return 0

    try:
        import torch
        import open_clip
        from PIL import Image
    except ImportError as exc:
        emit(
            {
                "error": (
                    f"Missing Python dependency ({exc}). "
                    "Install: pip install torch open_clip_torch pillow"
                ),
                "suggestions": [],
            }
        )
        return 1

    device = args.device
    if device == "cuda" and not torch.cuda.is_available():
        device = "cpu"

    bank = load_prompt_bank(args.prompt_bank)
    exemplars_by_tag = load_exemplar_manifest(args.manifest)

    try:
        model, _, preprocess = open_clip.create_model_and_transforms(
            args.model, pretrained=args.pretrained, device=device
        )
        tokenizer = open_clip.get_tokenizer(args.model)
    except Exception as exc:
        emit({"error": f"Failed to load CLIP model: {exc}", "suggestions": []})
        return 1

    if args.lora and os.path.isfile(args.lora):
        try:
            state = torch.load(args.lora, map_location=device)
            if isinstance(state, dict) and "state_dict" in state:
                model.load_state_dict(state["state_dict"], strict=False)
            elif isinstance(state, dict):
                model.load_state_dict(state, strict=False)
        except Exception as exc:
            emit({"warning": f"LoRA load failed, using base model: {exc}", "suggestions": []})

    model.eval()

    try:
        query = preprocess(Image.open(args.image).convert("RGB")).unsqueeze(0).to(device)
    except Exception as exc:
        emit({"error": f"Failed to open image: {exc}", "suggestions": []})
        return 1

    with torch.no_grad():
        image_features = model.encode_image(query)
        image_features = image_features / image_features.norm(dim=-1, keepdim=True)

    unique_exemplar_paths: list[str] = []
    path_to_index: dict[str, int] = {}
    for paths in exemplars_by_tag.values():
        for path in paths:
            if path not in path_to_index:
                path_to_index[path] = len(unique_exemplar_paths)
                unique_exemplar_paths.append(path)

    exemplar_features = None
    if unique_exemplar_paths:
        exemplar_features = encode_image_paths(
            model, preprocess, device, unique_exemplar_paths
        )

    suggestions = []
    all_scores = []
    proto_by_tag: dict[str, float] = {}

    for tag in tags:
        prompts = tag_to_prompts(tag, bank)
        text = tokenizer(prompts).to(device)
        with torch.no_grad():
            text_features = model.encode_text(text)
            text_features = text_features / text_features.norm(dim=-1, keepdim=True)
            sims = (image_features @ text_features.T).squeeze(0)
            text_score = float(sims.max().item())

        proto_score = 0.0
        exemplar_count = 0
        if tag in exemplars_by_tag and exemplar_features is not None:
            indices = [
                path_to_index[path]
                for path in exemplars_by_tag[tag]
                if path in path_to_index
            ]
            exemplar_count = len(indices)
            if indices:
                tag_features = exemplar_features[indices]
                proto_score = prototype_score(image_features, tag_features)
                proto_by_tag[tag] = proto_score

        all_scores.append(
            {
                "tag": tag,
                "text_score": text_score,
                "prototype_score": proto_score,
                "exemplar_count": exemplar_count,
            }
        )

    exemplar_tags = [
        entry["tag"]
        for entry in all_scores
        if entry["exemplar_count"] > 0
    ]

    ambiguous_cluster = False
    if len(exemplar_tags) >= 2:
        raw_protos = [proto_by_tag[t] for t in exemplar_tags if t in proto_by_tag]
        if raw_protos and (max(raw_protos) - min(raw_protos)) < args.ambiguity_spread:
            ambiguous_cluster = True

    finalized: list[dict] = []
    for entry in all_scores:
        tag = entry["tag"]
        text_score = entry["text_score"]
        proto_score = entry["prototype_score"]
        exemplar_count = entry["exemplar_count"]

        contrastive_score = 0.0
        if exemplar_count > 0 and len(exemplar_tags) >= 2:
            other_max = 0.0
            for other in exemplar_tags:
                if other != tag and other in proto_by_tag:
                    other_max = max(other_max, proto_by_tag[other])
            contrastive_score = proto_score - other_max

        reject_reason = None
        if exemplar_count > 0:
            display_score = proto_score
            if ambiguous_cluster:
                passed = False
                reject_reason = "ambiguous_cluster"
            else:
                passed = proto_score >= args.prototype_floor
                if not passed:
                    reject_reason = "below_prototype_floor"
        else:
            display_score = text_score
            passed = text_score >= args.threshold
            if not passed:
                reject_reason = "below_threshold"

        out_entry = {
            "tag": tag,
            "score": display_score,
            "source": "clip",
            "passed": passed,
        }
        if args.debug:
            out_entry["text_score"] = text_score
            out_entry["prototype_score"] = proto_score
            out_entry["contrastive_score"] = contrastive_score
            out_entry["exemplar_count"] = exemplar_count
            if reject_reason:
                out_entry["reject_reason"] = reject_reason
            if ambiguous_cluster:
                out_entry["ambiguous_cluster"] = True
        finalized.append(out_entry)
        if passed:
            suggestions.append(
                {"tag": tag, "score": display_score, "source": "clip"}
            )

    all_scores = finalized

    suggestions.sort(key=lambda item: item["score"], reverse=True)
    all_scores.sort(key=lambda item: item["score"], reverse=True)

    if suggestions and args.relative_margin > 0.0:
        top_score = suggestions[0]["score"]
        cutoff = top_score - args.relative_margin
        competitive: list[dict] = []
        for item in suggestions:
            if item["score"] >= cutoff:
                competitive.append(item)
            elif args.debug:
                for entry in all_scores:
                    if entry["tag"] == item["tag"]:
                        entry["passed"] = False
                        entry["filtered_by_margin"] = True
                        break
        suggestions = competitive
        if args.debug:
            for entry in all_scores:
                if entry.get("passed"):
                    entry["relative_cutoff"] = cutoff

    payload: dict = {"suggestions": suggestions}
    if args.debug:
        payload["threshold"] = args.threshold
        payload["relative_margin"] = args.relative_margin
        payload["prototype_floor"] = args.prototype_floor
        payload["ambiguity_spread"] = args.ambiguity_spread
        if active_profile:
            payload["profile"] = active_profile.get("profile_name", "")
            if active_profile.get("description"):
                payload["profile_description"] = active_profile["description"]
        if ambiguous_cluster:
            payload["ambiguous_cluster"] = True
        payload["below_threshold"] = [
            item for item in all_scores if not item["passed"]
        ]
        payload["debug_scores"] = all_scores
        payload["exemplar_tags"] = {
            tag: len(paths) for tag, paths in exemplars_by_tag.items()
        }
    emit(payload)
    return 0


if __name__ == "__main__":
    sys.exit(main())
