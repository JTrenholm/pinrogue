$ErrorActionPreference = "Stop"

if (Test-Path ".\tools\build_assets.py") {
    Write-Host "[1/2] Generating pixel-art assets..." -ForegroundColor Cyan
    .\.venv\Scripts\python.exe .\tools\build_assets.py
}

Write-Host "[2/2] Compiling pinrogue.3dsx..." -ForegroundColor Cyan
$msysPath = [regex]::Replace(($PWD.Path -replace "\\", "/"), "^([A-Za-z]):", { param($m) "/" + $m.Groups[1].Value.ToLower() })
$bashCmd = 'source /etc/profile.d/devkit-env.sh && export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH" && cd "' + $msysPath + '" && make -j4'
& "C:\devkitPro\msys2\usr\bin\bash.exe" -lc $bashCmd

if ($LASTEXITCODE -eq 0) {
    Write-Host "Build succeeded!" -ForegroundColor Green
} else {
    Write-Host "Build failed with exit code $LASTEXITCODE" -ForegroundColor Red
    exit $LASTEXITCODE
}
