[CmdletBinding()]
param(
    [int]$Major = 3,
    [int]$Minor = 0,
    [int]$Micro = 0,
    [switch]$NoCia
)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$env:PATH = "C:\devkitPro\tools\bin;$env:PATH"

$branch = (git rev-parse --abbrev-ref HEAD 2>$null).Trim()
Write-Host "Local build on branch '$branch' (files built locally; no git commit, push, or release upload)." -ForegroundColor DarkCyan

Write-Host "`n[1/3] Building pinrogue.3dsx..." -ForegroundColor Cyan
.\build.ps1
if ($LASTEXITCODE -ne 0) { throw "build.ps1 failed." }

Write-Host "`n[2/3] Running verify_v2.py..." -ForegroundColor Cyan
.\.venv\Scripts\python.exe .\tools\verify_v2.py
if ($LASTEXITCODE -ne 0) { throw "verify_v2.py failed." }

if (-not $NoCia) {
    Write-Host "`n[3/3] Building local pinrogue.cia (v$Major.$Minor.$Micro)..." -ForegroundColor Cyan
    if (-not (Test-Path "meta\banner.png") -or -not (Test-Path "meta\banner.wav")) {
        .\.venv\Scripts\python.exe .\tools\build_banner_assets.py
    }
    New-Item -ItemType Directory -Force -Path "build" | Out-Null
    bannertool makebanner -i meta\banner.png -a meta\banner.wav -o build\banner.bnr
    if ($LASTEXITCODE -ne 0) { throw "bannertool failed." }

    makerom -f cia -o pinrogue.cia -rsf meta\pinrogue.rsf -target t -exefslogo `
        -major $Major -minor $Minor -micro $Micro `
        -elf pinrogue.elf -icon pinrogue.smdh -banner build\banner.bnr
    if ($LASTEXITCODE -ne 0) { throw "makerom failed." }
} else {
    Write-Host "`n[3/3] Skipping pinrogue.cia (-NoCia)." -ForegroundColor Yellow
}

Write-Host "`nLOCAL BUILD COMPLETE! Artifacts created locally; GitHub push skipped." -ForegroundColor Green
