$ErrorActionPreference = "Stop"

if (Test-Path ".\tools\build_assets.py") {
    Write-Host "[1/2] Generating pixel-art assets..." -ForegroundColor Cyan
    .\.venv\Scripts\python.exe .\tools\build_assets.py
}

# Preserve Phase 4.2/4.4 sprites (indices 99..109) in gfx\content.t3s without overwriting PNGs
$t3sPath = ".\gfx\content.t3s"
if (Test-Path $t3sPath) {
    $lines = [System.Collections.Generic.List[string]](Get-Content $t3sPath | Where-Object { $_.Trim() -ne "" })
    $extras = @(
        "../assets/raw/ball_ricochet.png",
        "../assets/raw/ball_merchant.png",
        "../assets/raw/ball_alchemist.png",
        "../assets/raw/ball_architect.png",
        "../assets/raw/ball_juggernaut.png",
        "../assets/raw/ball_phantom.png",
        "../assets/raw/ball_voidwalker.png",
        "../assets/raw/ball_overdrive.png",
        "../assets/raw/merchant_flip.png",
        "../assets/raw/merchant_flop.png",
        "../assets/raw/merchant_devil.png"
    )
    $changed = $false
    foreach ($e in $extras) {
        if (-not $lines.Contains($e)) {
            $lines.Add($e)
            $changed = $true
        }
    }
    if ($changed) {
        $lines -join "`n" | Set-Content -Encoding ASCII $t3sPath
    }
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
