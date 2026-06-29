"""Render docs/diagrams/*.mmd to PNG via Kroki (https://kroki.io)."""
import json
import urllib.error
import urllib.request
from pathlib import Path

DIAGRAMS = Path(__file__).resolve().parent / "diagrams"
KROKI_URL = "https://kroki.io"


def render_mermaid(mmd_path: Path, png_path: Path) -> None:
    source = mmd_path.read_text(encoding="utf-8")
    payload = json.dumps(
        {
            "diagram_source": source,
            "diagram_type": "mermaid",
            "output_format": "png",
        }
    ).encode("utf-8")
    req = urllib.request.Request(
        KROKI_URL,
        data=payload,
        headers={
            "Content-Type": "application/json",
            "User-Agent": "WeDoALilTaggin-docs/1.0",
        },
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=120) as resp:
        png_path.write_bytes(resp.read())
    print(f"OK  {png_path.name}")


def main() -> None:
    files = sorted(DIAGRAMS.glob("*.mmd"))
    if not files:
        raise SystemExit(f"No .mmd files in {DIAGRAMS}")
    for mmd in files:
        png = mmd.with_suffix(".png")
        try:
            render_mermaid(mmd, png)
        except urllib.error.HTTPError as e:
            body = e.read().decode("utf-8", errors="replace")
            raise SystemExit(f"Kroki failed for {mmd.name}: HTTP {e.code}\n{body}") from e


if __name__ == "__main__":
    main()
