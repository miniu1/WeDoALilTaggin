# WeDoALilTaggin — Training & Model Feedback Guide

A visual reference for how tagging, interrogation, DeepDanbooru training, and CLIP hybrid feedback work in this application.

Diagram sources also live in [`docs/diagrams/`](diagrams/) (`.mmd` files). To export PNGs or regenerate the Word guide:

```powershell
python docs/render_diagrams.py
python scripts/export_training_guide_docx.py
```

---

## 1. The Two Worlds

Taggin keeps **your catalog** and exports a **training snapshot** to DeepDanbooru.

```mermaid
flowchart LR
  subgraph taggin [Taggin app]
    TagsDb["Tags.db\n(catalog: files, tags)"]
    Pending["settings.ini\npending files/tags queue"]
    Feedback["feedback.sqlite\nCLIP accept/reject log"]
  end

  subgraph dd [DeepDanbooru project]
    TrainDb["training.sqlite\nposts table"]
    Images["training/images/\nMD5 folders"]
    TagsTxt["tags.txt"]
    Model["model-resnet_custom_v3.h5"]
    Backup["tags.txt.model_backup"]
  end

  TagsDb -->|"sync on Train"| TrainDb
  TagsDb -->|"sync on Train"| Images
  Pending -->|"drives what syncs"| TrainDb
```

| Component | Location | Role |
|-----------|----------|------|
| Catalog | `Tags.db` | Files, tags, entities — source of truth |
| Pending queue | `settings.ini` | Files/tags waiting to sync on next Train |
| Feedback log | `feedback.sqlite` | Interrogation accept/reject history (latest session per file for stats) |
| Training DB | `training.sqlite` | DeepDanbooru posts table |
| Training images | `training/images/` | MD5-named image copies |
| Vocabulary | `tags.txt` | One tag name per line |
| Model | `model-resnet_custom_v3.h5` | ResNet classifier |
| Backup vocab | `tags.txt.model_backup` | Tags present before any expand |

`Tags.db` is authoritative. DeepDanbooru project files are updated when you run **Train DeepDanbooru**.

### Vocabulary cache (`CDeepDanbooruModel`)

At runtime, `tags.txt`, `tags.txt.model_backup`, and the ResNet `.h5` path are loaded once into **`CDeepDanbooruModel`** (singleton MVC model in `src/Models/`). Settings AI status, CLIP candidate building, and expanded-tag checks read from memory instead of reopening those files on every refresh.

| Trigger | Behavior |
|---------|----------|
| First use / `EnsureFresh()` | Load vocabulary + baseline backup + model metadata from disk |
| File mtime change | Automatic reload on next `EnsureFresh()` |
| `Invalidate()` | Force reload on next `EnsureFresh()` (train complete, project path change, model reset) |
| `Reload()` | Immediate reload |

`DeepDanbooruConfig::IsExpandedTag` and `ModelBackupTags()` delegate to this cache. After training or reset, existing code calls `InvalidateModelBackupCache()`, which invalidates the model layer.

### AI stack (`CAiManager`, TAG-18)

Taggin talks to DeepDanbooru / CLIP through a five-layer boundary so UI code never includes backend headers:

| Layer | Role |
|-------|------|
| 1. UI | Controllers, `FileInterrogationHelper`, `AiTrainReviewDialog` |
| 2. Mediator | `IAiInterrogationModel` / `IAiTrainingModel` / `IAiConfigModel` on `IModelProvider` |
| 3. Concrete UI models | `AiInterrogationModel`, `AiTrainingModel`, `AiConfigModel` — orchestrate via engines only |
| 4. `CAiManager` | Registry of `ITagSuggestionAiModel` scorers; interrogate/train engines (`IAiInterrogationEngine` / `IAiTrainingEngine`) |
| 5. Backends | `CDeepDanbooruSuggestionModel`, `CClipSuggestionModel`, `TagFeedbackStore`, `DeepDanbooruConfig`, train services |

Hybrid interrogation merges per-model suggestions in `CAiInterrogationService` via `MergeTagSuggestions` (`AiSuggestionMerger.cpp`) using `OwnsTag` (primary = baseline vocab; secondary = expanded/custom). Threshold preferences live on config (`PrimaryThreshold` / `SecondaryThreshold`), not on the interrogation mediator. Train review uses presenters + `AiTrainReviewDialog` instead of backend-specific dialogs. Settings AI fields load/save through `IAiConfigModel`.

