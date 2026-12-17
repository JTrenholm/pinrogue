$rom = Get-ChildItem -Filter "*.3dsx" | Select-Object -First 1
if (-not $rom) {
    Write-Host "No .3dsx file found yet. Run .\build.ps1 first!" -ForegroundColor Red
    exit 1
}

$azaharPaths = @(
    "$env:LOCALAPPDATA\Programs\Azahar\azahar.exe",
    "$env:ProgramFiles\Azahar\azahar.exe",
    (Get-Command azahar -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source)
) | Where-Object { $_ -and (Test-Path $_) }

if ($azaharPaths) {
    Start-Process $azaharPaths[0] -ArgumentList "`"$($rom.FullName)`""
} else {
    Write-Host "Azahar not found automatically. Open Azahar and load: $($rom.FullName)" -ForegroundColor Yellow
}
