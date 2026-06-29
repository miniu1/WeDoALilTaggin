# Python environment setup

Taggin spawns Python for CLIP interrogation/training and for DeepDanbooru training CLI. Use a **dedicated** virtual environment owned by this project — not Stable Diffusion WebUI or other app venvs.

## Quick start (Windows)

From the repository root:

```powershell
.\scripts\setup_venv.ps1
```

Or double-click `scripts\setup_venv.bat`.

This creates `.venv/` at the repo root and installs `scripts/requirements.txt`.

## Default path

`DeepDanbooruConfig::DefaultPythonPath()` resolves, in order:

1. `<executable_dir>/.venv/Scripts/python.exe`
2. `<executable_parent>/.venv/Scripts/python.exe` (repo root when running `Debug/WeDoALilTaggin.exe`)

Settings → **Python executable** overrides this. If the saved path no longer exists, `EnsureDefaults()` resets to the app-local venv.

## Requirements

| Package | Purpose |
|---------|---------|
| `torch`, `open_clip_torch`, `pillow`, `peft` | CLIP sidecar (`scripts/taggin_clip/`) |
| `deepdanbooru` | `python -m deepdanbooru` training/interrogation |
| `tensorflow-intel` | DeepDanbooru backend (CPU on native Windows) |

`pip` resolves current `peft` and `transformers` in the dedicated `.venv`; no SD WebUI version pins apply.

## GPU / TensorFlow notes

Native Windows TensorFlow 2.12+ is CPU-only. For GPU DeepDanbooru training, use WSL2 or a separate TF 2.10 + CUDA venv and point Settings → Python executable there. CLIP (PyTorch) can use the GPU from the Taggin `.venv` when CUDA PyTorch is installed.
