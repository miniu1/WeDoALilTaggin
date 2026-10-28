# DeepDanbooru `resnet_custom_v3` — Network & CAM Visualization

Architecture reference for Taggin’s DeepDanbooru project, sourced from the local package at `G:\DeepDanbooru\deepdanbooru\` and project settings in `G:\DeepDanbooru\WeDoALilTaggin\project.json`.

Related: [Spatial interrogation research](spatial-interrogation-research.md) (TAG-56).

---

## 1. Project settings (your install)

| Setting | Value |
|---------|--------|
| Model | `resnet_custom_v3` |
| Model file | `model-resnet_custom_v3.h5` |
| Input size | **512 × 512 × 3** (`image_width` / `image_height`) |
| Source | `G:\DeepDanbooru\deepdanbooru\model\resnet.py` → `create_resnet_custom_v3` |
| Head | `conv_gap` in `model\layers\__init__.py` |

---

## 2. End-to-end network (high level)

```mermaid
flowchart TB
  subgraph Input["Input"]
    File[Native image\nany W×H]
    Prep["load_image_for_evaluate\nresize keep AR + pad → 512×512"]
    Tensor["Model tensor\n1×512×512×3"]
  end

  subgraph Backbone["resnet_original_bottleneck_model\nfinal_pool=False"]
    Stem["Stem\n7×7 conv s2 → MaxPool s2"]
    S0["Stage 0 — 256 ch\ninc s1 + 2 blocks"]
    S1["Stage 1 — 512 ch\ninc s2 + 7 blocks"]
    S2["Stage 2 — 1024 ch\ninc s2 + 19 blocks"]
    S3["Stage 3 — 1024 ch\ninc s2 + 19 blocks"]
    S4["Stage 4 — 2048 ch\ninc s2 + 2 blocks"]
    S5["Stage 5 — 4096 ch\ninc s2 + 2 blocks"]
    B["Backbone feature map B\n≈ 4×4×4096"]
  end

  subgraph Head["conv_gap + sigmoid"]
    Conv1x1["1×1 Conv2D\nfilters = num_tags\nno bias"]
    T["Tag spatial tensor T\n≈ 4×4×num_tags\n★ CAM lives here"]
    GAP["GlobalAveragePooling2D"]
    Logits["Logits\nnum_tags"]
    Sig["Sigmoid"]
    Scores["Tag scores\nnum_tags"]
  end

  File --> Prep --> Tensor --> Stem --> S0 --> S1 --> S2 --> S3 --> S4 --> S5 --> B
  B --> Conv1x1 --> T --> GAP --> Logits --> Sig --> Scores
```

---

## 3. Spatial size through the backbone (512 input)

Downsampling comes from:

1. Stem `conv_bn_relu` **7×7, stride 2**
2. Stem `MaxPool2D` **3×3, stride 2**
3. Each stage `i > 0`: `resnet_bottleneck_inc_block` with **3×3 stride 2**

| Step | Spatial size (H×W) | Channels (approx) |
|------|--------------------|-------------------|
| Model input | 512×512 | 3 |
| After stem conv s2 | 256×256 | 64 (`256/4`) |
| After max-pool s2 | 128×128 | 64 |
| After stage 0 (no s2) | 128×128 | 256 |
| After stage 1 | 64×64 | 512 |
| After stage 2 | 32×32 | 1024 |
| After stage 3 | 16×16 | 1024 |
| After stage 4 | 8×8 | 2048 |
| After stage 5 (= **B**) | **4×4** | **4096** |
| After 1×1 `conv_gap` (= **T**) | **4×4** | **num_tags** (~9k) |
| After GAP | 1×1 per tag | num_tags |
| After sigmoid | scores | num_tags |

So for a 512×512 Taggin project, the CAM grid is typically **4×4** floats per tag — very coarse. The UI **upsamples** that grid onto the displayed image. It will look soft/blob-like, not pixel-sharp segmentation.

```mermaid
flowchart LR
  A["512×512"] --> B["256"] --> C["128"] --> D["128"] --> E["64"] --> F["32"] --> G["16"] --> H["8"] --> I["4×4 CAM"]
```

---

## 4. Layer building blocks (from source)

### 4.1 `conv` / `conv_bn` / `conv_bn_relu`

```
Conv2D (no bias) → BatchNorm → [ReLU]
```

Defined in `deepdanbooru\model\layers\__init__.py`.

### 4.2 Bottleneck block (same resolution)

```mermaid
flowchart LR
  X[Input] --> C1["1×1 conv_bn_relu\ninter_filters"]
  C1 --> C2["3×3 conv_bn_relu\ninter_filters"]
  C2 --> C3["1×1 conv_bn\noutput_filters"]
  X --> Add
  C3 --> Add[Add]
  Add --> Relu[ReLU]
```

`inter_filters = output_filters // 4`.

### 4.3 Increase / downsample block (`resnet_bottleneck_inc_block`)

Same as bottleneck, but the 3×3 (and matching shortcut 1×1) use stride 2 when entering a new stage (`i > 0`).

### 4.4 `conv_gap` (classifier head) — where CAM comes from

```python
# G:\DeepDanbooru\deepdanbooru\model\layers\__init__.py
def conv_gap(x, output_filters, kernel_size=(1, 1)):
    x = conv(x, filters=output_filters, kernel_size=kernel_size)  # 1×1 → num_tags channels
    x = tf.keras.layers.GlobalAveragePooling2D()(x)
    return x
```

