# Creates a Taggin-owned Python venv at <repo>/.venv and installs scripts/requirements.txt.
# Run from repo root or scripts/:  .\scripts\setup_venv.ps1

$ErrorActionPreference = "Stop"

$ScriptsDir = $PSScriptRoot
$RepoRoot   = Split-Path -Parent $ScriptsDir
$VenvDir    = Join-Path $RepoRoot ".venv"
$ReqFile    = Join-Path $ScriptsDir "requirements.txt"

if (-not (Test-Path $ReqFile)) {
    Write-Error "requirements.txt not found at $ReqFile"
}

$PythonLauncher = Get-Command python -ErrorAction SilentlyContinue
if (-not $PythonLauncher) {
    Write-Error "python not found on PATH. Install Python 3.10+ and ensure it is on PATH."
}

Write-Host "Creating venv at $VenvDir ..."
& python -m venv $VenvDir

$PipExe = Join-Path $VenvDir "Scripts\pip.exe"
$PyExe  = Join-Path $VenvDir "Scripts\python.exe"

Write-Host "Upgrading pip ..."
& $PyExe -m pip install --upgrade pip

Write-Host "Installing requirements from $ReqFile ..."
& $PipExe install -r $ReqFile

Write-Host ""
Write-Host "Done. Taggin default Python path:"
Write-Host "  $PyExe"
Write-Host ""
Write-Host "Point Settings -> Python executable here, or delete python_path from settings.ini"
Write-Host "to pick up the new default on next launch."
