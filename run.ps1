$rom = Get-ChildItem -Filter "*.3dsx" | Select-Object -First 1
if (-not $rom) { Write-Host "Run .\build.ps1 first!" -ForegroundColor Red; exit 1 }
Start-Process -FilePath "C:\Program Files\Azahar\azahar.exe" -ArgumentList ('"' + $rom.FullName + '"')