---

## 2. Building the Pending Queue (Before Training)

Nothing trains until something is **pending**.

```mermaid
flowchart TD
  User[You tag files in Taggin] --> Actions

  subgraph Actions [What queues training data]
    NewFile[Add file to catalog]
    EditTags[Add/remove tags on a file]
    NewTag[Create tag not in tags.txt]
    ClipPromote[CLIP auto-promote after N accepts]
  end

  NewFile --> AddFile["CDeepDanbooruManager::AddNewFile"]
  EditTags --> MarkDirty["TagManager::AddTagToFile / RemoveTagFromFile → MarkFileDirty"]
  NewTag --> AddTag["TagManager::CreateTagByName → CAiManager::AddNewTag"]
  ClipPromote --> AddTag

  AddFile --> Queue["Pending queue\nm_NewFiles + m_NewTags"]
  AddTag --> Queue
  MarkDirty --> Queue
  Queue --> Persist["Saved to settings.ini\n(survives restart)"]
```

| Event | Queued as |
|-------|-----------|
| New image added to library | Pending **file** |
| Tags changed on an image | Pending **file** (re-sync) |
| New tag name not in `tags.txt` | Pending **tag** |
| CLIP tag auto-promoted (≥ N accepts) | Pending **tag** |

**Code paths:**
- `CDeepDanbooruManager::AddNewFile` — new catalog files
- `TagsModel::AddTagToFile` / `TagManager::AddTagToFile` → `MarkFileDirty` — tag edits on a file (manual CLIP notify is also owned by `AddTagToFile`; interrogation apply passes `bNotifyManualClip=false`)
- `TagManager::CreateTagByName` — new catalog names (via `TagsModel::ResolveOrCreateTag` or persist-time bind of entity/attribute staging tags). Queues through `CAiManager::AddNewTag` only after persist assigns an id. `addTag` / DB load do not queue.
- `TagManager::RemoveTagFromFile` → `MarkFileDirty` + `RemoveNewTagIfUnused`
- `CAiManager::PromoteAcceptedSecondaryTags` — CLIP promotion after enough accepts (existing catalog tags missing from `tags.txt`)

The queue is persisted to `settings.ini` and survives app restarts.

**Train is blocked** when both pending file count and pending tag count are zero.

---

## 3. Interrogation (Separate from Training)

When you click **Interrogate**, no training happens — this produces suggestions only.

### Backend modes (Settings)

| Mode | Behavior |
|------|----------|
| **Hybrid** (default) | Danbooru for base tags; CLIP for expanded/custom tags |
| Danbooru only | ResNet evaluate only |
| CLIP only | `interrogate.py` only |

### Hybrid flow

```mermaid
flowchart TD
  Btn[Interrogate button] --> Async[Background thread]
  Async --> Router{Settings: backend}

  Router -->|Hybrid default| Both[Both paths]
  Router -->|Danbooru only| DDOnly[ResNet only]
  Router -->|CLIP only| ClipOnly[CLIP only]

  Both --> DD["deepdanbooru evaluate\n(base tags only in hybrid)"]
  Both --> CLIP["interrogate.py\n(expanded + custom tags)"]
  DDOnly --> DD
  ClipOnly --> CLIP

  DD --> Merge[Merge + rank by score]
  CLIP --> Merge
  Merge --> Dialog[Suggestion dialog\nscore · source · tag]
  Dialog -->|accept/reject| Feedback["feedback.sqlite"]
  Dialog -->|accept| TagsDb[Tags.db]
  Feedback -->|optional| LoRA["Train CLIP LoRA\n(Settings button)"]
```

| Tag type | Interrogation source | Training path |
|----------|---------------------|---------------|
| In `tags.txt.model_backup` (~9176 base tags) | Danbooru ResNet | `train-project` |
| Expanded / custom tags | CLIP zero-shot | Optional LoRA → promote → Danbooru train |

For how the CLIP sidecar works (scoring, exemplars, filters, profiles), see **[CLIP sidecar guide](clip-sidecar.md)**. For the spread/false-positive deep dive, see [CLIP prototype matching](clip-prototype-matching.md).

