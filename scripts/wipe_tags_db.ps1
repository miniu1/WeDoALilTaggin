#!/usr/bin/env pwsh
# Wipe Tags.db and recreate empty tables from WeDoALilTaggin.sql.
# Run from repo root or scripts/:  .\scripts\wipe_tags_db.ps1
#
# Close the app first if possible. If the file is locked, the script
# still drops/recreates tables in place.

$ErrorActionPreference = "Stop"

$RepoRoot  = Split-Path -Parent $PSScriptRoot
$DbPath    = Join-Path $RepoRoot "Tags.db"
$SchemaSql = Join-Path $RepoRoot "WeDoALilTaggin.sql"

if (-not (Test-Path $SchemaSql)) {
    Write-Error "Schema file not found: $SchemaSql"
}

$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) {
    Write-Error "python not found on PATH."
}

$Helper = Join-Path $env:TEMP "taggin_wipe_tags_db.py"
@'
import os
import sqlite3
import sys

db_path = sys.argv[1]
sql_path = sys.argv[2]

with open(sql_path, "r", encoding="utf-8") as f:
    schema = f.read()

removed = False
if os.path.exists(db_path):
    try:
        os.remove(db_path)
        removed = True
    except OSError as ex:
        print(f"Could not delete {db_path} ({ex}); wiping tables in place.")

conn = sqlite3.connect(db_path)
try:
    conn.execute("PRAGMA foreign_keys = OFF")
    tables = [
        row[0]
        for row in conn.execute(
            "SELECT name FROM sqlite_master "
            "WHERE type='table' AND name NOT LIKE 'sqlite_%'"
        )
    ]
    for table_name in tables:
        conn.execute(f'DROP TABLE IF EXISTS "{table_name}"')
    conn.executescript(schema)
    conn.commit()
finally:
    conn.close()

if removed:
    print(f"Removed and recreated: {db_path}")
else:
    print(f"Recreated schema in: {db_path}")
'@ | Set-Content -Path $Helper -Encoding UTF8

& python $Helper $DbPath $SchemaSql
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
