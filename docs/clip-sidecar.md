# CLIP Sidecar — Architecture & Interrogation Guide

How Taggin’s Python CLIP sidecar (`scripts/taggin_clip/`) works end-to-end: when it runs, how tags are scored, how false positives are filtered, and how model-specific cutoffs are managed via **profiles**.

Related docs:

- [Training & model feedback guide](training-flow.md) — hybrid interrogation in the larger train/promote loop
- [CLIP prototype matching (deep dive)](clip-prototype-matching.md) — filter rationale, spread explanation, validated test cases

---

## Definitions

Terms used throughout this guide:

| Term | Meaning |
|------|---------|
| **DeepDanbooru (DD) project** | The ResNet training folder Taggin syncs to (e.g. `G:\DeepDanbooru\WeDoALilTaggin`). Holds `tags.txt`, the model `.h5`, training images, and `project.json`. DeepDanbooru handles the large baseline Danbooru vocabulary at interrogation time. |
| **`tags.txt`** | Vocabulary file in the DD project — one tag name per line. Defines which tags the ResNet model can predict after training. Taggin reads this to know baseline vs expanded tags. |
| **`tags.txt.model_backup`** | Snapshot of `tags.txt` from before any **expand** operations. Tags present in `tags.txt` but **not** in this backup are **expanded** tags (added after the original model vocabulary). |
| **Taggin catalog** | Your local library in `Tags.db` — files, tags you apply to images, entities, etc. Source of truth for what you have tagged; syncs to the DD project when you train. |
| **Expanded tag** | A tag listed in `tags.txt` that was added after the model’s original vocabulary (not in `tags.txt.model_backup`). Interrogated by CLIP until the ResNet head learns it via training. |
| **Catalog-only / custom tag** | A tag you created in Taggin that is **not** yet in `tags.txt`. CLIP-only at interrogation until promoted and synced to the DD project. |
| **Manual tag** | A tag you applied to a file yourself in Taggin (as opposed to one suggested by interrogation). Manual tags on CLIP-eligible tag names become exemplars automatically. |
| **Exemplar** | An **image + tag** pair: a catalog file you manually tagged with a custom/expanded tag name. Example: tagging `gondola stargazing.jpg` with `gondola` makes that image an exemplar for `gondola`. CLIP compares new images to exemplar embeddings, not just tag text. |
| **Exemplar manifest** | JSON built at interrogation time listing all exemplar pairs (`{ tag, image path }`) for CLIP candidate tags. Produced by `ClipManualTags.cpp` and passed to `interrogate.py`. |
| **CLIP candidate tag** | A tag name sent to the sidecar for scoring — expanded tags from `tags.txt` plus catalog-only tags. Baseline Danbooru tags (`1girl`, `sky`, …) are excluded unless expanded. |
| **Sidecar** | The Python CLIP subprocess (`interrogate.py`) launched by Taggin. Runs separately from the main app; returns JSON tag scores. |
| **Profile** | Model-specific filter cutoffs in `profiles.json` (prototype floor, relative margin, ambiguity spread). Tuned per OpenCLIP model (e.g. ViT-B-32). |

---

## 1. What the sidecar is

Taggin’s `C++` app does **not** embed CLIP directly. In **Hybrid** or **CLIP-only** interrogation mode, `ClipInterrogator.cpp` spawns a Python subprocess running `interrogate.py` (OpenCLIP + PyTorch). The script returns JSON; `CAiInterrogationService` merges CLIP suggestions with DeepDanbooru output via `MergeTagSuggestions` (`AiSuggestionMerger.cpp`).

```mermaid
flowchart LR
  User[Interrogate image] --> Svc[CAiInterrogationService]
  Svc --> DD[CDeepDanbooruSuggestionModel]
  Svc --> Clip[CClipSuggestionModel]
  Clip --> ClipCpp[ClipInterrogator.cpp]
  ClipCpp --> Py["interrogate.py\n(OpenCLIP)"]
  ClipManual[ClipManualTags.cpp] -->|exemplar manifest| Py
  Profiles[profiles.json] -->|filter cutoffs| Py
  Py -->|JSON suggestions| ClipCpp
  Svc --> Merge[MergeTagSuggestions]
  Merge --> Dialog[TagSuggestionDialog]
```