---

## 4. DeepDanbooru Training Pipeline

**Menu: Train DeepDanbooru**

```mermaid
flowchart TD
  Menu["Menu: Train DeepDanbooru"] --> Preview["BuildDeepDanbooruTrainPreview()\ncount pending + recommend params"]
  Preview --> Dialog["Train dialog\nepochs, LR, head-only,\npending-images-only"]
  Dialog -->|Cancel| Stop[No-op]
  Dialog -->|Start| Sync["SyncAndTrain(params)"]

  subgraph SyncPhase [1. Sync pending → DeepDanbooru]
    Sync --> Copy["Copy images → training/images/"]
    Copy --> DbInsert["INSERT/UPDATE training.sqlite\nposts.tag_string"]
    DbInsert --> AppendTags["Append new tags → tags.txt"]
    AppendTags --> ClearPending["Clear pending queue"]
  end

  SyncPhase --> Expand{"tags.txt longer\nthan model head?"}
  Expand -->|yes| ExpandCmd["deepdanbooru expand-model\nnew columns ≈ random ~0.5"]
  Expand -->|no / already aligned| Train
  ExpandCmd -->|fail| Abort["Abort — no train"]
  ExpandCmd -->|ok| Train

  subgraph TrainPhase [2. Fine-tune]
    Train["deepdanbooru train-project\n--source-model existing .h5"]
    Train --> Flags["+ --epoch-count\n+ --learning-rate\n+ --head-only (optional)\n+ --new-images-file (optional)\n+ --skip-checkpoints (optional)"]
    Flags --> NewModel["Updated model-*.h5"]
  end
```

### Step-by-step

1. **Preview** — `IAiTrainingModel::BuildTrainPreview()` counts pending files/tags and computes recommended params
2. **Dialog** — `AiTrainReviewDialog` + `CDeepDanbooruTrainReviewPresenter` shows epochs, learning rate, head-only, pending-images-only (overridable)
3. **SyncAndTrain(params)** if you click Start:

#### Phase A — Sync pending → DeepDanbooru

- Copy images → `training/images/`
- `DeepDanbooruAddFileToDatabase()` → INSERT/UPDATE `training.sqlite` (`posts.tag_string`)
- Append new tags → `tags.txt`
- Clear pending queue

#### Phase B — Expand model (if needed)

If `tags.txt` has more lines than the model head supports:

```
python -m deepdanbooru expand-model --project-path <project>
```

New tag columns are initialized (≈ random ~0.5 scores). Training aborts if expand fails.

#### Phase C — Fine-tune

```
python -m deepdanbooru train-project --project-path <project> \
  --source-model <existing.h5> \
  --epoch-count N \
  --learning-rate LR \
  [--head-only] \
  [--new-images-file <manifest>] \
  [--skip-checkpoints]
```

Writes updated `model-*.h5`.

---

## 5. Adaptive Training Parameters

`ComputeRecommendedTrainParams()` pre-fills the train dialog.

```mermaid
flowchart TD
  Start[ComputeRecommendedTrainParams] --> Blocked{pending files = 0\nAND pending tags = 0?}
  Blocked -->|yes| NoTrain["bBlocked = true\nStart disabled"]
  Blocked -->|no| Count["Count images in training.sqlite"]

  Count --> Tier{DB images + pending scale}

  Tier -->|"< 100 images + model exists"| Small["1 epoch · LR ×0.01\nhead-only ON\npending-images ON\nskip-checkpoints ON"]
  Tier -->|"≤10 files, ≤3 tags"| Tiny["2 epochs · LR ×0.05\nhead-only ON"]
  Tier -->|"≤50 files or ≤10 tags"| Medium["5 epochs · LR ×0.2\nhead-only ON"]
  Tier -->|larger| Large["8 epochs · LR ×0.5\nfull model possible"]

  Small --> Dialog[Shown in train dialog\noverridable before Start]
  Tiny --> Dialog
  Medium --> Dialog
  Large --> Dialog
```

