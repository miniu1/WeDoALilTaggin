#!/usr/bin/env pwsh
# Wipe Tags.db and all discovered feedback.sqlite stores.
# Run from repo root or scripts/:  .\scripts\wipe_all.ps1
#
# Close the app first if possible so file locks do not interfere.

$ErrorActionPreference = "Stop"

$ScriptsDir = $PSScriptRoot
$WipeTags = Join-Path $ScriptsDir "wipe_tags_db.ps1"
$WipeFeedback = Join-Path $ScriptsDir "wipe_feedback_store.ps1"

if (-not (Test-Path $WipeTags)) {
    Write-Error "Missing script: $WipeTags"
}
if (-not (Test-Path $WipeFeedback)) {
    Write-Error "Missing script: $WipeFeedback"
}

Write-Host "=== Wipe Tags.db ==="
& $WipeTags
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "=== Wipe feedback store ==="
& $WipeFeedback
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "Done. All local Taggin databases wiped."