| Component | Role |
|-----------|------|
| `ClipInterrogator.cpp` | Builds command line, temp tag list, exemplar manifest; parses JSON |
| `ClipManualTags.cpp` | Collects manual file→tag pairs from catalog for prototype matching |
| `interrogate.py` | Encodes image + exemplars; scores tags; applies filters |
| `profiles.json` | Model-specific prototype floor, margins, ambiguity spread |
| `prompt_bank.json` | Optional per-tag text prompts (text-only tags) |
| `AiSuggestionMerger.cpp` | Merges Danbooru + CLIP (`OwnsTag` / max score) |
| `AiInterrogationService.cpp` | Runs registered models; hybrid merge; CLIP auto-promote |

Scripts are copied to the build output on post-build (`scripts/taggin_clip/*` → `Debug/scripts/taggin_clip/`).

### Python environment

Taggin uses **one** configured Python interpreter (Settings → **Python executable**) for:

- CLIP sidecar scripts (`interrogate.py`, `train_lora.py`)
- DeepDanbooru CLI (`python -m deepdanbooru …`)

**Default:** `<repo>/.venv/Scripts/python.exe` (or beside the `.exe` when deployed). Create it once:

```powershell
.\scripts\setup_venv.ps1
```

This installs `scripts/requirements.txt` (CLIP deps from `taggin_clip/requirements.txt` plus `deepdanbooru` and `tensorflow-intel`). Do **not** reuse Stable Diffusion / A1111 venvs — their pinned `transformers` / `peft` versions conflict with Taggin’s CLIP LoRA stack.

If `python_path` in `settings.ini` points to a missing file, Taggin falls back to the app-local `.venv` on launch.

---

## 2. When CLIP runs

**Settings → AI model → Interrogation backend:**

| Backend | Behavior |
|---------|----------|
| **Hybrid** (default) | DeepDanbooru for baseline vocabulary; CLIP for expanded/custom tags |
| Danbooru only | No CLIP subprocess |
| CLIP only | `interrogate.py` only |

**CLIP candidate tags** (built in `BuildClipTagList`):

1. Tags in project `tags.txt` marked **expanded** (not in `tags.txt.model_backup`)
2. **Catalog-only** tags — created in Taggin but not yet in `tags.txt`

Baseline Danbooru tags (`1girl`, `sky`, …) are **not** CLIP-scored unless you expand them in the project vocabulary.

**Manual tags** on files always contribute to the **exemplar manifest** when the tag name is CLIP-eligible. You do not need a separate “register exemplar” step — tagging a file with `gondola` adds that image as a prototype for `gondola` at the next interrogation.

---

## 3. Scoring pipeline

For each CLIP candidate tag, `interrogate.py` computes:

| Signal | Meaning |
|--------|---------|
| **Text score** | Max cosine similarity between query image and CLIP text prompts (`prompt_bank.json`, or `"a photo of …"` fallbacks) |
| **Prototype score** | Max cosine similarity between query image and **your manually tagged exemplar images** for that tag |

**Which score is used:**

- Tag has **≥ 1 exemplar** → **prototype score only** (text ignored)
- Tag has **no exemplars** → **text score only**

Displayed suggestion scores are always the **raw** prototype or text similarity (0–1 cosine). Filter logic decides whether to suggest; the number is not a calibrated “probability.”

---

## 4. Filter chain (exemplar tags)

Exemplar-backed tags pass through three gates before appearing in the suggestion dialog. Text-only tags skip to the absolute text threshold (Settings → **CLIP threshold**, default 0.22).

### 4.1 Ambiguity suppression (`ambiguity_spread`)

When **2+ tags** have exemplars, compute the spread of **raw prototype scores across all exemplar-backed tags** on this image:

```
spread = max(prototype scores) − min(prototype scores)
```

If `spread < ambiguity_spread` (default **0.05**) → **suppress every CLIP suggestion**.

