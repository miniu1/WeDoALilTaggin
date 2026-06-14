#!/usr/bin/env python3
"""Emit kStringTable C++ initializer from English translations."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CPP = ROOT / "src" / "Localization.cpp"


def decode_wx_string(s: str) -> str:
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


def encode_cpp_wx(value: str) -> str:
    parts = []
    for ch in value:
        o = ord(ch)
        if ch == "\\":
            parts.append("\\\\")
        elif ch == '"':
            parts.append('\\"')
        elif ch == "\n":
            parts.append("\\n")
        elif ch == "\t":
            parts.append("\\t")
        elif o < 0x20 or o > 0x7E:
            parts.append(f"\\u{o:04x}")
        else:
            parts.append(ch)
    return "".join(parts)


def main() -> int:
    cpp = CPP.read_text(encoding="utf-8")
    english = extract_assignments(
        extract_function_body(
            cpp,
            "std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)",
        )
    )

    lines = ["static const StringEntry kStringTable[] = {"]
    for key in sorted(english.keys(), key=lambda k: list(english.keys()).index(k) if k in english else k):
        pass
    # preserve enum order from Localization.h
    header = (ROOT / "src" / "Localization.h").read_text(encoding="utf-8")
    enum_keys = re.findall(r"\b(STR_[A-Z0-9_]+)\b", header.split("enum class STRING_ID")[1].split("};")[0])
    for key in enum_keys:
        if key not in english:
            raise SystemExit(f"Missing English entry for {key}")
        val = encode_cpp_wx(english[key])
        lines.append(f'\t{{ STRING_ID::{key}, wxT("{key}"), wxT("{val}") }},')
    lines.append("};")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