```mermaid
flowchart TB
  B["B: h×w×4096"] --> Conv["1×1 Conv2D\nfilters=num_tags"]
  Conv --> T["T: h×w×num_tags"]
  T --> GAP["GAP over h×w"]
  GAP --> L["logits: num_tags"]

  T -.->|"channel c = spatial map for tag c"| CAM["CAM heatmap M_c"]
```

**Important:** because the 1×1 expands to one channel per tag *before* GAP, **true CAM for tag `c` is simply channel `c` of `T`** (then ReLU + normalize). You do not need a separate dense-weight projection for the default Taggin path.

---

## 5. Aux model for CAM (same weights, extra tap)

```mermaid
flowchart TB
  In[model.inputs\n512×512×3] --> Shared[Shared backbone + 1×1 Conv]
  Shared --> T["output 1: spatial_layer.output\nT ≈ 4×4×num_tags"]
  Shared --> Out["output 2: model.output\nscores ≈ num_tags"]
```

```python
aux = tf.keras.Model(
    inputs=model.inputs,
    outputs=[spatial_layer.output, model.output],  # pre-GAP T, and sigmoid scores
)
T, scores = aux.predict(batch)  # one inference / forward pass
# heatmap for tag index c:
M = np.maximum(T[0, :, :, c], 0.0)
M = M / (M.max() + 1e-8)
```

`spatial_layer` = the `Conv2D` whose `filters == num_tags` (the 1×1 inside `conv_gap`).

---

## 6. Heatmap vs image dimensions (your question)

**Yes:** the heatmap encompasses the **model input tensor** (512×512), not the file’s native pixel grid.

**Yes:** you must **scale / map** that coarse grid onto whatever you draw (native image and/or preview widget). Heatmap `width`×`height` (e.g. 4×4) will **not** equal the original image size.

### Preprocess (actual DD evaluate path)

From `deepdanbooru\data\__init__.py` → `load_image_for_evaluate`:

1. Decode image  
2. `tf.image.resize(..., preserve_aspect_ratio=True)` toward 512×512  
3. `transform_and_pad_image` → pad to exact **512×512** (letterbox-style pad)

```mermaid
flowchart LR
  Native["Original\ne.g. 1920×1080"] --> Fit["Scale to fit\ninside 512×512"]
  Fit --> Pad["Pad to 512×512\nmodel tensor"]
  Pad --> Net[ResNet]
  Net --> Heat["CAM grid\ne.g. 4×4"]
  Heat --> Up["Upsample to 512×512\nmodel space"]
  Up --> Unpad["Ignore / crop pad\nmap to content"]
  Unpad --> NativeMap["Map onto original\nor preview draw rect"]
```

| Space | What covers it |
|-------|----------------|
| Heatmap grid (e.g. 4×4) | Full **model canvas** (including pad cells) |
| Upsampled 512×512 map | Same canvas, smoother |
| Original image | Only the **content** region inside that canvas (inverse of resize+pad) |
| Preview widget | Content region mapped again through `ImageLayout` letterbox |

So you do **not** store a “box start” for the heatmap itself (it always starts at model `(0,0)`). You **do** need geometry to go:

`heatmap cell → model canvas → content rect → original/display pixels`

If you skip content-rect handling, overlays can spill onto pad or stretch incorrectly on non-square images.

### Scaling intuition

```
heatmap cell (cx, cy) in [0, H_hm) × [0, W_hm)
  u = (cx + 0.5) / W_hm
  v = (cy + 0.5) / H_hm
  → point on 512×512 model canvas
  → if inside content rect, normalize to content [0,1]²
  → scale to native width/height or to ImagePreview draw rect
```

Bilinear upsample of the 4×4 (or whatever `T`’s H×W is) onto the content rect is enough for a soft overlay.

---

## 7. `resnet_custom_v3` stage recipe (source constants)

From `create_resnet_custom_v3`:

```text
filter_sizes = [256, 512, 1024, 1024, 2048, 4096]
repeat_sizes = [2, 7, 19, 19, 2, 2]
```

Each stage `i`: one `inc` block + `repeat_sizes[i]` bottleneck blocks.  
`final_pool=False` so spatial maps survive into `conv_gap`.

Other variants (`v1`/`v2`/`v4`) use the same head pattern; only stage widths/depths change. Taggin’s project uses **v3 @ 512**.

---

## 8. Files to read in `G:\DeepDanbooru\deepdanbooru\`

| Path | Why |
|------|-----|
| `model\resnet.py` | `create_resnet_custom_v3`, backbone stages |
| `model\layers\__init__.py` | `conv_gap`, conv helpers |
| `data\__init__.py` | `load_image_for_evaluate` (resize + pad) |
| `image\__init__.py` | `transform_and_pad_image` |
| `commands\evaluate.py` | Score-only path Taggin calls today |
| `commands\grad_cam.py` | Upstream input-saliency CLI (not true CAM) |

---

## 9. Takeaways for Taggin spatial UI

1. Tap **`T`** (1×1 conv output before GAP) for per-tag heatmaps.  
2. Expect a **tiny** grid (≈4×4 at 512 input) — upsample for display.  
3. Heatmap aligns to the **512×512 tensor**, including pads.  
4. Map tensor → content → preview; original image size ≠ heatmap size.  
5. `aux.predict()` is a normal inference forward pass sharing the loaded weights.
