"""Load CLIP interrogation filter profiles keyed by OpenCLIP model name."""
from __future__ import annotations

import json
import os
from typing import Any


PROFILE_KEYS = (
    "prototype_floor",
    "relative_margin",
    "ambiguity_spread",
)


def load_profiles_file(path: str) -> dict[str, Any]:
    if not path or not os.path.isfile(path):
        return {}
    with open(path, encoding="utf-8") as stream:
        data = json.load(stream)
    return data if isinstance(data, dict) else {}


def resolve_profile(profiles_root: dict[str, Any], model: str) -> dict[str, Any]:
    """Merge default + model-specific profile. Model name is e.g. ViT-B-32."""
    default = profiles_root.get("default", {})
    if not isinstance(default, dict):
        default = {}
    profiles = profiles_root.get("profiles", {})
    if not isinstance(profiles, dict):
        profiles = {}
    specific = profiles.get(model, {})
    if not isinstance(specific, dict):
        specific = {}
    merged: dict[str, Any] = {}
    for key in PROFILE_KEYS:
        if key in specific:
            merged[key] = specific[key]
        elif key in default:
            merged[key] = default[key]
    merged["profile_name"] = model if model in profiles else "default"
    merged["description"] = specific.get("description") or default.get("description", "")
    if model in profiles:
        merged["model"] = model
    return merged


def apply_profile_defaults(args, profiles_path: str) -> dict[str, Any]:
    """Apply profile values only for filter args not explicitly passed on CLI."""
    import sys

    argv = set(sys.argv[1:])
    explicit = set()
    for flag in (
        "--relative-margin",
        "--prototype-floor",
        "--ambiguity-spread",
    ):
        if flag in argv:
            explicit.add(flag.lstrip("-").replace("-", "_"))

    root = load_profiles_file(profiles_path)
    if not root:
        return {}
    profile = resolve_profile(root, getattr(args, "model", "ViT-B-32"))
    for key in PROFILE_KEYS:
        if key in explicit:
            continue
        if key in profile and hasattr(args, key):
            setattr(args, key, profile[key])
    return profile


def default_profiles_path() -> str:
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.join(here, "profiles.json")
