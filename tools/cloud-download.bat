@echo off
REM Downloads the installers of the newest cloud build (release "build-release" or "build-dev") into dist\Cloud.
setlocal EnableExtensions
cd /d "%~dp0.."
call "%~dp0cloud-env.bat" || exit /b 1

set "TITLE="
for /f "delims=" %%t in ('gh run list --repo %REPO% --workflow build.yml --limit 1 --json displayTitle --jq ".[0].displayTitle" 2^>nul') do set "TITLE=%%t"
if not defined TITLE (echo [X] No cloud build yet - press "2. Send to cloud and build" first. & exit /b 1)
set "TAG=build-release"
echo %TITLE% | findstr /i " dev " >nul && set "TAG=build-dev"

echo Downloading the installers from "%TAG%" on %REPO% ...
if exist dist\Cloud rmdir /s /q dist\Cloud
mkdir dist\Cloud
set "BUSY="
for %%s in (queued in_progress) do for /f "delims=" %%i in ('gh run list --repo %REPO% --workflow build.yml --status %%s --limit 5 --json displayTitle --jq ".[].displayTitle" 2^>nul') do (
    echo [!] Still building: %%i
    set "BUSY=1"
)
if defined BUSY echo [!] Its installer below may be missing or from an OLDER build. Download again when it's done.
REM one folder per kind of Mac
set "GOT="
call :get "Apple Silicon" AppleSilicon
call :get "Intel" Intel
if not defined GOT (echo [X] No installers there yet. Press "3. Check cloud status". & exit /b 1)
echo.
echo ============================================================
echo   Downloaded to dist\Cloud:
echo     Apple Silicon\   M-series Macs (macOS 11 or newer)
echo     Intel\           Intel Macs (macOS 10.13 or newer)
echo.
echo   In each: ReeseKing-Bundle-x.x.x-....pkg = master bundle (customer ticks plug-ins + license key)
echo            OCR-^<Plug-in^>-x.x.x-....pkg  = single plug-ins
echo ============================================================
start "" explorer "dist\Cloud"
exit /b 0

:get
gh release download %TAG% --repo %REPO% --dir "dist\Cloud\%~1" --pattern "*-macOS-%2*" --clobber
if errorlevel 1 (echo     No %~1 installer in this build.) else (set "GOT=1")
exit /b 0
