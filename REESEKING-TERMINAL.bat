@echo off
title THE REESE KING - build terminal
REM Double-click me: Mac RELEASE / DEV builds on GitHub's Macs, Windows builds, licensing, all from one menu.
REM Inside the project folder I use that folder's code. Copied anywhere else, I use the newest
REM REESEKING_source zip in Downloads or on the Desktop.
set "ME=%~f0"
if not exist "%~dp0tools\mac-cloud.ps1" goto :fromzip
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\mac-cloud.ps1" -Menu
goto :end
:fromzip
powershell -NoProfile -ExecutionPolicy Bypass -Command "$s = (Get-Content -Raw -LiteralPath $env:ME) -split '#PS#'; & ([scriptblock]::Create($s[2]))"
:end
echo.
pause
exit /b
#PS#
$places = @("$env:USERPROFILE\Downloads", "$env:USERPROFILE\Desktop", "$env:USERPROFILE\OneDrive\Desktop", "$env:USERPROFILE\OneDrive\Downloads", (Split-Path -Parent $env:ME)) | Where-Object { Test-Path $_ }
$zip = Get-ChildItem -Path $places -Filter 'REESEKING_source*.zip' -File -Recurse -Depth 3 -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $zip) { Write-Host "[X] Can't find a REESEKING_source zip in Downloads or on the Desktop." -ForegroundColor Red; return }
# unzipped once per download, so licensing changes and Windows builds made from here are kept
$dir = Join-Path $env:LOCALAPPDATA ("ReeseKing\" + $zip.BaseName + "-" + $zip.LastWriteTime.ToString("MMddHHmm"))
Write-Host "Using $($zip.FullName)"
if (-not (Test-Path (Join-Path $dir 'unzipped.txt'))) {
    if (Test-Path $dir) { Remove-Item -LiteralPath $dir -Recurse -Force -ErrorAction SilentlyContinue }
    try { Expand-Archive -LiteralPath $zip.FullName -DestinationPath $dir -Force -ErrorAction Stop } catch { Write-Host "[X] Couldn't unzip it: $($_.Exception.Message)" -ForegroundColor Red; return }
    Set-Content -Path (Join-Path $dir 'unzipped.txt') -Value 'ok'
}
$tool = Get-ChildItem -Path $dir -Recurse -Depth 3 -Filter mac-cloud.ps1 -File | Select-Object -First 1
if (-not $tool) { Write-Host "[X] $($zip.Name) is older than 1.8. Download the newest one." -ForegroundColor Red; return }
Write-Host "Code: $(Split-Path -Parent $tool.DirectoryName)"
& powershell -NoProfile -ExecutionPolicy Bypass -File $tool.FullName -Menu
