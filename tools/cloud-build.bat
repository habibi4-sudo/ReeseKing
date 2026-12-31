@echo off
REM Mac cloud build from the Builder: upload, build on GitHub's Macs, wait, download. Usage: cloud-build.bat release|dev
setlocal EnableExtensions
set "FLAVOR=release"
if /I "%~1"=="dev" set "FLAVOR=dev"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0mac-cloud.ps1" -Flavor %FLAVOR%
exit /b %errorlevel%