| Condition | Typical recommendation |
|-----------|------------------------|
| Pending files = 0 AND pending tags = 0 | **Blocked** — Start disabled |
| DB &lt; 100 images + model exists | 1 epoch, LR ×0.01, **head-only**, pending-images, skip-checkpoints |
| ≤10 files, ≤3 tags | 2 epochs, LR ×0.05, head-only |
| ≤50 files or ≤10 tags | 5 epochs, LR ×0.2, head-only |
| Larger batches | Up to 8 epochs, LR ×0.5, full model possible |

Extra epoch bump when pending tags &gt; 0 (except tiny DB tier).

For a ~17-image library, expect **head-only, 1 epoch, very low LR** — conservative to protect the pretrained backbone.

---

## 6. What “Head-Only” Means

```mermaid
flowchart LR
  Image[Training image] --> Conv[Conv layers\nImage → features]
  Conv --> Gap[conv_gap classifier\none weight per tag in tags.txt]
  Gap --> Scores["9181 sigmoid scores"]

  subgraph ResNet [Frozen backbone]
    Conv
  end

  subgraph Head [Trainable only in head-only mode]
    Gap
  end
```

- **Backbone** (millions of params): frozen — keeps Danbooru knowledge (`1girl`, `bangs`, etc.)
- **Head** (one weight per tag in `tags.txt`): updated — tries to learn new tag columns
- **Limitation:** new tag columns need many examples; CLIP handles few-shot custom concepts better

---

## 7. End-to-End Lifecycle

```mermaid
sequenceDiagram
  participant You
  participant Taggin
  participant TagsDb
  participant Pending
  participant DD as DeepDanbooru Python
  participant Model as model.h5

  You->>Taggin: Tag images (gondola, etc.)
  Taggin->>TagsDb: Save tags
  Taggin->>Pending: Queue file/tag changes

  You->>Taggin: Interrogate (hybrid)
  Taggin->>DD: evaluate (base tags)
  Taggin->>DD: interrogate.py (custom tags)
  Taggin-->>You: Suggestions dialog
  You->>Taggin: Accept/reject
  Taggin->>TagsDb: Apply accepted tags

  You->>Taggin: Train DeepDanbooru
  Taggin->>Pending: Read queue
  Taggin->>DD: Copy images + update training.sqlite + tags.txt
  Taggin->>DD: expand-model (if new tags)
  Taggin->>DD: train-project --head-only ...
  DD->>Model: Write updated weights
  Taggin->>Pending: Clear queue

  You->>Taggin: Interrogate again
  Note over Taggin,Model: Base tags from ResNet<br/>Custom tags from CLIP until<br/>Danbooru head learns enough
```

Typical workflow:

1. **Tag images** in Taggin → saved to `Tags.db`, queued in pending
2. **Interrogate (hybrid)** → Danbooru base + CLIP custom suggestions
3. **Review** accept/reject in dialog → feedback logged
4. **Train DeepDanbooru** when pending &gt; 0 → sync, expand, train-project
5. **Interrogate again** → base tags from improved ResNet; custom tags still from CLIP until Danbooru head learns enough

---

## 8. CLIP LoRA Training (Optional, Phase 2b)

Separate from Danbooru training — **Settings → Train CLIP LoRA from feedback**.

```mermaid
flowchart LR
  Feedback["feedback.sqlite\naccepted image-tag pairs"] --> Export["Export CSV"]
  Export --> TrainLora["train_lora.py\n(peft LoRA on CLIP)"]
  TrainLora --> LoraFile["clip_lora.pt in project folder"]
  LoraFile --> Interrogate["Next CLIP interrogation\nloads adapter"]
```

1. `feedback.sqlite` exports accepted image–tag pairs to CSV
2. `scripts/taggin_clip/train_lora.py` runs (requires `peft`)
3. Output: `clip_lora.pt` in project folder
4. Next CLIP interrogation loads the adapter

Requires ≥5 accepted pairs and `pip install peft` in the CLIP Python environment.

---

## 9. Quick Reference

| Step | Where | When |
|------|-------|------|
| Tag images | `Tags.db` | As you work |
| Queue changes | `settings.ini` pending | On tag/file edits |
| Interrogate | Hybrid router | On demand |
| Feedback log | `feedback.sqlite` | After suggestion review |
| Sync training data | `training.sqlite` + images | On Train Start |
| Expand vocabulary | `expand-model` | Train, if new tags |
| Fine-tune ResNet | `train-project` | Train, after sync |
| CLIP LoRA | Settings button | Manual, optional |

