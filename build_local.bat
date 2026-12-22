@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\devkitPro\tools\bin;%PATH%"

set "MAJOR=3"
set "MINOR=0"
set "MICRO=0"
set "NOCIA=0"

:parse
if "%~1"=="" goto after_parse
if /I "%~1"=="-NoCia" set "NOCIA=1" & shift & goto parse
if /I "%~1"=="--no-cia" set "NOCIA=1" & shift & goto parse
if /I "%~1"=="-Major" set "MAJOR=%~2" & shift & shift & goto parse
if /I "%~1"=="-Minor" set "MINOR=%~2" & shift & shift & goto parse
if /I "%~1"=="-Micro" set "MICRO=%~2" & shift & shift & goto parse
shift
goto parse

:after_parse
echo Local build (files built locally; no git commit, push, or release upload).

echo.
echo [1/3] Building pinrogue.3dsx...
powershell -NoProfile -ExecutionPolicy Bypass -File ".\build.ps1"
if errorlevel 1 exit /b 1

echo.
echo [2/3] Running verify_v2.py...
.\.venv\Scripts\python.exe .\tools\verify_v2.py
if errorlevel 1 exit /b 1

if "%NOCIA%"=="1" (
    echo.
    echo [3/3] Skipping pinrogue.cia.
    goto done
)

echo.
echo [3/3] Building local pinrogue.cia (v%MAJOR%.%MINOR%.%MICRO%)...
if not exist "meta\banner.png" (
    .\.venv\Scripts\python.exe .\tools\build_banner_assets.py
    if errorlevel 1 exit /b 1
)
if not exist "meta\banner.wav" (
    .\.venv\Scripts\python.exe .\tools\build_banner_assets.py
    if errorlevel 1 exit /b 1
)
if not exist "build" mkdir "build"
bannertool makebanner -i meta\banner.png -a meta\banner.wav -o build\banner.bnr
if errorlevel 1 exit /b 1

makerom -f cia -o pinrogue.cia -rsf meta\pinrogue.rsf -target t -exefslogo -major %MAJOR% -minor %MINOR% -micro %MICRO% -elf pinrogue.elf -icon pinrogue.smdh -banner build\banner.bnr
if errorlevel 1 exit /b 1

:done
echo.
echo LOCAL BUILD COMPLETE! Artifacts created locally; GitHub push skipped.
exit /b 0
