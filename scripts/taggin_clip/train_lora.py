#!/usr/bin/env python3
"""Optional CLIP LoRA fine-tune from Taggin feedback export (Phase 2b)."""
from __future__ import annotations

import argparse
import csv
import json
import os
import sys


def load_feedback_rows(path: str) -> list[tuple[str, str]]:
    """Return (image_path, tag) pairs for accepted rows."""
    pairs: list[tuple[str, str]] = []
    with open(path, encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        for row in reader:
            if row.get("accepted", "").strip() not in ("1", "true", "True", "yes"):
                continue
            image_path = row.get("image_path", "").strip()
            tag = row.get("tag", "").strip()
            if image_path and tag and os.path.isfile(image_path):
                pairs.append((image_path, tag))
    return pairs


def tag_to_caption(tag: str) -> str:
    return tag.replace("_", " ")


def _hide_bitsandbytes_for_peft() -> None:
    """peft auto-detects bitsandbytes; SD-webui venvs often ship a broken stub."""
    import importlib.util

    original_find_spec = importlib.util.find_spec

    def find_spec_without_bnb(name, package=None):
        if name == "bitsandbytes" or (
            isinstance(name, str) and name.startswith("bitsandbytes.")
        ):
            return None
        return original_find_spec(name, package)

    importlib.util.find_spec = find_spec_without_bnb
    sys.modules.pop("bitsandbytes", None)
    for key in list(sys.modules):
        if key.startswith("bitsandbytes."):
            del sys.modules[key]


def main() -> int:
    parser = argparse.ArgumentParser(description="Train CLIP LoRA from feedback CSV")
    parser.add_argument("--feedback-csv", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--model", default="ViT-B-32")
    parser.add_argument("--pretrained", default="openai")
    parser.add_argument("--epochs", type=int, default=3)
    parser.add_argument("--lr", type=float, default=1e-5)
    parser.add_argument("--device", default="cuda")
    args = parser.parse_args()

    if not os.path.isfile(args.feedback_csv):
        print(json.dumps({"error": f"Feedback CSV not found: {args.feedback_csv}"}))
        return 1

    pairs = load_feedback_rows(args.feedback_csv)
    if len(pairs) < 5:
        print(
            json.dumps(
                {
                    "error": (
                        f"Need at least 5 accepted image-tag pairs; found {len(pairs)}."
                    )
                }
            )
        )
        return 1

    try:
        import torch
        import open_clip
        from PIL import Image
    except ImportError as exc:
        print(json.dumps({"error": f"Missing dependency: {exc}"}))
        return 1

    device = args.device
    if device == "cuda" and not torch.cuda.is_available():
        device = "cpu"

    model, _, preprocess = open_clip.create_model_and_transforms(
        args.model, pretrained=args.pretrained, device=device
    )
    tokenizer = open_clip.get_tokenizer(args.model)

    _hide_bitsandbytes_for_peft()
    try:
        from peft import LoraConfig, get_peft_model
    except ImportError as exc:
        print(
            json.dumps(
                {
                    "error": (
                        f"peft import failed: {exc}. "
                        "If using the SD webui venv (transformers 4.30.x), run: "
                        "pip install peft==0.10.0"
                    )
                }
            )
        )
        return 1

    try:
        lora_config = LoraConfig(
            r=8,
            lora_alpha=16,
            target_modules=["c_fc", "c_proj", "out_proj"],
            lora_dropout=0.05,
            bias="none",
        )
        model = get_peft_model(model, lora_config)
        model.train()
        optimizer = torch.optim.AdamW(model.parameters(), lr=args.lr)

        for epoch in range(args.epochs):
            total_loss = 0.0
            steps = 0
            for image_path, tag in pairs:
                caption = tag_to_caption(tag)
                text = tokenizer([caption]).to(device)
                image = preprocess(Image.open(image_path).convert("RGB")).unsqueeze(0).to(
                    device
                )

                text_features = model.encode_text(text)
                text_features = text_features / text_features.norm(dim=-1, keepdim=True)
                image_features = model.encode_image(image)
                image_features = image_features / image_features.norm(
                    dim=-1, keepdim=True
                )

                loss = 1.0 - (image_features * text_features).sum()
                optimizer.zero_grad()
                loss.backward()
                optimizer.step()
                total_loss += float(loss.item())
                steps += 1

            avg = total_loss / max(steps, 1)
            print(f"epoch {epoch + 1}/{args.epochs} loss={avg:.4f}", file=sys.stderr)

        os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
        payload = {
            "state_dict": model.state_dict(),
            "model": args.model,
            "pretrained": args.pretrained,
        }
        torch.save(payload, args.output)
    except Exception as exc:
        print(json.dumps({"error": f"{type(exc).__name__}: {exc}"}))
        return 1

    print(json.dumps({"ok": True, "output": args.output, "pairs": len(pairs)}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
