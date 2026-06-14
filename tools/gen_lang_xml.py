#!/usr/bin/env python3
"""Generate lang/English.xml and lang/Korean.xml from Localization.cpp wxT assignments."""

import re
import xml.sax.saxutils
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CPP = ROOT / "src" / "Localization.cpp"
LANG_DIR = ROOT / "lang"


def decode_wx_string(s: str) -> str:
    """Decode wxT string content: \\uXXXX, \\n, \\t, \\\\."""
    out = []
    i = 0
    while i < len(s):
        if s[i] == "\\" and i + 1 < len(s):
            nxt = s[i + 1]
            if nxt == "u" and i + 5 < len(s):
                out.append(chr(int(s[i + 2 : i + 6], 16)))
                i += 6
                continue
            if nxt == "n":
                out.append("\n")
                i += 2
                continue
            if nxt == "t":
                out.append("\t")
                i += 2
                continue
            if nxt == "\\":
                out.append("\\")
                i += 2
                continue
        out.append(s[i])
        i += 1
    return "".join(out)


def extract_assignments(block: str) -> dict[str, str]:
    entries: dict[str, str] = {}
    pending_key = None
    pending_parts: list[str] = []

    for line in block.splitlines():
        km = re.search(
            r"translations\[STRING_ID::(STR_[A-Z0-9_]+)\]\s*(?:=\s*wxT\(\"((?:[^\"\\]|\\.)*)\"|=\s*$)",
            line,
        )
        if km:
            if pending_key and pending_parts:
                entries[pending_key] = decode_wx_string("".join(pending_parts))
            pending_key = km.group(1)
            if km.group(2) is not None:
                pending_parts = [km.group(2)]
                if line.rstrip().endswith(");"):
                    entries[pending_key] = decode_wx_string("".join(pending_parts))
                    pending_key = None
                    pending_parts = []
            else:
                pending_parts = []
            continue

        wxm = re.search(r'^\s*wxT\("((?:[^"\\]|\\.)*)"', line)
        if pending_key and wxm:
            pending_parts = [wxm.group(1)]
            if line.rstrip().endswith(");"):
                entries[pending_key] = decode_wx_string("".join(pending_parts))
                pending_key = None
                pending_parts = []
            continue

        if pending_key:
            cm = re.search(r'^\s*"((?:[^"\\]|\\.)*)"', line)
            if cm:
                pending_parts.append(cm.group(1))
                if line.rstrip().endswith(");"):
                    entries[pending_key] = decode_wx_string("".join(pending_parts))
                    pending_key = None
                    pending_parts = []

    return entries


def extract_function_body(text: str, signature: str) -> str:
    m = re.search(re.escape(signature) + r"\s*\{", text)
    if not m:
        raise SystemExit(f"Could not find {signature}")
    start = m.end()
    depth = 1
    i = start
    while i < len(text) and depth:
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
        i += 1
    return text[start : i - 1]


def xml_escape_text(value: str) -> str:
    """Escape for XML text; represent control chars as \\n/\\t literals."""
    value = value.replace("\\", "\\\\")
    value = value.replace("\n", "\\n")
    value = value.replace("\t", "\\t")
    return xml.sax.saxutils.escape(value, entities={"\"": "&quot;", "'": "&apos;"})


def write_xml(path: Path, language: str, entries: dict[str, str]) -> None:
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<translations language="{language}">',
    ]
    for key in sorted(entries.keys()):
        text = xml_escape_text(entries[key])
        lines.append(f'  <string key="{key}">{text}</string>')
    lines.append("</translations>")
    lines.append("")
    path.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    cpp = CPP.read_text(encoding="utf-8")
    english = extract_assignments(
        extract_function_body(
            cpp,
            "std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)",
        )
    )
    korean = extract_assignments(
        extract_function_body(cpp, "std::map<STRING_ID, wxString> BuildKoreanTranslations()")
    )

    LANG_DIR.mkdir(exist_ok=True)
    write_xml(LANG_DIR / "English.xml", "English", english)
    write_xml(LANG_DIR / "Korean.xml", "Korean", korean)
    print(f"Wrote {LANG_DIR / 'English.xml'} ({len(english)} strings)")
    print(f"Wrote {LANG_DIR / 'Korean.xml'} ({len(korean)} strings)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
