---
name: DD Training Supervision Design
overview: "Design recommendation for how DeepDanbooru training should treat manual vs interrogated tags: what the app does today, why your 25-file scenario behaves as it does, and a sensible split between hard gates, soft warnings, and future maturity scoring."
todos:
  - id: supervision-metrics
    content: Add supervision mix metrics (manual / reviewed / auto-add) for selected pending files using TagFeedbackStore + catalog state
    status: completed
  - id: train-dialog-warnings
    content: Show soft Marginal banner in train preview for weak-supervision batches; keep Start enabled
    status: completed
  - id: docs-supervision
    content: Document manual vs interrogated semantics and gating rules in training-flow.md §11
    status: completed
isProject: false
---

# DeepDanbooru Training: Manual vs Interrogated Tags

## Your scenario (25 files, all interrogated, all accepted, no new tags)

**Expected train dialog behavior today:**

| Check | Result |
|-------|--------|
| Pending files | 25 (each accept calls `MarkFileDirty` → pending file queue) |
| Pending new tags | 0 (base Danbooru tags like `1girl` are already in `tags.txt`; only tags **not** in `tags.txt` enter `m_NewTags` via `AddNewTag`) |
| Per-tag minimum (`DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG = 10`) | **Does not apply** — readiness only enforces this when `nPendingTags > 0` ([`AssessDeepDanbooruTrainReadiness`](src/DeepDanbooru.cpp) lines 1208–1216) |
| File minimum (`DD_MIN_PENDING_FILES_FINETUNE = 5`) | Passes |
| Start button | **Enabled** (Good tier: 25 ≥ 10 recommended files, no blocking new tags) |
| Training outcome section | Lists many **existing tags (fine-tuned)**; **no new tags** |

So your intuition is right: with zero pending new tags, thresholds are file-count-driven, not per-existing-tag blocking. Existing tags may appear in the coverage list for context if thinly represented (&lt;20 positives), but they do **not** disable Start ([`docs/training-flow.md`](docs/training-flow.md) §11: “Only pending new tags block training”).

```mermaid
flowchart TD
  subgraph eligibility [Train eligibility today]
    PendingFile[Pending file with tags in Tags.db]
    PendingNewTag[Tag not in tags.txt]
    PendingFile --> Sync[Sync to training DB]
    PendingNewTag --> Expand[Append tags.txt + expand head]
    PendingNewTag --> NewTagGate["Per-tag gate: >=10 positives in selection"]
    PendingFile --> FileGate["File gate: >=5 selected files"]
    ExistingTag[Existing tags.txt tag on file] --> Sync
    ExistingTag --> FineTune[Fine-tune head weights]
  end
```

---

## Should training care about manual vs interrogated source?

**Recommendation: treat Tags.db as ground truth for labels; treat source as supervision *quality*, not a hard filter.**

Rationale aligned with current architecture ([`docs/training-flow.md`](docs/training-flow.md) §11):

- **Training labels** always come from catalog tags synced to `posts.tag_string`.
- **`feedback.sqlite`** is already the provenance layer (source `danbooru` / `clip` / `manual`, accept/reject, score, session) — used for CLIP LoRA, score bias, and train-dialog context, **not** for excluding rows at sync time.
- **Manual add/remove** and **accepted suggestions** both call `MarkFileDirty` — the pending queue is intentionally source-agnostic.
- **Accept in the suggestion dialog is human supervision**, even if low-effort. Rejections are implicit negatives (omitted from catalog).

Hard-blocking interrogated-only batches would fight the documented bootstrap loop (interrogate → review → train → interrogate again) in [`docs/training-flow.md`](docs/training-flow.md) §10.

### Supervision strength (conceptual tiers)

| Provenance | Trust for DD train | Notes |
|------------|-------------------|-------|
| Manual tag add/edit | Highest | Deliberate ground truth |
| Suggestion accepted in dialog | Medium | Explicit OK; rejections logged |
| Auto-add all suggestions | Lowest | No per-tag review; still logged as accepts |
| Tags already on file confirmed in dialog | Medium-high | Treated as accepted in `LogInterrogationFeedback` |

**Do not** stop syncing interrogated tags. **Do** surface weak-supervision batches in the train preview so the user can decide.

---

## Does fine-tuning on purely interrogated labels make sense?

**Yes, conditionally — and your app already encodes the right asymmetry.**

### When it is sensible (your case)

- Tags are **existing vocabulary** (already in `tags.txt`): head weights are initialized; you are doing **domain adaptation** (your library’s style/subjects), not cold-starting new columns.
- User **reviewed and accepted** suggestions: not fully automatic pseudo-labeling.
- **Head-only** mode with small batch (25 files): low risk of catastrophic drift; matches recommended mode for &lt;150 pending files.

