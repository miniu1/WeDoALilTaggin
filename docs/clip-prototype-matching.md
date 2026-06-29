# CLIP Prototype Matching & Competitive Filtering

Deep dive on **why** prototype scores behave the way they do, how the spread filter works, and validated test cases.

**Start here for the full picture:** [CLIP sidecar — architecture & interrogation guide](clip-sidecar.md)

Related: [Training & model feedback guide](training-flow.md)

---

## When CLIP runs

In **Hybrid** backend (Settings → AI model), DeepDanbooru handles baseline tags from `tags.txt.model_backup`, and CLIP handles:

- Tags listed in `tags.txt` as **expanded** (post-backup additions), and
- **Catalog-only** tags — names you created in Taggin that are **not** in the project `tags.txt`.

Manual tags on files feed the **exemplar manifest** when the tag name is CLIP-eligible. Model status (Settings → AI model) shows exemplar counts and the active **filter profile**.

---

## Scoring pipeline

For each CLIP candidate tag, `interrogate.py` computes two signals:

| Signal | Meaning |
|--------|---------|
| **Text score** | Max cosine similarity between the query image and CLIP text prompts |
| **Prototype score** | Max cosine similarity between the query image and **your manually tagged exemplar images** |

**Final score per tag:**

- If the tag has **≥ 1 exemplar** → use **prototype score only**
- If the tag has **no exemplars** → use **text score only**

---

## Why unrelated anime scores ~0.65–0.70

CLIP ViT-B-32 clusters **all anime-style images** fairly close in embedding space. An unrelated anime image can reach **0.55–0.70** prototype similarity against *any* anime exemplar — gondola memes, glitch horror, generic portraits — even when concepts are visually distinct to a human.

| Image type | Typical raw prototype range |
|------------|----------------------------|
| True match | **0.75–1.0** |
| Wrong concept, same domain (anime) | **0.55–0.70** |
| Unrelated photo | **0.20–0.50** |

This is a **CLIP limitation** for fine-grained discrimination within one visual domain, not a Taggin bug.

---

## Why gondola and horaes scores cluster together

On a generic anime portrait, you might see something like:

| Tag | Raw prototype |
|-----|---------------|
| horaes | 0.679 |
| gondola | 0.670 |
| gondola_meme | 0.670 |

**Spread = 0.009** — all three are essentially tied.

CLIP’s embedding captures shared “anime illustration” features: cel shading, line art, face geometry, color distribution. It does **not** reliably separate meme creatures from glitch aesthetics from OK-hand portraits unless the image is very close to one exemplar set. Gondola and horaes exemplars are both anime-adjacent training signal; unrelated anime queries land near both.

That is why absolute thresholds (0.22) and even “pick the highest tag” fail: the highest tag might be wrong by **0.01**, with a score that *looks* confident (0.67+) but is only generic domain similarity.

---

## Why the spread filter works

**Ambiguity suppression** asks a different question than “is this score high enough?”

> Among *my* custom tags, does CLIP see **any** clear winner on this image?

Algorithm:

1. Compute raw prototype score for every exemplar-backed tag
2. `spread = max(scores) − min(scores)`
3. If `spread < ambiguity_spread` (default **0.05**) → **suppress all**

On the JOY portrait, spread **0.009** means CLIP’s embedding is in an undifferentiated region relative to your tag library — no tag is meaningfully ahead. Returning nothing is correct.

On a true gondola image, gondola tags might score **0.76–0.77** while horaes scores **0.69**. Spread **≈ 0.08** → not ambiguous; floor and margin filters proceed.

On a true horaes image, horaes might score **1.0** while gondola tags score **~0.64**. Large spread + high floor → only horaes passes.

The spread filter is specifically for **multi-tag ambiguity**, not for single-tag decisions (those use prototype floor).

---

## Filter summary

| Filter | Default (ViT-B-32) | Role |
|--------|-------------------|------|
| **Prototype floor** | 0.72 | Reject generic anime false-positive band |
| **Ambiguity spread** | 0.05 | Suppress all when no tag clearly wins |
| **Relative margin** | 0.08 | Drop runner-up tags after a clear winner survives |
| **CLIP threshold** | 0.22 (Settings) | Text-only tags without exemplars |

Cutoffs come from `scripts/taggin_clip/profiles.json` — see [Profile system](clip-sidecar.md#6-profile-system-profilesjson).

---

## Validated test cases

After introducing floor + ambiguity + margin (ViT-B-32 profile):

| Query | Expected | Result |
|-------|----------|--------|
| New gondola image | `gondola`, `gondola_meme` | ✓ |
| New glitch / horaes aesthetic | `horaes` | ✓ |
| New Lain image | No custom tags | ✓ |
| JOY OK-hand portrait | No custom tags | ✓ (ambiguous cluster) |
| Hatsune Miku | No custom tags | ✓ (below floor) |
| Catalog gondola stargazing | `gondola`, `gondola_meme` | ✓ |
| Horaes exemplar | `horaes` only | ✓ |

---

## Suggestion dialog (debug mode)

When **CLIP interrogation debug** is enabled:

- **Main list** — selectable suggestions
- **Footer** — scored but not suggested; label mentions 0.22 but tags may have failed floor, ambiguity, or margin instead

---

## Practical tips

1. **Distinct exemplars** — 2–3 clear images per concept
2. **Expect raw scores 0.55–0.70 on wrong anime** — filters exist because CLIP does this
3. **Related tags co-suggest** — `gondola` + `gondola_meme` within margin is normal
4. **Change CLIP model → re-profile** — edit `profiles.json` for the new model entry
5. **Check Model status** — shows active profile and cutoff values

---

## Key files

| File | Role |
|------|------|
| [clip-sidecar.md](clip-sidecar.md) | Full sidecar architecture |
| `scripts/taggin_clip/interrogate.py` | Scoring + filters |
| `scripts/taggin_clip/profiles.json` | Model-specific cutoffs |
| `src/ClipProfiles.cpp` | `C++` profile loader |
| `src/ClipInterrogator.cpp` | Invokes Python with profile |

---

*WeDoALilTaggin — CLIP prototype matching deep dive.*
