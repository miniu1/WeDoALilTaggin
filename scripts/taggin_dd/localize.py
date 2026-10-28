#!/usr/bin/env python3
"""Taggin DeepDanbooru CAM sidecar.

Modes:
  evaluate  — scores + CAM heatmaps for tags above threshold (top-N)
  localize  — CAM heatmaps for an explicit tag-name list

Stdout: single JSON object (see emit_result).
"""

from __future__ import annotations

import argparse
import json
import os
import sys
from typing import Any

import numpy as np


def find_tag_spatial_layer(model):
    """Locate the 1x1 Conv2D inside conv_gap (filters == num_tags)."""
    num_tags = int(model.output_shape[-1])
    for layer in reversed(model.layers):
        try:
            import tensorflow as tf

            if isinstance(layer, tf.keras.layers.Conv2D) and int(layer.filters) == num_tags:
                return layer
        except Exception:
            continue
    raise RuntimeError("conv_gap 1x1 Conv2D (filters=num_tags) not found")


def estimate_content_rect(
    source_width: int, source_height: int, model_width: int, model_height: int
) -> dict[str, int]:
    """Approximate letterbox content rect matching DD resize+pad."""
    if source_width < 1 or source_height < 1 or model_width < 1 or model_height < 1:
        return {
            "content_x": 0,
            "content_y": 0,
            "content_width": model_width,
            "content_height": model_height,
        }
    scale = min(model_width / float(source_width), model_height / float(source_height))
    content_w = max(1, int(round(source_width * scale)))
    content_h = max(1, int(round(source_height * scale)))
    if content_w > model_width:
        content_w = model_width
    if content_h > model_height:
        content_h = model_height
    content_x = (model_width - content_w) // 2
    content_y = (model_height - content_h) // 2
    return {
        "content_x": int(content_x),
        "content_y": int(content_y),
        "content_width": int(content_w),
        "content_height": int(content_h),
    }


def cam_channel(T: np.ndarray, channel_index: int) -> np.ndarray:
    """ReLU + max-normalize one tag channel from pre-GAP tensor T (h,w,C)."""
    M = np.maximum(T[:, :, channel_index].astype(np.float32), 0.0)
    peak = float(M.max())
    if peak <= 1e-8:
        return np.zeros_like(M, dtype=np.float32)
    return (M / peak).astype(np.float32)


def pack_spatial(M: np.ndarray) -> dict[str, Any]:
    return {
        "width": int(M.shape[1]),
        "height": int(M.shape[0]),
        "values": M.reshape(-1).astype(float).tolist(),
    }


def emit_result(payload: dict[str, Any]) -> None:
    sys.stdout.write(json.dumps(payload, ensure_ascii=False))
    sys.stdout.write("\n")
    sys.stdout.flush()


def load_source_size(image_path: str) -> tuple[int, int]:
    from PIL import Image

    with Image.open(image_path) as img:
        return int(img.size[0]), int(img.size[1])


def run(args: argparse.Namespace) -> int:
    import deepdanbooru as dd
    import tensorflow as tf

    if not args.allow_gpu:
        os.environ["CUDA_VISIBLE_DEVICES"] = "-1"

    model = dd.project.load_model_from_project(args.project_path, compile_model=False)
    tags = dd.project.load_tags_from_project(args.project_path)
    tag_to_idx = {name: i for i, name in enumerate(tags)}

    model_height = int(model.input_shape[1])
    model_width = int(model.input_shape[2])

    src_w, src_h = load_source_size(args.image)
    content = estimate_content_rect(src_w, src_h, model_width, model_height)
    spatial_meta = {
        "model_width": model_width,
        "model_height": model_height,
        **content,
    }

    image = dd.data.load_image_for_evaluate(
        args.image, width=model_width, height=model_height
    )
    batch = np.expand_dims(image.astype(np.float32), axis=0)

    spatial_layer = find_tag_spatial_layer(model)
    aux = tf.keras.Model(model.inputs, [spatial_layer.output, model.output])
    T_batch, scores_batch = aux.predict(batch, verbose=0)
    T = T_batch[0]
    scores = scores_batch[0]

    items: list[dict[str, Any]] = []

    if args.mode == "evaluate":
        ranked = sorted(
            ((i, tags[i], float(scores[i])) for i in range(len(tags))),
            key=lambda t: t[2],
            reverse=True,
        )
        selected = [t for t in ranked if t[2] >= float(args.threshold)]
        if args.top_n > 0:
            selected = selected[: int(args.top_n)]
        for idx, name, score in selected:
            items.append(
                {
                    "tag": name,
                    "score": score,
                    "source": "danbooru",
                    "spatial": pack_spatial(cam_channel(T, idx)),
                }
            )
        emit_result(
            {
                "mode": "evaluate",
                "spatial_meta": spatial_meta,
                "suggestions": items,
            }
        )
    else:
        requested: list[str] = []
        if args.tags_file:
            with open(args.tags_file, "r", encoding="utf-8") as f:
                for line in f:
                    name = line.strip()
                    if name:
                        requested.append(name)
        for name in requested:
            idx = tag_to_idx.get(name)
            if idx is None:
                continue
            items.append(
                {
                    "tag": name,
                    "score": float(scores[idx]),
                    "source": "danbooru",
                    "spatial": pack_spatial(cam_channel(T, idx)),
                }
            )
        emit_result(
            {
                "mode": "localize",
                "spatial_meta": spatial_meta,
                "localizations": items,
            }
        )

    return 0


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description="Taggin DeepDanbooru CAM sidecar")
    p.add_argument("--mode", choices=("evaluate", "localize"), required=True)
    p.add_argument("--project-path", required=True)
    p.add_argument("--image", required=True)
    p.add_argument("--threshold", type=float, default=0.5)
    p.add_argument("--top-n", type=int, default=40)
    p.add_argument("--tags-file", default="")
    p.add_argument("--allow-gpu", action="store_true")
    return p


def main() -> int:
    args = build_parser().parse_args()
    try:
        return run(args)
    except Exception as exc:
        sys.stderr.write(f"taggin_dd localize failed: {exc}\n")
        return 1


if __name__ == "__main__":
    sys.exit(main())