Value: ResNet head learns correlations specific to your images even if labels originated from the same model family.

### When it is risky

- **Auto-add** with no manual anchors → error amplification (model eating its own outputs).
- **Pending new tags** with thin coverage → random head columns; correctly gated today (≥10 positives per new tag).
- **Large interrogated-only batch** with systematic false positives (e.g. CLIP custom tags before promotion) → reinforces mistakes. CLIP custom concepts belong on the **CLIP LoRA → promote → DD train** path first ([`docs/training-flow.md`](docs/training-flow.md) §3, §9).

### Self-reinforcement is a quality concern, not an eligibility bug

Training on model-suggested base tags is standard **self-training / pseudo-labeling**. It becomes harmful when there is no human correction signal and no diversity. Your accept-all workflow still has *some* signal; auto-add has much less.

---

## Recommended design (v1 philosophy → v2 enhancements)

### Keep (current, correct)

1. **File-centric pending queue** — any catalog change queues the file; sync uses all tags on selected files.
2. **Per-tag count gates only for pending new tags** — cold-start protection for expanded vocabulary.
3. **Existing-tag fine-tune is allowed with only the 5-file minimum** — appropriate for domain adaptation.
4. **Feedback store stays metadata** — don’t strip interrogated tags from sync.

### Add (soft UX, no hard block by default)

1. **Supervision summary in train preview** (extend existing `ddFeedback` section):
   - Count files/tags by source: manual / reviewed accept / auto-add-only session.
   - Banner when selection is **100% auto-add** or **0 manual tags**: e.g. “Labels are model-generated; consider spot-checking or adding manual tags before training.”
   - Downgrade readiness display to **Marginal** (still enabled) for weak-supervision batches — distinct from **Insufficient** (disabled).

2. **Separate “blocking” vs “informational” in coverage UI** — today existing tags below 20 positives show in coverage but don’t block; make that distinction clearer in copy so users don’t confuse informational rows with gates.

3. **Outcome section clarity** — when no new tags: emphasize “fine-tuning existing classifier on N files” so users understand why Start is available without new-tag thresholds.

### Defer to planned maturity work (harder rules later)

Tracked in docs as Linear follow-ups:

- **[Follow-up B](docs/training-flow.md)** — existing-tag fine-tune gating (optional minimum diversity, anchor tags).
- **[TAG-22](docs/training-flow.md)** — tag maturity v2/v3 (acceptance rate, diversity, rejection signal).

Use `feedback.sqlite` + optional per-file-tag provenance in Tags.db (future) to compute maturity scores. Example future rule: “allow train, but warn until ≥1 manual tag or ≥3 reviewed sessions with rejects present.”

### Optional strict setting (power user, off by default)

- Setting: **“Require manual tags in pending batch before DD train”** — mirrors your override-safeguards pattern; default off so bootstrap workflow stays frictionless.

---

## Direct answers to your questions

1. **Should we consider manual vs interrogation when selecting trainable files?**  
   **Not for hard eligibility.** Use provenance for warnings, readiness tier, and future maturity — not to hide otherwise-valid pending files.

2. **If there are no new tags, does the threshold apply?**  
   **The blocking per-tag threshold (10 positives) applies only to pending new tags.** Your 25-file interrogated batch clears on file count alone.

3. **Should training be available for purely interrogated sets?**  
   **Yes, especially for existing vocabulary + reviewed accepts + head-only.** Treat auto-add-only batches as Marginal with a clear warning, not Blocked.

4. **Does fine-tuning on self-labeled data make sense?**  
   **Yes for domain adaptation; risky for vocabulary expansion and auto-add loops.** The pipeline already separates these: new tags get strict gates + expand-model; existing tags get lighter gates.

---

## If you want implementation next

Minimal, high-value change set (no change to sync semantics):

| Change | Files |
|--------|-------|
| Compute supervision mix for selected pending files from `TagFeedbackStore` + tag-on-file state | [`DeepDanbooru.cpp`](src/DeepDanbooru.cpp), [`TagFeedbackStore.cpp`](src/TagFeedbackStore.cpp) |
| Show supervision banner + adjust readiness tier (Marginal warning, not block) | [`DeepDanbooruTrainDialog.cpp`](src/DeepDanbooruTrainDialog.cpp) |
| Document supervision semantics | [`docs/training-flow.md`](docs/training-flow.md) §11 |
| Strings EN/KO | [`lang/English.xml`](lang/English.xml), [`lang/Korean.xml`](lang/Korean.xml) |

No change recommended to `SyncAndTrain` label selection unless/until TAG-22 maturity rules are defined.
