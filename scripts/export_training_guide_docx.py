"""Build docs/training-flow.docx with embedded flowchart images."""
from pathlib import Path

from docx import Document
from docx.enum.text import WD_PARAGRAPH_ALIGNMENT
from docx.shared import Inches, Pt

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "training-flow.docx"
DIAGRAMS = ROOT / "docs" / "diagrams"


def add_table(doc, headers, rows):
    table = doc.add_table(rows=1 + len(rows), cols=len(headers))
    table.style = "Table Grid"
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = h
        for p in hdr[i].paragraphs:
            for r in p.runs:
                r.bold = True
    for ri, row in enumerate(rows):
        cells = table.rows[ri + 1].cells
        for ci, val in enumerate(row):
            cells[ci].text = str(val)
    doc.add_paragraph()


def add_diagram(doc, stem: str) -> None:
    png = DIAGRAMS / f"{stem}.png"
    if not png.is_file():
        doc.add_paragraph(f"[Diagram missing: {png.name}. Run: python docs/render_diagrams.py]")
        return
    doc.add_picture(str(png), width=Inches(6.5))
    doc.add_paragraph()


def main():
    doc = Document()
    style = doc.styles["Normal"]
    style.font.name = "Calibri"
    style.font.size = Pt(11)

    title = doc.add_heading("WeDoALilTaggin", 0)
    title.alignment = WD_PARAGRAPH_ALIGNMENT.CENTER
    sub = doc.add_paragraph("Training & Model Feedback Guide")
    sub.alignment = WD_PARAGRAPH_ALIGNMENT.CENTER
    sub.runs[0].italic = True
    doc.add_paragraph(
        "A reference for how tagging, interrogation, DeepDanbooru training, "
        "and CLIP hybrid feedback work in this application."
    )

    doc.add_heading("1. The Two Worlds", level=1)
    add_diagram(doc, "01-two-worlds")
    doc.add_paragraph(
        "Taggin keeps your catalog and exports a training snapshot to DeepDanbooru. "
        "Tags.db is the source of truth; DeepDanbooru project files update when you run Train."
    )
    add_table(
        doc,
        ["Component", "Location", "Role"],
        [
            ("Catalog", "Tags.db", "Files, tags, entities — source of truth"),
            ("Pending queue", "settings.ini", "Files/tags waiting to sync on next Train"),
            ("Feedback log", "feedback.sqlite", "CLIP accept/reject history"),
            ("Training DB", "training.sqlite", "DeepDanbooru posts table"),
            ("Training images", "training/images/", "MD5-named image copies"),
            ("Vocabulary", "tags.txt", "One tag name per line"),
            ("Model", "model-resnet_custom_v3.h5", "ResNet classifier"),
            ("Backup vocab", "tags.txt.model_backup", "Tags present before any expand"),
        ],
    )

    doc.add_heading("2. Building the Pending Queue", level=1)
    add_diagram(doc, "02-pending-queue")
    doc.add_paragraph("Nothing trains until something is pending.")
    add_table(
        doc,
        ["Event", "Queued as"],
        [
            ("New image added to library", "Pending file"),
            ("Tags changed on an image", "Pending file (re-sync)"),
            ("New tag name not in tags.txt", "Pending tag"),
            ("CLIP tag auto-promoted (≥ N accepts)", "Pending tag"),
        ],
    )
    doc.add_paragraph(
        "Code paths: AddNewFile, FileModel::MarkFileDirty, AddNewTag, SuggestionRouter promotion. "
        "Queue persisted in settings.ini. Train is blocked when both pending counts are zero."
    )

    doc.add_heading("3. Interrogation (Separate from Training)", level=1)
    add_diagram(doc, "03-interrogation")
    doc.add_paragraph(
        "Interrogate produces suggestions only — it does not train models."
    )
    add_table(
        doc,
        ["Mode", "Behavior"],
        [
            ("Hybrid (default)", "Danbooru for base tags; CLIP for expanded/custom tags"),
            ("Danbooru only", "ResNet evaluate only"),
            ("CLIP only", "interrogate.py only"),
        ],
    )
    for step in [
        "Background thread runs interrogation",
        "Danbooru: deepdanbooru evaluate — base tags (in tags.txt.model_backup)",
        "CLIP: scripts/taggin_clip/interrogate.py — expanded + custom tags",
        "Results merged and ranked by score",
        "Suggestion dialog shows tag, score, and source (danbooru / clip)",
        "Accept/reject logged to feedback.sqlite",
        "Accepted tags applied to Tags.db",
    ]:
        doc.add_paragraph(step, style="List Number")
    add_table(
        doc,
        ["Tag type", "Interrogation source", "Training path"],
        [
            ("In tags.txt.model_backup (~9176 base tags)", "Danbooru ResNet", "train-project"),
            ("Expanded / custom tags", "CLIP zero-shot", "Optional LoRA → promote → Danbooru train"),
        ],
    )

    doc.add_heading("4. DeepDanbooru Training Pipeline", level=1)
    add_diagram(doc, "04-train-pipeline")
    doc.add_paragraph("Menu: Train DeepDanbooru")
    doc.add_heading("Phase A — Sync", level=2)
    for step in [
        "Copy images → training/images/",
        "INSERT/UPDATE training.sqlite (posts.tag_string)",
        "Append new tags → tags.txt",
        "Clear pending queue",
    ]:
        doc.add_paragraph(step, style="List Bullet")
    doc.add_heading("Phase B — Expand model (if needed)", level=2)
    doc.add_paragraph(
        "python -m deepdanbooru expand-model --project-path <project>\n"
        "New tag columns initialized (~0.5). Training aborts if expand fails."
    )
    doc.add_heading("Phase C — Fine-tune", level=2)
    doc.add_paragraph(
        "python -m deepdanbooru train-project --project-path <project> "
        "--source-model <existing.h5> --epoch-count N --learning-rate LR "
        "[--head-only] [--new-images-file <manifest>] [--skip-checkpoints]"
    )

    doc.add_heading("5. Adaptive Training Parameters", level=1)
    add_diagram(doc, "05-adaptive-params")
    add_table(
        doc,
        ["Condition", "Typical recommendation"],
        [
            ("Pending files = 0 AND pending tags = 0", "Blocked — Start disabled"),
            ("DB < 100 images + model exists", "1 epoch, LR ×0.01, head-only, pending-images, skip-checkpoints"),
            ("≤10 files, ≤3 tags", "2 epochs, LR ×0.05, head-only"),
            ("≤50 files or ≤10 tags", "5 epochs, LR ×0.2, head-only"),
            ("Larger batches", "Up to 8 epochs, LR ×0.5, full model possible"),
        ],
    )
    doc.add_paragraph(
        "For ~17 images, expect head-only, 1 epoch, very low LR — conservative to protect the pretrained backbone."
    )

    doc.add_heading("6. What Head-Only Means", level=1)
    add_diagram(doc, "06-head-only")
    doc.add_paragraph(
        "Image → [Frozen ResNet backbone] → features → [Trainable conv_gap head] → sigmoid per tag\n\n"
        "Backbone stays frozen (keeps Danbooru base-tag knowledge). Only the classifier head updates. "
        "New tag columns need many examples; CLIP handles few-shot custom concepts better."
    )

    doc.add_heading("7. End-to-End Lifecycle", level=1)
    add_diagram(doc, "07-lifecycle")
    for step in [
        "Tag images in Taggin → Tags.db + pending queue",
        "Interrogate (hybrid) → Danbooru base + CLIP custom suggestions",
        "Review accept/reject → feedback logged",
        "Train DeepDanbooru when pending > 0 → sync, expand, train-project",
        "Interrogate again → improved ResNet for base tags; CLIP for custom until Danbooru learns enough",
    ]:
        doc.add_paragraph(step, style="List Number")

    doc.add_heading("8. CLIP LoRA Training (Optional)", level=1)
    add_diagram(doc, "08-clip-lora")
    doc.add_paragraph("Settings → Train CLIP LoRA from feedback (separate from Danbooru train).")
    for step in [
        "feedback.sqlite exports accepted pairs to CSV",
        "train_lora.py runs (requires peft)",
        "Output: clip_lora.pt",
        "Next CLIP interrogation loads the adapter",
    ]:
        doc.add_paragraph(step, style="List Number")

    doc.add_heading("9. Quick Reference", level=1)
    add_table(
        doc,
        ["Step", "Where", "When"],
        [
            ("Tag images", "Tags.db", "As you work"),
            ("Queue changes", "settings.ini pending", "On tag/file edits"),
            ("Interrogate", "Hybrid router", "On demand"),
            ("Feedback log", "feedback.sqlite", "After suggestion review"),
            ("Sync training data", "training.sqlite + images", "On Train Start"),
            ("Expand vocabulary", "expand-model", "Train, if new tags"),
            ("Fine-tune ResNet", "train-project", "Train, after sync"),
            ("CLIP LoRA", "Settings button", "Manual, optional"),
        ],
    )

    doc.add_heading("10. Practical Notes (Small Collections)", level=1)
    notes = [
        "Interrogate first — CLIP for custom tags; Danbooru for ~9k base vocabulary.",
        "Train when pending > 0 — after new files or new tag names.",
        "Use recommended head-only settings for <100 images.",
        "Don't expect new Danbooru tags from 1–5 examples — use CLIP first.",
        "tags.txt.model_backup marks standard vs expanded interrogation thresholds.",
    ]
    for n in notes:
        doc.add_paragraph(n, style="List Number")

    doc.add_heading("Key Source Files", level=1)
    add_table(
        doc,
        ["File", "Purpose"],
        [
            ("src/Ui.cpp", "OnTrainDeepDanbooru menu handler"),
            ("src/DeepDanbooru.cpp", "Sync, expand, train, recommended params"),
            ("src/DeepDanbooruTrainDialog.cpp", "Train preview dialog"),
            ("src/SuggestionRouter.cpp", "Hybrid interrogation merge"),
            ("src/ClipInterrogator.cpp", "CLIP Python subprocess"),
            ("src/TagFeedbackStore.cpp", "Accept/reject persistence"),
            ("scripts/taggin_clip/interrogate.py", "CLIP zero-shot"),
            ("scripts/taggin_clip/train_lora.py", "Optional LoRA"),
        ],
    )

    doc.add_paragraph()
    p = doc.add_paragraph("Generated for WeDoALilTaggin.")
    p.runs[0].italic = True

    OUT.parent.mkdir(parents=True, exist_ok=True)
    doc.save(OUT)
    print(f"Wrote {OUT}")


if __name__ == "__main__":
    main()
