# Spatial Image Interrogation ? Research (TAG-56)

Feasibility research for hover-linked tag ? region highlights during (and eventually outside) interrogation.

Related:

- [TAG-56](https://linear.app/danielkorbin/issue/TAG-56/research-spatial-image-interrogationclassification) ? this research
- [TAG-12](https://linear.app/danielkorbin/issue/TAG-12/have-image-preview-alongside-interrogation-tag-suggestion-popup) ? image preview in suggestion dialog (**Done**; prerequisite met)
- [DeepDanbooru ResNet v3 architecture & CAM map](deepdanbooru-resnet-v3-architecture.md) ? network layers + heatmap?image scaling
- [CLIP sidecar guide](clip-sidecar.md)
- [Training & interrogation flow](training-flow.md)

---

## 1. Product vision

Two everyday surfaces share the same interaction model:

| Surface | When | Desired behavior |
|---------|------|------------------|
| **Interrogation dialog** | After AI suggests tags | Hover suggestion ? highlight region on preview |
| **File details (primary browse UX)** | Open image from catalog or library | Hover tag chip ? highlight region; hover image ? highlight related tags on the side |
| Catalog info panel (secondary) | Thumbnail selected, tags in `FileTagsPanel` | Tag hover can work; region highlight on tiny thumbs is weak ? prefer opening file details |

Library does not show image+tags side-by-side itself; opening a file navigates to **`FileDetailsView`**, which is the natural permanent home for this feature.

**Mental model:** spatial maps explain ?where does this tag live on *this* image,? whether the tag is a fresh suggestion or already applied.

---

## 2. Current state (as of research)

### Pipeline

```
UI controller
  ? InterrogateFileAsync
    ? IAiInterrogationModel ? CAiManager ? CAiInterrogationService
      ? DeepDanbooru backend (python -m deepdanbooru evaluate)
      ? CLIP backend (scripts/taggin_clip/interrogate.py)
      ? MergeTagSuggestions
    ? TagSuggestionDialog (image left, tag lists right)
```

### What models return today

`CTagSuggestion` / `CInterrogateImageResult` (`src/Ai/InterrogationTypes.h`) carry only:

- tag name
- score
- source (`Primary` = DD, `Secondary` = CLIP)

**No bounding boxes, masks, heatmaps, or patch grids.**

| Backend | Spatial output today |
|---------|----------------------|
| DeepDanbooru | None ? text lines `(score) tag` from `evaluate` |
| CLIP | None ? whole-image cosine similarity JSON |

### UI readiness

| Piece | Status |
|-------|--------|
| Image preview beside suggestions | **Done** (`TagSuggestionDialog` + `ImagePreviewPanel`) |
| Letterboxed draw layout | Exists (`ImageLayout::ComputeScaledImageLayout`) |
| Overlay paint pattern | Partial (`ImagePreviewViewer` maximize button / `m_bRepaintOverlayOnly`) |
| Tag-list ? image hover wiring | **Missing** |
| Spatial fields in DTOs | **Missing** |

---

## 3. Feasibility verdict

| Question | Answer |
|----------|--------|
| Is the feature feasible? | **Yes**, with model-side work + DTO/UI extensions |
| Can current interrogation APIs do it unchanged? | **No** ? they only return global scores |
| Is TAG-12 still blocking? | **No** ? preview is already in the dialog |
| Best first backend? | **DeepDanbooru Grad-CAM / CAM** (architecture + existing tooling) |
| Can vanilla CLIP localize natively? | **No** ? needs patch scoring, attention/Grad-CAM, or a companion model |

---

## 4. Approach options

### A. DeepDanbooru CAM / Grad-CAM (recommended Phase 1)

**Why it fits:** Taggin?s DD model (`resnet_custom_v3`) is ResNet backbone ? `conv_gap` (1?1 conv + global average pool) ? per-tag sigmoid. That is exactly the architecture Zhou et al. designed **Class Activation Mapping (CAM)** for: the classifier weights can be projected back onto the last convolutional feature map to form a per-tag heatmap **without backpropagation**.

See **?9** for the full CAM / Grad-CAM / upstream-CLI comparison, formulas, Taggin sidecar sketch, and heatmap?region?UI mapping.

**Integration shape for Taggin (summary):**

1. Prefer a **Taggin-owned evaluate+localize script** using **true CAM** (not upstream `grad-cam` PNG dump).
2. One forward pass ? tag scores + last-conv activations; for each top-N tag, project `conv_gap` weights ? normalized heatmap grid.
3. Return structured JSON (scores + compact float grids); extend `CTagSuggestion` with optional `CSpatialHeatmap`.
4. Dialog hover ? upsample grid onto letterboxed image via `ImageLayout` ? translucent overlay (optional threshold ? bbox/contour).

**Pros:** Best fit for DD; CAM is cheap after one forward; strong for object-like tags.  
**Cons:** Coarse resolution; not instance segmentation; style/global tags may flood the frame; DTO/protocol change required.

**Cost controls:** top-N only; one-shot scores+maps; feature toggle; skip maps with near-uniform variance.

### B. CLIP patch / attention localization (Phase 2 for secondary tags)

Vanilla CLIP in `interrogate.py` does one `encode_image` for the whole image. Options:

| Method | Quality | Cost | Notes |
|--------|---------|------|-------|
| Sliding-window / patch grid CLIP | Medium | High (many encodes) | Simple; coarse grid |
| ViT attention / CLIP-CAM | Medium | Medium | Needs model introspection |
| CLIPSeg | Higher (masks) | New model dependency | Text?mask; not our current OpenCLIP path |
| CLIP + SAM | Highest UX | Heavy deps + latency | Segment then classify crops |

**Recommendation:** Do **not** block Phase 1 on CLIP spatial. For expanded/catalog-only tags, either:

- show ?no region available? until Phase 2, or
- ship a cheap patch-grid prototype later for CLIP-owned tags only.

### C. Dedicated detectors / segmenters (Phase 3+, optional)

YOLO / DETR / SAM-style pipelines give boxes/masks, then map tags onto regions. Strong for object nouns (`cat`, `sword`), weak for style/meta tags (`masterpiece`, `looking_at_viewer`). Adds large dependency and training/ops surface area ? overkill until Grad-CAM + UI prove the interaction.

### D. UI-only mock / heuristic (not recommended as product)

Fake highlights (center crop, saliency without tag conditioning) would teach the wrong mental model. Skip except for throwaway UX prototypes.

---

## 5. Recommended phased plan

```mermaid
flowchart TD
  P0[Phase 0: Research TAG-56] --> P1[Phase 1: CAM engine + shared overlay widget]
  P1 --> P2[Phase 2: File details bidirectional hover]
  P2 --> P3[Phase 3: Interrogation dialog reuse]
  P3 --> P4[Phase 4: Cache / CLIP / catalog polish]
```

**Product priority shift:** File details is the *standing* UX (every open). The interrogation dialog is episodic. Build the **localization engine + overlay widget** first, wire **`FileDetailsView`** next, then reuse the same pieces in `TagSuggestionDialog`.

### Phase 1 ? CAM localization service (shared)

1. **Python:** Taggin CAM sidecar (?9) ? given image path + optional tag name list, return heatmaps (and scores if full evaluate).
2. **DTO / model API:** e.g. `IAiInterrogationModel::LocalizeTagsAsync(file, tagNames, callback)` or a small `IAiSpatialModel` ? UI never calls Python/managers directly.
3. **Shared overlay:** `ImagePreviewViewer` API: `SetActiveHeatmap(...)` / clear; paint via `ImageLayout`.
4. Settings: enable spatial linking; max tags; variance skip.

### Phase 2 ? File details / library open (primary product surface)

Hook points already exist:

| Piece | Today | Change |
|-------|--------|--------|
| `FileDetailsView` | `ImagePreviewPanel` left, tag **chips** right | Chip enter/leave ? controller ? set heatmap |
| `FileDetailsViewController` | Click navigate / interrogate | Handle hover intents; request localize if cache miss |
| `DetailWidgets::TagChip` / `NavChip` | Click only | Raise hover events to view/controller |
| `ImagePreviewViewer` | Motion only for maximize | Motion ? sample heatmaps ? highlight matching chips |
| Open path | Catalog activate / Library open ? `FileDetails` | On `Activate`/`SetFile`, kick off async localize for current tags (or lazy on first hover) |

**Catalog** (`FileTagsPanel` + thumbnails): support tag-list hover highlighting later; do not invest in thumbnail region overlays first.

### Phase 3 ? Interrogation dialog

Same overlay + hover wiring on `TagSuggestionDialog` / checklist. Suggestions may arrive *with* spatial payloads from evaluate+CAM in one shot (avoids a second localize call).

### Phase 4 ? Persistence, CLIP, polish

- Optional DB/disk cache of heatmaps keyed by `(file fingerprint, model fingerprint, tag)`
- CLIP spatial for non-DD tags
- Catalog panel niceties; maximize-dialog overlay parity

See **?10** for browse-mode data strategy (why file details needs more than ?remember last interrogation?).

---

## 6. Design constraints (Taggin-specific)

| Constraint | Implication |
|------------|-------------|
| MVC + mediator | Spatial produce in AI/Python; UI via model API (`AiInterrogation` / future spatial interface) |
| Subprocess ML | Async worker + `CallAfter`; never block UI on CAM |
| wx paint path | Shared overlay on `ImagePreviewViewer`; letterbox via `ImageLayout` |
| Hybrid tags | DD vocabulary tags get CAM; CLIP-only / unknown-to-DD tags may have empty spatial until Phase 4 |
| Applied tags ? suggestions | File details must localize **tags already on the file**, not only live suggestions |
| Auto-add mode | Dialog skipped; file details still needs spatial independently |
| Performance | Cap tag count; cache per open; lazy-on-hover option |

### Suggested DTO sketch (implementation later)

```cpp
struct CSpatialHeatmap
{
	unsigned int unWidth;   /* e.g. 32 */
	unsigned int unHeight;  /* e.g. 32 */
	std::vector<float> Heatmap; /* row-major, values in [0,1] */
};

struct CTagSuggestion
{
	std::string            sTag;
	float                  fScore;
	EInterrogationSource   eSource;
	/* optional: empty = no localization */
	CSpatialHeatmap        Spatial;
};

/* Browse / file-details path: localize existing tags without a full suggestion list */
struct CTagLocalization
{
	std::string     sTag;
	CSpatialHeatmap Spatial;
	float           fModelScore; /* optional: current DD score for this tag on this image */
};

struct CLocalizeTagsResult
{
	std::vector<CTagLocalization> Localizations;
	/* model canvas + content rect ? see ?9.5 */
};
```

Binary packing / PNG overlays are alternatives if float grids prove awkward over the process boundary.

---

## 7. Risks and open questions

| Risk / question | Mitigation / decision needed |
|-----------------|------------------------------|
| Upstream `grad-cam` is input saliency + PNG folders | Do not use as product path; Taggin CAM script ? JSON grids (?9) |
| Finding the exact last-conv / `conv_gap` weight layout | One-time layer discovery per model type; fail soft to scores-only |
| Global / style tags light up entire image | Skip overlay when heatmap variance is low |
| Multi-instance tags (`2girls`) | Soft multi-blob map, not instance segmentation ? set UX expectations |
| Heatmap latency | CAM after one forward is cheap; still cap top-N + feature toggle |
| Preprocess mismatch drifts highlights | Same load path as evaluate; return `spatial_meta` content rect |
| Coordinate correctness with letterboxing / maximize | Unit-test `ImageLayout` + manual QA on tall/wide images |
| No persisted spatial data for applied tags today | Browse mode must **recompute or cache** (?10) ? cannot rely on suggestion dialog alone |
| Manual tags / CLIP-only tags | CAM only for tags in DD vocabulary; others: no overlay or Phase-4 CLIP spatial |
| Localize on every file open feels slow | Warm on activate with progress-less background; or lazy on first hover; session cache |

---

## 8. Recommendation

**Treat file details bidirectional hover as a first-class goal**, not a late add-on.

Follow-up implementation order:

1. **CAM localization service** + shared `ImagePreviewViewer` overlay (?9).
2. **`FileDetailsView`**: tag chip ? image hover using maps for tags currently on the file (?10).
3. Reuse in **`TagSuggestionDialog`**.
4. Optional cache / CLIP / catalog polish.

**Out of scope for TAG-56 itself:** product feature code beyond this research document.

---

## 9. Deep dive: CAM / Grad-CAM for DeepDanbooru tag heatmaps

This section expands Phase 1: how to turn a DD tag score into a spatial highlight the UI can render.

### 9.1 Three methods people call ?Grad-CAM? (only one is ideal for Taggin)

| Method | What it differentiates / uses | Output | Fit for `resnet_custom_v3` |
|--------|-------------------------------|--------|----------------------------|
| **CAM** (Zhou et al., 2016) | Classifier weights ? last-conv activations | Coarse per-tag heatmap | **Best** ? DD ends in `conv_gap` (GAP head) |
| **Grad-CAM** (Selvaraju et al., 2017) | ?(tag score) / ?(last-conv activations), then weighted sum of maps | Coarse per-tag heatmap | Good fallback if head isn?t pure GAP |
| **Upstream DD `grad-cam` CLI** | ?(tag score) / ?(**input pixels**) | Noisy input-space saliency | **Misnamed**; usable for experiments, poor product default |

Upstream source (`deepdanbooru/commands/grad_cam.py`) does:

```python
# Pseudocode of actual upstream behavior
loss = sum(output_mask * model(x))   # mask selects one tag logit
grads = d(loss) / d(x)               # gradient w.r.t. INPUT IMAGE
# then quantile clip, abs, normalize, median_filter ? PNG
```

That is **vanilla gradient saliency**, not Grad-CAM. It:

- needs a backward pass **per tag** through the full network
- is high-resolution but noisy (hence the median filter)
- does not reuse the last-conv feature geometry CAM is built on

**Taggin recommendation:** implement **true CAM** in a Taggin sidecar. Keep Grad-CAM as optional validation. Do **not** shell out to upstream `grad-cam` for the product path (PNG folders + wrong algorithm).

### 9.2 Why CAM matches DeepDanbooru exactly

From upstream `create_resnet_custom_v3`:

```
image (H?W?3)
  ? ResNet bottleneck stack (final_pool=False)   # preserves spatial map
  ? conv_gap(x, output_dim)                      # 1?1 conv + GAP ? tag logits
  ? sigmoid
```

Conceptually:

```
A_k(x, y)     = activation of channel k at spatial cell (x, y)   # last conv tensor, shape [h, w, K]
F_k           = mean_{x,y} A_k(x, y)                             # GAP
logit_c       = sum_k w_k^c * F_k + b_c                          # before sigmoid
score_c       = sigmoid(logit_c)
```

Because the logit is a **linear combination of spatially pooled channels**, the same weights define a spatial map:

\[
M_c(x, y) = \mathrm{ReLU}\left(\sum_k w_k^{c}\, A_k(x, y)\right)
\]

Then normalize \(M_c\) to \([0,1]\) for the UI.

**Intuition:** channels that the tag?s classifier trusts get high \(w_k^c\); wherever those channels fire in the image, the heatmap lights up.

**Grad-CAM generalization** (same layer, but weights from gradients):

\[
\alpha_k^{c} = \mathrm{mean}_{x,y}\,\frac{\partial \mathrm{logit}_c}{\partial A_k(x,y)},
\quad
M_c(x,y) = \mathrm{ReLU}\left(\sum_k \alpha_k^{c}\, A_k(x,y)\right)
\]

For a pure GAP linear head, Grad-CAM?s \(\alpha_k^{c}\) is proportional to \(w_k^{c}\), so CAM and Grad-CAM agree (up to scaling). Prefer CAM: **no backprop**, one cached \(A\), O(K?h?w) per tag.

### 9.3 Algorithm (Taggin Phase-1 sidecar)

```mermaid
flowchart TD
  Img[Load + preprocess image to model H?W] --> Fwd[Single forward pass]
  Fwd --> Scores[Sigmoid tag scores]
  Fwd --> Act["Capture last-conv activations A: h?w?K"]
  Fwd --> W["Read conv_gap / classifier weights w_k^c"]
  Scores --> TopN[Select tags: score ? threshold, top-N]
  TopN --> Loop[For each selected tag c]
  Act --> Loop
  W --> Loop
  Loop --> Map["M = ReLU(sum_k w_k^c * A_k)"]
  Map --> Norm[Min-max or max-norm to 0..1]
  Norm --> Pack[Pack float grid or downsample to e.g. 32?32]
  Pack --> JSON[Emit JSON: suggestions + heatmaps]
```

#### Concrete TensorFlow/Keras steps

1. Load project model + `tags.txt` (same as evaluate).
2. Build a small auxiliary model (or use intermediate layer API):
   - inputs: image
   - outputs: `[last_conv_tensor, logits_or_sigmoid]`
   - Identify last conv as the tensor **feeding** `conv_gap` (inspect `model.layers` once; cache layer name per project/model type).
3. Run one `predict` / `GradientTape`-free forward ? `A`, `scores`.
4. Extract weights for tag \(c\):
   - If `conv_gap` is a 1?1 Conv2D over channels then GAP: weight shape is typically `[1, 1, K, num_tags]` or equivalent dense-after-GAP `[K, num_tags]`.
   - Slice column/vector \(w^{c}\).
5. For each selected tag:
   ```python
   # A: (h, w, K), w_c: (K,)
   M = np.maximum(0.0, np.tensordot(A, w_c, axes=([2], [0])))  # (h, w)
   M = M / (M.max() + eps)  # or (M - M.min()) / (M.max() - M.min() + eps)
   ```
6. Optionally downsample with area averaging to a fixed UI grid (e.g. 32?32) before JSON encode.
7. Emit alongside scores (example schema):

```json
{
  "suggestions": [
    {
      "tag": "cat_ears",
      "score": 0.91,
      "source": "danbooru",
      "spatial": {
        "width": 32,
        "height": 32,
        "values": [0.0, 0.02, "... row-major floats 0..1 ..."]
      }
    }
  ]
}
```

Compression options if JSON size hurts: base64 of `float16` / `uint8` packed bytes, or omit values below a floor.

### 9.4 Heatmap ? ?region? for UI (soft vs hard)

CAM gives a **soft field**, not a bounding box. Product options:

| Mode | How | UX |
|------|-----|----|
| **A. Soft overlay (recommended default)** | Upsample \(M\) to displayed image rect; draw translucent colormap (or single-tint alpha = \(M\)) | Feels like ?where the model looked?; honest about uncertainty |
| **B. Threshold blob** | \(M \ge \tau\) ? binary mask; optional morphological open/close | Cleaner ?highlight region?; \(\tau\) needs tuning (e.g. 0.4?0.6) |
| **C. Bounding box** | Axis-aligned box around thresholded blob (or largest connected component) | Simple affordance; loses shape; bad for multi-blob tags |
| **D. Contour** | Outline of thresholded mask | Nice for hover; still not instance-aware |

**Bidirectional hover (image ? tags)** uses the soft field directly:

```
client (u,v)
  ? ImageLayout inverse map ? image pixel (i,j) in letterboxed content
  ? map to heatmap cell (x,y)
  ? for each tag, if M_tag[x,y] ? ?_hover, highlight that tag in the list
```

Sort matching tags by \(M_tag[x,y]\) (or by \(M \times score\)) so the strongest local tag floats up.

### 9.5 Coordinate mapping (model space ? UI)

Three rectangles to keep straight:

1. **Model input** ? DD evaluate size (from `model.input_shape`, often square e.g. 512?512 after DD?s load/letterbox).
2. **Native image** ? file pixel size.
3. **Displayed rect** ? `ImageLayout::ComputeScaledImageLayout` letterbox inside the preview client area.

Pipeline for **tag ? overlay**:

```
heatmap cell (x,y) in [0..h)?[0..w)
  ? normalize to [0,1]?
  ? map onto model-input image content
  ? if DD letterboxed the native image into the model square, undo that
     (same rules DD used in load_image_for_evaluate)
  ? map native image ? displayed draw rect (ImageLayout)
  ? paint overlay only inside draw rect (not letterbox bars)
```

**Critical:** localization must use the **same preprocess** as scoring (resize/pad/crop). Otherwise highlights drift. Prefer computing \(M\) in model-input space and storing that grid; C++ only knows how to map model-space ? display if we also document DD?s load geometry (or return the content rect metadata in JSON: `content_x/y/w/h` inside the model canvas).

Suggested JSON metadata:

```json
"spatial_meta": {
  "model_width": 512,
  "model_height": 512,
  "content_x": 0,
  "content_y": 64,
  "content_width": 512,
  "content_height": 384
}
```

### 9.6 Performance model

| Step | Cost |
|------|------|
| One forward (already needed for scores) | Dominates |
| Capture \(A\) | Negligible if taken from same forward |
| CAM for one tag | \(O(K \cdot h \cdot w)\) matvec ? cheap vs forward |
| CAM for top-N (e.g. 30) | Still small vs ResNet forward |
| Grad-CAM per tag | Extra backward through conv stack ? much heavier |
| Upstream input-saliency per tag | Full backward to pixels ? heaviest + noisy |

**Practical defaults:** threshold as today?s evaluate UI threshold; `N ? 40`; heatmap stored at native last-conv size or downsampled to 32?32; feature flag to skip spatial entirely.

Rough last-conv size: with several stride-2 stages on a 512 input, expect on the order of **16?16 to 32?32** spatial cells (exact size depends on the v3 stack). That is already UI-friendly; upsampling bicubic/bilinear to the preview is enough.

### 9.7 Quality expectations & failure modes

| Tag type | Typical CAM behavior |
|----------|----------------------|
| Localized object / part (`cat_ears`, `necktie`, `ahoge`) | Tight-ish blob on the part |
| Multi-instance (`2girls`, `multiple_girls`) | Often covers all instances as one soft region ? **not** separate instances |
| Scene / global (`outdoors`, `blue_sky`) | Broad activation; may cover most of the frame |
| Style / meta (`masterpiece`, `highres`, `looking_at_viewer`) | Diffuse or unstable ? consider suppressing overlay when variance of \(M\) is low |
| Wrong high-confidence tag | Heatmap still ?explains? the wrong decision ? useful for debugging, not ground truth |

**Do not claim segmentation accuracy.** Market as ?model attention / evidence map.?

### 9.8 Implementation placement in Taggin

| Layer | Change |
|-------|--------|
| Python | New script e.g. `scripts/taggin_dd/evaluate_with_cam.py` (or extend DD invoke path) ? scores + CAM grids |
| `CDeepDanbooruModelBackend` / `DeepDanbooru.cpp` | Parse spatial fields; fill DTO |
| `InterrogationTypes.h` | Optional `CSpatialHeatmap` on `CTagSuggestion` |
| Merger | Preserve spatial when DD owns the tag; CLIP tags leave spatial empty |
| `IAiInterrogationModel` | Pass-through only |
| `TagSuggestionDialog` + `ImagePreviewViewer` | Hover ? set active heatmap ? paint overlay |

### 9.9 Pseudocode (CAM core)

```python
def cam_heatmap(activations, tag_weights):
    # activations: (h, w, K) float32
    # tag_weights: (K,) float32  ? column of conv_gap / dense weights for tag c
    heatmap = np.tensordot(activations, tag_weights, axes=([2], [0]))
    heatmap = np.maximum(heatmap, 0.0)
    peak = float(heatmap.max())
    if peak <= 1e-8:
        return np.zeros_like(heatmap, dtype=np.float32)
    return (heatmap / peak).astype(np.float32)


def evaluate_with_cam(model, image_batch, tags, threshold, top_n, last_conv_layer):
    aux = tf.keras.Model(
        model.inputs,
        [model.get_layer(last_conv_layer).output, model.output],
    )
    A, scores = aux.predict(image_batch, verbose=0)
    A = A[0]          # (h, w, K)
    scores = scores[0]

    weights = get_classifier_channel_weights(model)  # (K, num_tags)

    ranked = sorted(
        ((i, tags[i], float(scores[i])) for i in range(len(tags))),
        key=lambda t: t[2],
        reverse=True,
    )
    selected = [t for t in ranked if t[2] >= threshold][:top_n]

    suggestions = []
    for idx, name, score in selected:
        spatial = cam_heatmap(A, weights[:, idx])
        suggestions.append({
            "tag": name,
            "score": score,
            "source": "danbooru",
            "spatial": {
                "width": int(spatial.shape[1]),
                "height": int(spatial.shape[0]),
                "values": spatial.reshape(-1).tolist(),
            },
        })
    return suggestions
```

(`get_classifier_channel_weights` must match the real `conv_gap` layer layout in the loaded `.h5` ? verify once against `model.summary()` / layer weights shapes.)

### 9.10 Decision for Phase-1 implementation

1. **Algorithm:** CAM on last conv before `conv_gap` (not upstream input-saliency CLI).
2. **Transport:** compact `[0,1]` float grid + `spatial_meta` content rect.
3. **UI default:** soft alpha overlay; optional threshold blob later.
4. **Scope:** Shared localization API usable by **file details** and the suggestion dialog (?10); UI may ship file details first.
5. **Fallback:** if layer discovery fails, return empty spatial rather than calling upstream `grad-cam`.

---

## 10. Browse mode: catalog / library ? file details

The standing product moment is: user opens an image, sees it beside its tags, and explores associations by hovering. That is **`FileDetailsView`** (from catalog double-click or library open). It is **not** the same data path as interrogation.

### 10.1 Why interrogation alone is not enough

| Fact | Implication |
|------|-------------|
| Applied tags live on `PFile::getTags()` after accept/manual add | Suggestions (and any maps computed with them) are discarded when the dialog closes |
| No per-file suggestion/spatial cache exists today | Opening file details has **zero** heatmaps unless we recompute or persist |
| Feedback DB logs accept/reject scores, not maps | Cannot reconstruct regions from `interrogation_feedback` |
| Auto-add skips the dialog | Many users would never see dialog-only spatial UX |

So browse mode needs an explicit **localize-existing-tags** path: *given this image and these tag names, produce heatmaps*.

### 10.2 UX target (file details)

```
??????????????????????????????????????????????????
?                     ?  Tags: [cat_ears] [1girl]?
?   Image preview     ?         [blue_eyes] ...  ?
?   (+ soft overlay)  ?                          ?
?                     ?  Attrs / entities ...    ?
??????????????????????????????????????????????????

Hover tag chip  ? overlay that tag?s region on the image
Hover image pt  ? emphasize chips whose map is hot at that point
Leave           ? clear overlay / chip emphasis
```

Catalog?s `FileTagsPanel` can later highlight list rows on tag hover, but **region painting belongs on the large preview** in file details first.

### 10.3 When to compute maps

| Strategy | Behavior | Pros | Cons |
|----------|----------|------|------|
| **A. Eager on open** | `Activate`/`SetFile` starts `LocalizeTagsAsync` for all (or capped) tags on the file | Hover is instant once ready | Brief work on every open |
| **B. Lazy on first hover** | First chip enter or image motion triggers localize | No cost if user never hovers | First hover latency |
| **C. Hybrid (recommended)** | Session/memory cache per `(file id/path, model fingerprint)`; eager warm optional; lazy fill misses | Fast repeats; controlled cost | Need invalidate on tag add/remove / model change |
| **D. Persist to DB/disk** | Store grids with file or sidecar cache | Survives restart | Schema, invalidation, storage size |

**Phase 2 recommendation:** **C** ? in-memory session cache + async localize (eager warm when opening file details if spatial feature enabled). Persist (**D**) only if latency/UX demands it later.

Invalidate cache when:

- tags on the file change (add/remove)
- DD project / model file fingerprint changes
- spatial feature toggled off/on (optional clear)

### 10.4 Which tags get maps

| Tag on file | Localize with CAM? |
|-------------|-------------------|
| Name present in DD `tags.txt` (baseline or expanded after training) | **Yes** ? CAM uses that column?s weights |
| Catalog-only / CLIP-only name not in DD vocab | **Not yet** ? empty spatial (Phase 4 CLIP or skip) |
| Manual vs interrogation origin | **Same** ? CAM explains model evidence for the name on this image; origin does not matter |

Optional filter: skip tags whose current DD score is below a floor (weak evidence ? weak/noisy maps). Still allow hover to show ?no strong region.?

### 10.5 API sketch (mediator)

```cpp
/* On IAiInterrogationModel (or dedicated spatial interface) */
void LocalizeTagsAsync(
	PFile pFile,
	const std::vector<std::string>& TagNames,
	std::function<void(const CLocalizeTagsResult&)> Callback);
```

`FileDetailsViewController`:

1. On file set ? collect tag names from `pFile->getTags()` (cap N).
2. Call `Models()->AiInterrogation().LocalizeTagsAsync(...)`.
3. Hold `unordered_map<string, CSpatialHeatmap>` for the view session.
4. Chip hover ? `m_pImage->SetActiveHeatmap(map)`.
5. Image motion ? for each cached map, sample cell ? `SetChipHighlighted(tag, hot)`.

Views throw hover events up; controller owns cache and model calls (MVC).

### 10.6 Interaction with interrogation

```mermaid
flowchart LR
  Browse[Open FileDetails] --> Loc[LocalizeTagsAsync\nexisting tag names]
  Interrogate[Interrogate] --> Suggest[Suggestions + optional CAM]
  Suggest --> Dialog[TagSuggestionDialog overlay]
  Suggest -->|user accepts| Tags[Tags on file]
  Tags --> Browse
  Loc --> Overlay[Shared ImagePreviewViewer overlay]
  Dialog --> Overlay
```

One CAM engine serves both. Interrogation may attach maps to suggestions to avoid a second pass in the dialog; file details always uses localize-by-name.

### 10.7 Performance budget (browse)

- Typical file: tens of tags, not thousands -- localize only tags on the file (not full 9k vocab).
- One forward + CAM for ~20-50 columns is usually acceptable vs full evaluate over all tags.
- Show UI immediately; overlays appear when callback fires (no modal wait).
- If Python cold-start hurts, consider a long-lived helper later (out of scope for first cut).

### 10.8 Decision for browse / file-details

1. **Primary surface:** `FileDetailsView` (catalog/library open).
2. **Data path:** `LocalizeTagsAsync` for applied tag names -- independent of suggestion dialog.
3. **Cache:** session memory first; persist later if needed.
4. **Shared UI:** same heatmap overlay widget as interrogation.
5. **Catalog thumbs:** defer region overlays; optional list-row highlight only.

---

## 11. Phase 1 implementation (shipped on TAG-56 branch)

Locked choices vs earlier research notes:

| Topic | Phase 1 decision |
|-------|------------------|
| Transport | Taggin JSON CAM sidecar (`scripts/taggin_dd/localize.py`), not evaluate text lines |
| Store key | `filepath + tag name` (suggestions may lack DB tag IDs until accept) |
| Persist | Only accepted tags in `ApplyInterrogationResults` -- not all interrogation hits |
| Dialog | Ephemeral heatmaps on `CTagSuggestion` for hover |
| File details | Store first; `LocalizeTagsAsync` for misses; graceful no-op if empty/fail |
| Overlay | Soft translucent upsample via `ImageHeatmapLayout` + `spatial_meta` |

### Key components

- **DTO:** `CSpatialHeatmap` / `CSpatialMeta` on `CTagSuggestion` (`InterrogationTypes.h`)
- **Python:** evaluate+CAM and localize modes emit JSON with `spatial` + `spatial_meta`
- **Store:** `CHeatmapStore` writes `heatmaps.sqlite` beside the executable; owned by `CAiManager`
- **Model API:** `IAiInterrogationModel::{Get,Store,Remove}Heatmap` + `LocalizeTagsAsync`
- **UI:** `ImagePreviewViewer::SetActiveHeatmap`; wired in `TagSuggestionDialog` and `FileDetailsViewController`

### Out of scope (still)

CLIP spatial, catalog thumbnail overlays, upstream `grad-cam` CLI.
