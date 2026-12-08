#!/usr/bin/env python3
"""WD-v3 ONNX interrogator for Taggin (SmilingWolf danbooru tagger).

Emits one JSON object on stdout:
  {"suggestions":[{"tag":"1girl","score":0.97}, ...], "model":"..."}
or {"error":"...", "suggestions":[]}
"""
from __future__ import annotations

import argparse
import csv
import json
import os
import sys
DEFAULT_MODEL_REPO = "SmilingWolf/wd-vit-large-tagger-v3"
MODEL_FILENAME = "model.onnx"
LABEL_FILENAME = "selected_tags.csv"
RATING_CATEGORY = 9


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def normalize_tag_name(name: str) -> str:
    """Map WD label names to Taggin underscore form."""
    tag = (name or "").strip()
    if not tag:
        return ""
    return tag.replace(" ", "_")


def ensure_model_files(model_repo: str, model_dir: str) -> tuple[str, str]:
    os.makedirs(model_dir, exist_ok=True)
    onnx_path = os.path.join(model_dir, MODEL_FILENAME)
    csv_path = os.path.join(model_dir, LABEL_FILENAME)
    if os.path.isfile(onnx_path) and os.path.isfile(csv_path):
        return onnx_path, csv_path

    try:
        from huggingface_hub import hf_hub_download
    except ImportError as exc:
        raise RuntimeError(
            "huggingface_hub is required to download WD models. "
            "pip install -r scripts/taggin_wd/requirements.txt"
        ) from exc

    csv_path = hf_hub_download(
        repo_id=model_repo,
        filename=LABEL_FILENAME,
        local_dir=model_dir,
        local_dir_use_symlinks=False,
    )
    onnx_path = hf_hub_download(
        repo_id=model_repo,
        filename=MODEL_FILENAME,
        local_dir=model_dir,
        local_dir_use_symlinks=False,
    )
    return onnx_path, csv_path


def load_labels(csv_path: str) -> tuple[list[str], list[int]]:
    names: list[str] = []
    categories: list[int] = []
    with open(csv_path, encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        for row in reader:
            raw_name = str(row.get("name", "")).strip()
            tag = normalize_tag_name(raw_name)
            if not tag:
                continue
            try:
                category = int(row.get("category", "0"))
            except ValueError:
                category = 0
            names.append(tag)
            categories.append(category)
    return names, categories


def prepare_image(image_path: str, target_size: int):
    import numpy as np
    from PIL import Image

    image = Image.open(image_path).convert("RGBA")
    canvas = Image.new("RGBA", image.size, (255, 255, 255, 255))
    canvas.alpha_composite(image)
    image = canvas.convert("RGB")

    max_dim = max(image.size)
    pad_left = (max_dim - image.size[0]) // 2
    pad_top = (max_dim - image.size[1]) // 2
    padded = Image.new("RGB", (max_dim, max_dim), (255, 255, 255))
    padded.paste(image, (pad_left, pad_top))
    if max_dim != target_size:
        padded = padded.resize((target_size, target_size), Image.BICUBIC)

    arr = np.asarray(padded, dtype=np.float32)[:, :, ::-1]
    return np.expand_dims(arr, axis=0)


def interrogate(
    image_path: str,
    model_repo: str,
    model_dir: str,
    threshold: float,
    include_ratings: bool,
) -> dict:
    if not os.path.isfile(image_path):
        return {"error": f"image not found: {image_path}", "suggestions": []}

    onnx_path, csv_path = ensure_model_files(model_repo, model_dir)
    tag_names, categories = load_labels(csv_path)
    if not tag_names:
        return {"error": f"no labels in {csv_path}", "suggestions": []}

    import onnxruntime as ort

    session = ort.InferenceSession(
        onnx_path,
        providers=["CUDAExecutionProvider", "CPUExecutionProvider"],
    )
    _, height, width, _ = session.get_inputs()[0].shape
    target_size = int(height) if isinstance(height, int) else 448
    if target_size <= 0:
        target_size = 448

    image_batch = prepare_image(image_path, target_size)
    input_name = session.get_inputs()[0].name
    output_name = session.get_outputs()[0].name
    preds = session.run([output_name], {input_name: image_batch})[0][0]

    suggestions = []
    for index, score in enumerate(preds):
        if index >= len(tag_names):
            break
        if (not include_ratings) and categories[index] == RATING_CATEGORY:
            continue
        f_score = float(score)
        if f_score < threshold:
            continue
        suggestions.append({"tag": tag_names[index], "score": f_score})

    suggestions.sort(key=lambda item: item["score"], reverse=True)
    return {
        "suggestions": suggestions,
        "model": model_repo,
        "threshold": threshold,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Taggin WD-v3 ONNX interrogator")
    parser.add_argument("--image", required=True, help="Path to image file")
    parser.add_argument(
        "--model-repo",
        default=DEFAULT_MODEL_REPO,
        help="Hugging Face model repo id",
    )
    parser.add_argument(
        "--model-dir",
        required=True,
        help="Local directory for model.onnx + selected_tags.csv",
    )
    parser.add_argument(
        "--threshold",
        type=float,
        default=0.35,
        help="Minimum score to include a tag",
    )
    parser.add_argument(
        "--include-ratings",
        action="store_true",
        help="Include rating labels (general/sensitive/…)",
    )
    args = parser.parse_args()

    try:
        payload = interrogate(
            image_path=args.image,
            model_repo=args.model_repo,
            model_dir=args.model_dir,
            threshold=float(args.threshold),
            include_ratings=bool(args.include_ratings),
        )
    except Exception as exc:  # noqa: BLE001 - surface to Taggin JSON
        payload = {"error": str(exc), "suggestions": []}

    emit(payload)
    return 0 if "error" not in payload else 1


if __name__ == "__main__":
    sys.exit(main())
