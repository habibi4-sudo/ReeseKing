@echo off
REM ==========================================================================
REM  The Reese King - connect GitHub for the Mac cloud build (runs in its own window).
REM    * log in to GitHub in the browser (or paste a token) - switch accounts any time
REM    * creates the private repo <you>/ReeseKing on that account
REM  GitHub then builds the Mac version (Apple Silicon + Intel) on its own Macs.
REM ==========================================================================
setlocal EnableExtensions
cd /d "%~dp0.."
title The Reese King - Connect GitHub
set "GH_NO_UPDATE_NOTIFIER=1"
REM gh's usage reporting pops up a stray terminal window on Windows (github.com/cli/cli/issues/13354): switch it off
set "GH_TELEMETRY=false"
set "DO_NOT_TRACK=true"
set "GH_TOKEN="
set "GITHUB_TOKEN="

where git >nul 2>nul || (echo [X] Git not found. Install: https://git-scm.com/download/win  then reopen the builder. & goto :end)
where gh  >nul 2>nul || (echo [X] GitHub CLI not found. Install: https://cli.github.com/  then reopen the builder. & goto :end)

echo ============================================================
echo   The Reese King - connect GitHub
echo ============================================================
echo.
echo [1/2] GitHub login
set "LOGIN="
for /f "delims=" %%u in ('gh api user --jq .login 2^>nul') do set "LOGIN=%%u"
if defined LOGIN (
    echo     Logged in as:  %LOGIN%
    echo.
    echo     K = keep using %LOGIN%
    echo     B = log in to a DIFFERENT account in the browser
    echo     T = log in to a different account with a token
    choice /c KBT /n /m "    Your choice [K/B/T]: "
    if errorlevel 3 goto :loginToken
    if errorlevel 2 goto :loginBrowser
    goto :haveLogin
)
echo     Not logged in yet.
echo.
echo     B = log in with the browser (easiest)
echo     T = log in with a token (ghp_...)
choice /c BT /n /m "    Your choice [B/T]: "
if errorlevel 2 goto :loginToken

:loginBrowser
echo.
echo     A browser opens. Sign in to the GitHub account you want, enter the code shown below, approve.
echo     (Make sure the browser shows the RIGHT account - sign out of the old one first if needed.)
echo.
gh auth login --hostname github.com --git-protocol https --web --scopes workflow
if errorlevel 1 (echo [X] Login didn't finish. Run "1. Connect GitHub" again. & goto :end)
goto :afterLogin

:loginToken
echo.
echo     Make a token here (opening it now): tick  repo,  workflow  and  read:org, click Generate token, copy it.
start "" "https://github.com/settings/tokens/new?scopes=repo,workflow,read:org&description=OCR%%20FX%%20Builder"
echo.
powershell -NoProfile -Command "$s = Read-Host '    Paste the token here (it stays hidden) and press Enter' -AsSecureString; [Runtime.InteropServices.Marshal]::PtrToStringBSTR([Runtime.InteropServices.Marshal]::SecureStringToBSTR($s))" | gh auth login --hostname github.com --git-protocol https --with-token
if errorlevel 1 (echo [X] GitHub didn't accept that token. Check you copied all of it. & goto :end)

:afterLogin
set "LOGIN="
for /f "delims=" %%u in ('gh api user --jq .login 2^>nul') do set "LOGIN=%%u"
if not defined LOGIN (echo [X] Login didn't work. Run "1. Connect GitHub" again. & goto :end)

:haveLogin
echo [OK] GitHub account: %LOGIN%
REM pushing the build workflow needs the "workflow" permission
gh auth status --active 2>&1 | findstr /i "workflow" >nul
if errorlevel 1 (
    echo     This login is missing the "workflow" permission - a browser opens to add it.
    gh auth refresh --hostname github.com --scopes workflow
)
gh auth setup-git >nul 2>nul
if not defined OCRFX_REPO_NAME set "OCRFX_REPO_NAME=ReeseKing"
set "REPO=%LOGIN%/%OCRFX_REPO_NAME%"

echo.
echo [2/2] Private repository %REPO%
gh repo view %REPO% --json name >nul 2>nul
if errorlevel 1 (
    gh repo create %REPO% --private --description "The Reese King plug-ins - cloud builds" >nul
    if errorlevel 1 (echo [X] Could not create %REPO%. & goto :end)
    echo [OK] Created https://github.com/%REPO%
) else (
    echo [OK] Using https://github.com/%REPO%
)

echo.
echo ============================================================
echo   CONNECTED:  https://github.com/%REPO%
echo   Account:    %LOGIN%
echo.
echo   Close this window, then in the builder click
echo   "2. Send to cloud and build".
echo ============================================================
goto :end

:end
echo.
pause
