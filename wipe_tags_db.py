"""
Delete all rows from the tagging SQLite database (schema unchanged).
Default DB: Tags.db next to this script (same as project root).

Usage:
  python wipe_tags_db.py
  python wipe_tags_db.py path\\to\\other.db
"""

from __future__ import annotations

import argparse
import sqlite3
import sys
from pathlib import Path

TABLES = [
    "attribute_values",
    "file_tags",
    "file_attributes",
    "file_entities",
    "entity_tags",
    "entity_attributes",
    "entity_sub_entities",
    "files",
    "entities",
    "attributes",
    "tags",
]


def wipe_database(db_path: Path) -> None:
    if not db_path.is_file():
        print(f"Error: database file not found: {db_path}", file=sys.stderr)
        sys.exit(1)

    con = sqlite3.connect(db_path)
    try:
        cur = con.cursor()
        cur.execute("PRAGMA foreign_keys = OFF")
        for name in TABLES:
            cur.execute(f"DELETE FROM {name}")
        placeholders = ",".join("?" * len(TABLES))
        cur.execute(
            f"DELETE FROM sqlite_sequence WHERE name IN ({placeholders})",
            TABLES,
        )
        con.commit()
        cur.execute("VACUUM")
    finally:
        con.close()

    print(f"Wiped: {db_path.resolve()}")


def main() -> None:
    default_db = Path(__file__).resolve().parent / "Tags.db"
    parser = argparse.ArgumentParser(description="Clear all data from the tagging database.")
    parser.add_argument(
        "db",
        nargs="?",
        type=Path,
        default=default_db,
        help=f"path to SQLite file (default: {default_db})",
    )
    args = parser.parse_args()
    wipe_database(args.db)


if __name__ == "__main__":
    main()