**Why:** CLIP often assigns similar scores to all custom tags on generic anime images. None of your concepts actually wins — the embedding sits in a flat “anime illustration” region. Suppressing all is safer than picking an arbitrary winner.

**Why gondola and horaes scores look close on unrelated anime:** ViT-B-32 was trained on broad web + image-text pairs. Anime illustrations share low-level structure (line art, flat shading, face layout, color palettes). Gondola memes and glitch horror are **semantically** far apart but **visually** both sit in the same broad cluster as any other anime portrait. Unrelated images therefore score **0.55–0.70** against *every* custom exemplar set — including both gondola and horaes — with only tiny differences (often &lt; 0.05). That is expected CLIP geometry, not broken exemplars.

See [Why the spread filter works](clip-prototype-matching.md#why-the-spread-filter-works) for a longer explanation.

### 4.2 Prototype floor (`prototype_floor`)

Each exemplar tag must have `prototype score ≥ prototype_floor` (default **0.72** for ViT-B-32).

**Why:** The 0.22 text threshold is meaningless for prototype matching. True matches on ViT-B-32 usually land **≥ 0.75**; generic anime false positives cluster **0.55–0.70**.

### 4.3 Relative margin (`relative_margin`)

Among tags that survived floor + ambiguity checks:

1. Sort by score (descending)
2. Let `top` = highest score
3. Keep only tags with `score ≥ top − relative_margin` (default **0.08**)

**Why:** On a true gondola image, `gondola_meme` might score 0.77 and `horaes` 0.69. Both exceed 0.22, but only gondola should win. Margin drops the unrelated runner-up.

Related tags (`gondola` + `gondola_meme`) often **both** pass when they share a scene.

```mermaid
flowchart TD
  Query[Query image] --> Encode[CLIP image embedding]
  Encode --> PerTag[For each CLIP candidate tag]
  PerTag --> Exemplars{Has manual exemplars?}
  Exemplars -->|yes| Proto[Prototype score]
  Exemplars -->|no| Text[Text prompt score]
  Proto --> Ambig{2+ exemplar tags<br/>spread < ambiguity_spread?}
  Ambig -->|yes| DropAll[Suppress all CLIP tags]
  Ambig -->|no| Floor{prototype ≥ prototype_floor?}
  Text --> AbsPass{text ≥ CLIP threshold?}
  Floor -->|no| Drop[Not suggested]
  Floor -->|yes| Rank[Rank survivors]
  AbsPass -->|no| Drop
  AbsPass -->|yes| Rank
  Rank --> Margin{score ≥ top − relative_margin?}
  Margin -->|yes| Suggest[CLIP suggestion]
  Margin -->|no| Filtered[Filtered by margin]
```

---

## 5. Validated behavior (ViT-B-32 profile)

These cases were verified after introducing prototype floor + ambiguity + margin filters:

| Query image | Expected CLIP result | What happened |
|-------------|---------------------|---------------|
| New gondola image (not in catalog) | `gondola` / `gondola_meme` | ✓ Correct tags suggested |
| New glitch / horaes-style image | `horaes` only | ✓ Correct tag suggested |
| New Serial Experiments Lain image | No custom tags | ✓ No false gondola/horaes |
| Generic anime portrait (JOY OK face) | No custom tags | ✓ Ambiguous cluster suppressed |
| Hatsune Miku (unrelated) | No custom tags | ✓ Below prototype floor |

Untagged images can still match if visually close to exemplars — that is intentional generalization.

---

## 6. Profile system (`profiles.json`)

Filter cutoffs are **model-dependent**. Cosine similarity ranges differ between ViT-B-32, ViT-B-16, ViT-L-14, etc. Hardcoding 0.72 in `C++` breaks when you change the CLIP model in Settings.

### File location

`scripts/taggin_clip/profiles.json` (deployed beside `interrogate.py`)

### Structure

```json
{
  "schema_version": 1,
  "default": {
    "prototype_floor": 0.72,
    "relative_margin": 0.08,
    "ambiguity_spread": 0.05
  },
  "profiles": {
    "ViT-B-32": {
      "description": "Profiled for anime catalog prototype matching",
      "pretrained": "openai",
      "prototype_floor": 0.72,
      "relative_margin": 0.08,
      "ambiguity_spread": 0.05
    }
  }
}
```

- **`default`** — fallback when no entry exists for the configured model name
- **`profiles.<ModelName>`** — keyed by Settings → CLIP model (e.g. `ViT-B-32`)

### Resolution order

1. `C++` `ResolveClipProfile()` reads `profiles.json` for the configured model (`ClipProfiles.cpp`)
2. `ClipInterrogator.cpp` passes `--profiles-file` plus explicit filter flags (from the resolved profile)
3. `interrogate.py` loads the same file via `profile_utils.py`; explicit CLI flags override profile defaults

**Settings → AI model → Model status** shows the active profile name, description, and cutoff values.

### Re-profiling when changing models

1. Switch CLIP model in Settings
2. Run interrogation on a **calibration set** (see below) with `--debug`
3. Adjust `profiles.json` for that model’s entry
4. Rebuild or copy updated `profiles.json` to the output `scripts/taggin_clip/` folder

**Suggested calibration set:**

| Type | Purpose |
|------|---------|
| 2–3 true-positive images per custom tag | Find minimum prototype score for real matches |
| 3–5 unrelated anime images (no custom tags) | Find false-positive band (should stay below floor) |
| 1–2 ambiguous anime portraits | Confirm ambiguity spread suppresses all |

Placeholder profiles exist for `ViT-L-14` and `ViT-B-16` — treat as starting points, not validated cutoffs.

---

## 7. Debug mode

**Settings → CLIP interrogation debug** enables `--debug` on the Python script.

| UI area | Content |
|---------|---------|
| Main suggestion list | Tags that will be applied if checked |
| Footer | CLIP tags scored but **not** suggested |

Footer label: *"CLIP scored but not suggested (pass ≥ 0.22; debug, not selectable)"*

Footer entries may have failed prototype floor, been part of an ambiguous cluster, or lost the relative margin — **not** necessarily “below 0.22.” Debug JSON includes `reject_reason`: `below_prototype_floor`, `ambiguous_cluster`, `filtered_by_margin`.

---

## 8. Optional LoRA training

**Settings → Train CLIP LoRA from feedback** exports accept/reject pairs to CSV and runs `train_lora.py`. Output: `clip_lora.pt` in the project folder. Next interrogation passes `--lora` to load the adapter.

LoRA improves text/image alignment for your feedback history; prototype matching with manual exemplars remains the primary path for few-shot custom tags. See [training-flow.md §8](training-flow.md#8-clip-lora-training-optional-phase-2b).

---

## 9. Key files

| File | Role |
|------|------|
| `scripts/taggin_clip/interrogate.py` | Scoring + filter chain |
| `scripts/taggin_clip/profile_utils.py` | Profile load/merge |
| `scripts/taggin_clip/profiles.json` | Model-specific cutoffs |
| `scripts/taggin_clip/prompt_bank.json` | Optional text prompts |
| `scripts/taggin_clip/train_lora.py` | LoRA training from feedback |
| `src/ClipInterrogator.cpp` | Subprocess invocation |
| `src/ClipProfiles.cpp` | `C++` profile resolution |
| `src/ClipManualTags.cpp` | Exemplar manifest from catalog |
| `src/Ai/AiSuggestionMerger.cpp` | Merge (`MergeTagSuggestions`) |
| `src/Ai/AiInterrogationService.cpp` | Model run + auto-promote |
| `src/AiModelStatus.cpp` | Model status report includes profile |

---

## 10. User-facing settings summary

| Setting | Default | Applies to |
|---------|---------|------------|
| CLIP threshold | 0.22 | Text-only tags (no exemplars) |
| CLIP model | ViT-B-32 | Which profile + OpenCLIP weights |
| prototype_floor | 0.72 (ViT-B-32 profile) | Exemplar tags |
| relative_margin | 0.08 | Among floor survivors |
| ambiguity_spread | 0.05 | Multi-tag exemplar ambiguity |

Prototype floor, margin, and spread are edited in `profiles.json` today (not yet exposed in Settings UI).

---

*WeDoALilTaggin — CLIP sidecar documentation.*
