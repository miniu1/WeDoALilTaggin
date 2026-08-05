#!/usr/bin/env pwsh
# Wipe TagFeedbackStore databases (feedback.sqlite next to build outputs).
# Run from repo root or scripts/:  .\scripts\wipe_feedback_store.ps1
#
# Searches common exe output folders under the repo. Pass -Path to target
# a specific feedback.sqlite file.

param(
    [string]$Path = ""
)

$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent $PSScriptRoot
$FeedbackDbName = "feedback.sqlite"

$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) {
    Write-Error "python not found on PATH."
}

function Get-DefaultFeedbackDbPaths {
    $candidates = @(
        (Join-Path $RepoRoot "Debug\$FeedbackDbName"),
        (Join-Path $RepoRoot "Release\$FeedbackDbName"),
        (Join-Path $RepoRoot "bin\x64\Debug\$FeedbackDbName"),
        (Join-Path $RepoRoot "bin\x64\Release\$FeedbackDbName"),
        (Join-Path $RepoRoot "x64\Debug\$FeedbackDbName"),
        (Join-Path $RepoRoot "x64\Release\$FeedbackDbName")
    )
    return $candidates | Where-Object { Test-Path $_ }
}

$DbPaths = @()
if ($Path -ne "") {
    if (-not (Test-Path $Path)) {
        Write-Error "Feedback DB not found: $Path"
    }
    $DbPaths = @($Path)
}
else {
    $DbPaths = @(Get-DefaultFeedbackDbPaths)
}

if ($DbPaths.Count -eq 0) {
    Write-Host "No $FeedbackDbName found under common build output folders."
    Write-Host "Nothing to wipe."
    exit 0
}

$Helper = Join-Path $env:TEMP "taggin_wipe_feedback_store.py"
@'
import sqlite3
import sys

db_path = sys.argv[1]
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
        before = conn.execute(f'SELECT COUNT(*) FROM "{table_name}"').fetchone()[0]
        conn.execute(f'DELETE FROM "{table_name}"')
        print(f"  {table_name}: deleted {before} row(s)")
    conn.execute("DELETE FROM sqlite_sequence")
    conn.commit()
finally:
    conn.close()
print(f"Wiped {db_path}")
'@ | Set-Content -Path $Helper -Encoding UTF8

foreach ($DbPath in $DbPaths) {
    Write-Host "Wiping feedback store: $DbPath"
    & python $Helper $DbPath
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
