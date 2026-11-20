#!/usr/bin/env python3
"""Encode tag / query strings to L2-normalized CLIP text embeddings for Taggin."""
from __future__ import annotations

import argparse
import json
import os
import sys


def load_texts(path: str) -> list[str]:
    texts: list[str] = []
    with open(path, encoding="utf-8") as stream:
        for line in stream:
            text = line.strip()
            if text:
                texts.append(text)
    return texts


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


def text_to_prompts(text: str, bank: dict[str, list[str]]) -> list[str]:
    if text in bank and bank[text]:
        return bank[text]
    human = text.replace("_", " ")
    return [
        human,
        f"a photo of {human}",
        f"an image of {human}",
    ]


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="CLIP text embeddings for Taggin similarity search"
    )
    parser.add_argument("--texts-file", required=True)
    parser.add_argument("--prompt-bank", default="")
    parser.add_argument("--model", default="ViT-B-32")
    parser.add_argument("--pretrained", default="openai")
    parser.add_argument("--lora", default="")
    parser.add_argument("--device", default="cuda")
    args = parser.parse_args()

    if not os.path.isfile(args.texts_file):
        emit({"error": f"Texts file not found: {args.texts_file}", "embeddings": []})
        return 1

    texts = load_texts(args.texts_file)
    if not texts:
        emit({"embeddings": [], "dim": 0, "model": args.model, "pretrained": args.pretrained})
        return 0

    try:
        import torch
        import open_clip
    except ImportError as exc:
        emit(
            {
                "error": (
                    f"Missing Python dependency ({exc}). "
                    "Install: pip install torch open_clip_torch"
                ),
                "embeddings": [],
            }
        )
        return 1

    device = args.device
    if device == "cuda" and not torch.cuda.is_available():
        device = "cpu"

    bank = load_prompt_bank(args.prompt_bank)

    try:
        model, _, _preprocess = open_clip.create_model_and_transforms(
            args.model, pretrained=args.pretrained, device=device
        )
        tokenizer = open_clip.get_tokenizer(args.model)
    except Exception as exc:
        emit({"error": f"Failed to load CLIP model: {exc}", "embeddings": []})
        return 1

    if args.lora and os.path.isfile(args.lora):
        try:
            state = torch.load(args.lora, map_location=device)
            if isinstance(state, dict) and "state_dict" in state:
                model.load_state_dict(state["state_dict"], strict=False)
            elif isinstance(state, dict):
                model.load_state_dict(state, strict=False)
        except Exception as exc:
            emit({"warning": f"LoRA load failed, using base model: {exc}"})

    model.eval()

    embeddings = []
    dim = 0
    try:
        with torch.no_grad():
            for text in texts:
                prompts = text_to_prompts(text, bank)
                tokens = tokenizer(prompts).to(device)
                features = model.encode_text(tokens)
                features = features / features.norm(dim=-1, keepdim=True)
                # Prompt ensembling: mean of L2-normalized prompt vectors, then re-normalize.
                pooled = features.mean(dim=0)
                pooled = pooled / pooled.norm()
                values = [float(v) for v in pooled.detach().cpu().tolist()]
                dim = len(values)
                embeddings.append({"text": text, "vector": values})
    except Exception as exc:
        emit({"error": f"Failed to encode text: {exc}", "embeddings": []})
        return 1

    emit(
        {
            "embeddings": embeddings,
            "dim": dim,
            "model": args.model,
            "pretrained": args.pretrained,
            "device": device,
        }
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
