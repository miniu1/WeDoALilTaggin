#!/usr/bin/env python3
"""Sanity check: feedback CSV RFC 4180 quoting round-trips via csv.DictReader."""
from __future__ import annotations

import csv
import io
import sys


def format_csv_field(value: str) -> str:
    """Mirror C++ FormatCsvField (Util.cpp) for format-contract testing."""
    if not any(c in value for c in ',\"\r\n'):
        return value
    return '"' + value.replace('"', '""') + '"'


def build_test_csv() -> str:
    header = "image_path,tag,score,model_source,accepted"
    data_rows = [
        (
            r"C:\Users\test\my,pictures\img.jpg",
            'tag_with"quote',
            "1.0",
            "clip",
            "1",
        ),
        (
            "/home/user/normal.jpg",
            "multi\nline\ntag",
            "0.5",
            "manual",
            "1",
        ),
    ]
    lines = [header]
    for image_path, tag, score, model_source, accepted in data_rows:
        lines.append(
            ",".join(
                [
                    format_csv_field(image_path),
                    format_csv_field(tag),
                    score,
                    format_csv_field(model_source),
                    accepted,
                ]
            )
        )
    return "\n".join(lines) + "\n"


def main() -> int:
    content = build_test_csv()
    reader = csv.DictReader(io.StringIO(content))
    rows = list(reader)

    if len(rows) != 2:
        print(f"expected 2 data rows, got {len(rows)}", file=sys.stderr)
        return 1

    if rows[0]["image_path"] != r"C:\Users\test\my,pictures\img.jpg":
        print("comma in path did not round-trip", file=sys.stderr)
        return 1

    if rows[0]["tag"] != 'tag_with"quote':
        print("quote in tag did not round-trip", file=sys.stderr)
        return 1

    if rows[1]["tag"] != "multi\nline\ntag":
        print("newline in tag did not round-trip", file=sys.stderr)
        return 1

    if rows[1]["model_source"] != "manual":
        print("model_source did not round-trip", file=sys.stderr)
        return 1

    print("test_feedback_csv: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