---

## 10. Practical Notes (Small Collections)

1. **Interrogate first** — CLIP suggests custom tags immediately; Danbooru handles the ~9k base vocabulary.
2. **Train when pending &gt; 0** — after tagging new files or adding new tag names.
3. **Use recommended head-only settings** for &lt;100 images — full-model training can damage the pretrained weights.
4. **Don't expect new Danbooru tags from 1–5 examples** — use CLIP; train Danbooru once you have more data or after CLIP promotion.
5. **`tags.txt.model_backup`** — marks which tags use the standard Danbooru threshold vs the higher expanded/CLIP threshold during interrogation.

---

## 11. DeepDanbooru Feedback Pipeline & Training Readiness

### feedback.sqlite semantics

- Rows are **append-only** (one insert per tag per interrogation OK/auto-add session).
- Each session gets a shared **`session_id`** and optional **`model_fingerprint`** (model path + mtime at interrogation time).
- **Latest session per file** wins for stats: re-interrogating replaces prior session influence without deleting history.
- CLIP consumers (`ScoreBiasForTag`, LoRA export, auto-promote counts) use the same latest-session rule for `clip`/`manual` sources.
- **Catalog remove deletes feedback** for that `file_path` (all sources: `danbooru`, `clip`, `manual`). Re-adding the same path starts with no interrogation history until the next interrogate session. Full library delete still uses `TagFeedbackStore::ClearAll()`.
- **Post-train cleanup** (in-catalog stale `danbooru` rows after DD train) is tracked as [TAG-23](https://linear.app/danielkorbin/issue/TAG-23/post-train-feedback-cleanup-dd-only-stale-danbooru-rows).

### What actually trains DeepDanbooru

Training labels always come from **`Tags.db` catalog tags** synced to `posts.tag_string`. Feedback rows are **context only** (train dialog, CLIP). Rejected suggestions are implicit negatives via omission from the catalog.

Manual tag add/remove does **not** need feedback rows — `MarkFileDirty` + pending sync already covers corrections.

### Suggestion dialog (add-only)

| Section | Behavior |
|---------|----------|
| **New suggestions** | Checkboxes; unchecked = reject for this session |
| **Already on file** | Read-only; logged as confirmed accepts on OK |

Every OK/auto-add session calls **`MarkFileDirty`** so reject-only or confirm-only sessions still sync catalog ground truth on the next train.

### Train dialog readiness tiers

The **Train DeepDanbooru** preview computes per-tag positive counts in the pending batch and recommends a training mode:

| Mode | When recommended | Taggin support |
|------|------------------|----------------|
| **Head-only** | &lt;150 pending files | `--head-only` |
| **Partial** | 150–499 pending files | Advisory only (see Linear TAG-21) |
| **Full** | ≥500 pending files + strong per-tag coverage | Default when head-only off |

| Tier | Start button | Typical cause |
|------|--------------|---------------|
| **Blocked** | Disabled | No pending files/tags |
| **Insufficient** | Disabled | &lt;5 selected files; any **new tag** &lt;10 positives; scarcest **existing tag** &lt;3 positives on selection; or full mode without enough data |
| **Marginal** | Enabled | Small selection; thin **new-tag** (&lt;20) or **existing-tag** (&lt;5) coverage; or partial would be ideal |
| **Good** | Enabled | Adequate selection and per-tag coverage for the recommended mode |

**New tags** (head expansion) and **existing vocabulary** (fine-tune) use separate per-tag thresholds:

| Tag kind | Blocks Start | Marginal | Full fine-tune (when head-only off) |
|----------|--------------|----------|-------------------------------------|
| **New** | &lt;10 images/tag | &lt;20 | &lt;50 |
| **Existing** | &lt;3 images/tag | &lt;5 | &lt;25 |

The scarcest tag on your selection drives the tier. Tags below recommended counts appear in the coverage list in the dialog.

Constants (in `DeepDanbooru.h`): `DD_MIN_PENDING_FILES_FINETUNE=5`, `DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG=10`, `DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG=20`, `DD_FULL_MIN_POSITIVES_PER_TAG=50`, `DD_FINETUNE_MIN_POSITIVES_PER_TAG=3`, `DD_FINETUNE_GOOD_POSITIVES_PER_TAG=5`, `DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG=25`, `DD_FULL_BATCH_MIN=500`.

After a successful train, **`last_dd_train_at`** in `settings.ini` is stamped; the dialog shows how many files received feedback since then.

### Supervision warning (soft guardrail)

Training labels always come from **Tags.db**, regardless of how tags were added. The train dialog does **not** block model-only batches, but it shows a **Note** when the selected pending files look like **weak supervision**:

| Condition (all must hold for each selected tagged file) | Meaning |
|--------|---------|
| File has interrogation feedback | Was tagged via Interrogate (including auto-add) |
| Latest interrogation session has **no rejections** | User did not disagree with any suggestion |
| **No manual** accepted feedback rows | No manually typed/promoted tags logged as `manual` |
| Every catalog tag on the file appears as **accepted** in that latest session | No untracked manual edits |

When every selected tagged file passes, **`AssessDeepDanbooruTrainSupervision`** sets `bWeakModelOnlyLabels`. The dialog shows `STR_DD_TRAIN_SUPERVISION_WARNING` below the readiness banner. **Start stays enabled** — this is advisory for novice users, not a hard gate.

Manual Danbooru tags (e.g. typing `1girl`) typically have no feedback row and therefore **do not** trigger this warning. Accept/reject in the suggestion dialog clears the warning because rejections break the weak-supervision pattern.

### 11.1 Selective pending training

| Concept | Behavior |
|---------|----------|
| **Pending** | All files/tags queued in `settings.ini` since last sync or train |
| **Selected** | Files checked in the train dialog; readiness counts use the selected subset only |
| **Trained** | Selected files synced and trained successfully; removed from pending queue |

- Deselected pending files **stay pending** until trained in a later run (no aging-out in v1).
- **Partial pending clear:** only successfully trained files leave `m_NewFiles`; only new tags taught from the selected batch leave `m_NewTags`.
- If a new tag is added to `tags.txt` from selected files, it is removed from pending new tags **app-wide**, even when deselected files still carry that tag (those files remain pending as files).
- Failed train runs leave the pending queue unchanged for affected files.
- When **Train on pending images only** is checked, `pending_images.txt` lists MD5s for **selected** files only.

Future work: tag eligibility scope ([Linear follow-up A](https://linear.app/danielkorbin)), tag maturity v2/v3 ([TAG-22](https://linear.app/danielkorbin/issue/TAG-22/tag-maturity-score-v2v3-acceptance-rate-diversity)).

### Partial fine-tune (future)

Unfreezing the last 1–2 ResNet stages (`resnet_custom_v3` in `deepdanbooru/model/resnet.py`) is tracked as [TAG-21](https://linear.app/danielkorbin/issue/TAG-21/implement-partial-backbone-fine-tune-for-deepdanbooru-training).

---

## Key Source Files

| File | Purpose |
|------|---------|
| `src/Ui.cpp` | `OnTrainDeepDanbooru` menu handler |
| `src/DeepDanbooru.cpp` | Sync, expand, train, recommended params |
| `src/Ai/AiTrainReviewDialog.cpp` | Generic train review dialog |
| `src/Ai/DeepDanbooruTrainReviewPresenter.cpp` | DD train review presenter |
| `src/Ai/AiSuggestionMerger.cpp` | Hybrid interrogation merge (`MergeTagSuggestions`) |
| `src/Ai/AiInterrogationService.cpp` | Runs suggestion models + merge |
| `src/ClipInterrogator.cpp` | CLIP Python subprocess |
| `src/ClipProfiles.cpp` | CLIP filter profile loader |
| `src/TagFeedbackStore.cpp` | Accept/reject persistence |
| `scripts/taggin_clip/profiles.json` | Model-specific cutoffs |
| `scripts/taggin_clip/interrogate.py` | CLIP zero-shot |
| `scripts/taggin_clip/train_lora.py` | Optional LoRA |
| `G:\DeepDanbooru\deepdanbooru\commands\train_project.py` | Python training implementation |

---

*Generated for WeDoALilTaggin.*
