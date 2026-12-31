@echo off
REM Shows the latest cloud builds and the details of the newest one.
setlocal EnableExtensions
cd /d "%~dp0.."
call "%~dp0cloud-env.bat" || exit /b 1

echo Cloud builds on %REPO%:
gh run list --repo %REPO% --workflow build.yml --limit 5
echo.
set "RUN="
for /f "delims=" %%i in ('gh run list --repo %REPO% --workflow build.yml --limit 1 --json databaseId --jq ".[0].databaseId"') do set "RUN=%%i"
if not defined RUN (echo No builds yet. & exit /b 0)
echo Latest build (#%RUN%):
gh run view %RUN% --repo %REPO%
echo.
echo In the browser: https://github.com/%REPO%/actions/runs/%RUN%
REM a failed build: save GitHub's error log next to the installers
set "END="
for /f "delims=" %%c in ('gh run view %RUN% --repo %REPO% --json conclusion --jq ".conclusion"') do set "END=%%c"
if not "%END%"=="failure" exit /b 0
if not exist dist mkdir dist
gh run view %RUN% --repo %REPO% --log-failed > "dist\mac-build-error.txt" 2>&1
echo.
echo [X] This build failed. The full error log is saved as dist\mac-build-error.txt (Output button).
exit /b 0
