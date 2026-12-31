@echo off
title THE REESE KING MAC - SILICON + INTEL
REM Put me in your REESEKING folder and double-click. One of GitHub's Intel Macs makes the Apple Silicon AND the Intel
REM installer (no waiting for a Silicon Mac), then I download both. Everything I need is in this file: the parts at the bottom are written into the folder first.
set "ME=%~f0"
set "FLAVOR=release"
set "ANS="
set /p "ANS=Press Enter for RELEASE (trial + license), or type D for DEV (unlocked): "
if /I "%ANS:~0,1%"=="D" set "FLAVOR=dev"
echo.
powershell -NoProfile -ExecutionPolicy Bypass -Command "$s = (Get-Content -Raw -LiteralPath $env:ME) -split '#PS#'; & ([scriptblock]::Create($s[2]))"
echo.
pause
exit /b
#PS#
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $env:ME
if (-not (Test-Path -LiteralPath (Join-Path $root 'tools\LicenseSetup.ps1'))) {
    # not in the project folder: use the newest REESEKING folder in Downloads or on the Desktop
    $places = @("$env:USERPROFILE\Downloads", "$env:USERPROFILE\Desktop", "$env:USERPROFILE\OneDrive\Desktop") | Where-Object { Test-Path $_ }
    $hit = Get-ChildItem -Path $places -Recurse -Depth 4 -Directory -Filter 'REESEKING*' -ErrorAction SilentlyContinue |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'tools\LicenseSetup.ps1') } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $hit) { Write-Host '[X] Put me inside your REESEKING folder (the one with plugins.json) and run me again.' -ForegroundColor Red; return }
    $root = $hit.FullName
}
Write-Host "Using $root"
try {
    $parts = (Get-Content -Raw -LiteralPath $env:ME) -split '(?m)^#FILE# '
    foreach ($p in ($parts | Select-Object -Skip 1)) {
        $cut = $p.IndexOf("`n"); $name = $p.Substring(0, $cut).Trim(); $text = $p.Substring($cut + 1) -replace "`r`n", "`n"
        if ($name -like '*.ps1') { $text = $text -replace "`n", "`r`n" }      # Mac files need Mac line endings
        $to = Join-Path $root $name
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
        [System.IO.File]::WriteAllText($to, $text, (New-Object System.Text.UTF8Encoding($false)))
    }
    $old = Join-Path $root 'cloud-macs.txt'; if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Force }      # forget earlier Mac choices
} catch { Write-Host "[X] Couldn't update the folder: $($_.Exception.Message)" -ForegroundColor Red; return }
$ErrorActionPreference = 'Continue'
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'tools\mac-cloud.ps1') -Flavor $env:FLAVOR
return
#PS#
#FILE# .github/workflows/build.yml
# The Reese King cloud build (macOS only) - started from the The Reese King Builder ("2. Send to cloud"), or by pushing a
# tag like v1.0.0. Windows is built on your own PC with the Builder.
#   * One Intel Mac makes BOTH installers (Apple Silicon and Intel), so nothing waits for a free Apple Silicon Mac.
#   * or pick a separate Apple Silicon Mac ("silicon" below): both build side by side, and if one fails the other
#     makes the missing installer too ("Second try")
#   * published to the release "build-release" / "build-dev" (or the tag's release)
# Secrets (optional): MACOS_CERT_P12, MACOS_CERT_PASSWORD, MACOS_DEV_ID_APP, MACOS_DEV_ID_INSTALLER, APPLE_ID,
# APPLE_TEAM_ID, APPLE_APP_PASSWORD
name: build

on:
  workflow_dispatch:
    inputs:
      flavor:
        description: "release = 30-day trial + OCR Audio license, dev = unlocked developer build"
        required: false
        default: release
        type: choice
        options: [ release, dev ]
      plugins:
        description: "Comma-separated plug-in folders (empty = all)"
        required: false
        default: ""
      silicon:
        description: "Mac for the Apple Silicon installer (intel-mac = made on the Intel Mac, none = skip it)"
        required: false
        default: intel-mac
        type: choice
        options: [ intel-mac, macos-26, macos-15, xcode-27, macos-latest, macos-15-xlarge, macos-26-xlarge, xcode-27-xlarge, macos-latest-xlarge, none ]
      intel:
        description: "Mac for the Intel installer (none = skip it)"
        required: false
        default: macos-26-intel
        type: choice
        options: [ macos-26-intel, macos-15-intel, macos-15-large, macos-26-large, macos-latest-large, none ]
  push:
    tags: [ "v*" ]

# tools/mac-cloud.ps1 looks for exactly this title
run-name: "The Reese King ${{ github.event.inputs.flavor || 'release' }} build: ${{ github.event.inputs.silicon || 'intel-mac' }} + ${{ github.event.inputs.intel || 'macos-26-intel' }}"

permissions:
  contents: write

env:
  FLAVOR: ${{ github.event.inputs.flavor || 'release' }}
  PLUGINS: ${{ github.event.inputs.plugins || '' }}

jobs:
  plan:
    name: Pick the Macs
    runs-on: ubuntu-latest
    outputs:
      macs: ${{ steps.p.outputs.macs }}
      want: ${{ steps.p.outputs.want }}
    steps:
      - id: p
        env:
          SILICON: ${{ github.event.inputs.silicon || 'intel-mac' }}
          INTEL: ${{ github.event.inputs.intel || 'macos-26-intel' }}
        run: |
          job() { L="${L:+$L,}{\"label\":\"$1\",\"runner\":\"$2\",\"archs\":\"$3\",\"id\":\"$4\"}"; }
          L=""
          if [ "$SILICON" = intel-mac ]; then
            if [ "$INTEL" = none ]; then job "Apple Silicon" macos-26-intel arm64 silicon; else job "Apple Silicon + Intel" "$INTEL" "x86_64 arm64" both; fi
          else
            [ "$SILICON" = none ] || job "Apple Silicon" "$SILICON" arm64 silicon
            [ "$INTEL" = none ] || job "Intel" "$INTEL" x86_64 intel
          fi
          [ -n "$L" ] || { echo "::error::Pick at least one Mac."; exit 1; }
          echo "macs=[$L]" >> "$GITHUB_OUTPUT"; echo "[$L]"
          W=""; [ "$SILICON" = none ] || W="arm64"; [ "$INTEL" = none ] || W="${W:+$W }x86_64"
          echo "want=$W" >> "$GITHUB_OUTPUT"

  # Build, test and package on the same Mac, so there's no second wait for a Mac just to make the installer.
  build-macos:
    name: macOS ${{ matrix.label }} build
    needs: plan
    runs-on: ${{ matrix.runner }}
    timeout-minutes: 150
    strategy:
      fail-fast: false
      matrix:
        include: ${{ fromJSON(needs.plan.outputs.macs) }}
    env:
      DEVFLAG: ${{ (github.event.inputs.flavor == 'dev') && 'ON' || 'OFF' }}
      MAC_NOTARIZE: ${{ secrets.APPLE_ID != '' }}
    steps:
      - uses: actions/checkout@v4
      - name: Build, test, make the installer
        env:
          MACOS_CERT_P12: ${{ secrets.MACOS_CERT_P12 }}
          MACOS_CERT_PASSWORD: ${{ secrets.MACOS_CERT_PASSWORD }}
          MACOS_DEV_ID_APP: ${{ secrets.MACOS_DEV_ID_APP }}
          MAC_INSTALLER_IDENTITY: ${{ secrets.MACOS_DEV_ID_INSTALLER }}
        run: bash tools/ci/mac-all.sh "${{ matrix.archs }}"
      - name: Notarize + staple (optional)
        if: env.MAC_NOTARIZE == 'true'
        env:
          APPLE_ID: ${{ secrets.APPLE_ID }}
          APPLE_TEAM_ID: ${{ secrets.APPLE_TEAM_ID }}
          APPLE_APP_PASSWORD: ${{ secrets.APPLE_APP_PASSWORD }}
        run: |
          for pkg in out/*.pkg; do
            xcrun notarytool submit "$pkg" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait
            xcrun stapler staple "$pkg"
          done
      - uses: actions/upload-artifact@v4
        if: ${{ !cancelled() }}      # also when only one of the two worked
        with: { name: "installers-${{ matrix.id }}", path: out, retention-days: 7, overwrite: true, if-no-files-found: ignore }

  check:
    name: Check both installers
    needs: [ plan, build-macos ]
    if: ${{ !cancelled() && needs.plan.result == 'success' }}
    runs-on: ubuntu-latest
    outputs:
      arch: ${{ steps.c.outputs.arch }}
      runner: ${{ steps.c.outputs.runner }}
    steps:
      - uses: actions/download-artifact@v4
        with: { pattern: installers-*, path: got }
      - id: c
        env:
          WANT: ${{ needs.plan.outputs.want }}
          SILICON: ${{ github.event.inputs.silicon || 'intel-mac' }}
          INTEL: ${{ github.event.inputs.intel || 'macos-26-intel' }}
        run: |
          have() { [ $1 = arm64 ] && n=AppleSilicon || n=Intel; ls got/*/*-macOS-$n*.pkg >/dev/null 2>&1; }
          for a in arm64 x86_64; do have $a && echo "made: $a" || echo "not made: $a"; done
          { [ "$WANT" = "arm64 x86_64" ] && [ "$SILICON" != intel-mac ]; } || exit 0      # needs two Macs
          if have x86_64 && ! have arm64; then printf 'arch=arm64\nrunner=%s\n' "$INTEL" >> "$GITHUB_OUTPUT"; fi
          if have arm64 && ! have x86_64; then printf 'arch=x86_64\nrunner=%s\n' "$SILICON" >> "$GITHUB_OUTPUT"; fi

  # Only when exactly one is missing: the Mac that worked compiles it.
  second-try:
    name: Second try (${{ needs.check.outputs.arch }})
    needs: check
    if: ${{ !cancelled() && needs.check.outputs.arch != '' }}
    runs-on: ${{ needs.check.outputs.runner }}
    timeout-minutes: 150
    env:
      DEVFLAG: ${{ (github.event.inputs.flavor == 'dev') && 'ON' || 'OFF' }}
      MAC_NOTARIZE: ${{ secrets.APPLE_ID != '' }}
    steps:
      - uses: actions/checkout@v4
      - name: Build, test, make the installer
        env:
          MACOS_CERT_P12: ${{ secrets.MACOS_CERT_P12 }}
          MACOS_CERT_PASSWORD: ${{ secrets.MACOS_CERT_PASSWORD }}
          MACOS_DEV_ID_APP: ${{ secrets.MACOS_DEV_ID_APP }}
          MAC_INSTALLER_IDENTITY: ${{ secrets.MACOS_DEV_ID_INSTALLER }}
        run: bash tools/ci/mac-all.sh "${{ needs.check.outputs.arch }}"
      - name: Notarize + staple (optional)
        if: env.MAC_NOTARIZE == 'true'
        env:
          APPLE_ID: ${{ secrets.APPLE_ID }}
          APPLE_TEAM_ID: ${{ secrets.APPLE_TEAM_ID }}
          APPLE_APP_PASSWORD: ${{ secrets.APPLE_APP_PASSWORD }}
        run: |
          for pkg in out/*.pkg; do
            xcrun notarytool submit "$pkg" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait
            xcrun stapler staple "$pkg"
          done
      - uses: actions/upload-artifact@v4
        if: ${{ !cancelled() }}      # also when only one of the two worked
        with: { name: "installers-second-try", path: out, retention-days: 7, overwrite: true, if-no-files-found: ignore }

  publish:
    name: Publish installers
    needs: [ plan, build-macos, check, second-try ]
    if: ${{ !cancelled() && needs.plan.result == 'success' }}
    runs-on: ubuntu-latest       # only uploads files, no Mac needed
    steps:
      - uses: actions/download-artifact@v4
        with: { pattern: installers-*, path: release, merge-multiple: true }
      - name: Is there anything to publish?
        run: |
          ls release/*.pkg || { echo "::error::No Mac finished an installer - see the red build job above."; exit 1; }
          if ls release/*DEV-UNLOCKED* >/dev/null 2>&1; then
            [ "$FLAVOR" = dev ] && [ "${{ github.ref_type }}" != tag ] || { echo "::error::An unlocked DEV installer can't go into this release."; exit 1; }
          fi
      - name: Upload to the release
        env:
          GH_TOKEN: ${{ github.token }}
          WANT: ${{ needs.plan.outputs.want }}
        run: |
          REPO="${{ github.repository }}"
          if [ "${{ github.ref_type }}" = "tag" ]; then TAG="${{ github.ref_name }}"; else TAG="build-$FLAVOR"; fi
          gh release view "$TAG" --repo "$REPO" >/dev/null 2>&1 || \
            gh release create "$TAG" --repo "$REPO" $([ "${{ github.ref_type }}" = "tag" ] || echo --prerelease) \
              --title "The Reese King - $TAG" --notes "The Reese King macOS installers."
          # take the old Mac files away first: old bundle / universal ones, and a kind that couldn't be made this time
          OLD="macOS-Universal|Bundle-"
          case " $WANT " in *" arm64 "*) OLD="$OLD|macOS-AppleSilicon" ;; esac
          case " $WANT " in *" x86_64 "*) OLD="$OLD|macOS-Intel" ;; esac
          for f in $(gh release view "$TAG" --repo "$REPO" --json assets --jq '.assets[].name' | grep -E "$OLD" || true); do
            gh release delete-asset "$TAG" "$f" --repo "$REPO" --yes
          done
          gh release upload "$TAG" release/* --repo "$REPO" --clobber
          gh release edit "$TAG" --repo "$REPO" --notes "The Reese King ($FLAVOR) - $(date -u '+%Y-%m-%d %H:%M UTC'). macOS-AppleSilicon = M-series Macs (macOS 11+), macOS-Intel = Intel Macs (macOS 10.13+). Every installer asks for the OCR Audio license key (or Skip)."
          for a in $WANT; do
            [ $a = arm64 ] && n=AppleSilicon || n=Intel
            ls release/*-macOS-$n*.pkg >/dev/null 2>&1 || { echo "::error::The $n installer could not be made."; MISSING=1; }
          done
          [ -z "${MISSING:-}" ]
#FILE# tools/ci/mac-all.sh
#!/bin/bash
# Makes the installers for one or both kinds of Mac on this Mac, one after the other, into out/.
# Usage: mac-all.sh "x86_64 arm64"     If one kind fails, the other is still made (and this ends with an error).
set -uo pipefail
cd "$(dirname "$0")/../.."
rm -rf out; mkdir -p out; BAD=""
for a in $1; do
    [ "$a" = arm64 ] && { min=11.0; name="Apple Silicon"; } || { min=10.13; name="Intel"; }
    echo "==================== $name ===================="
    rm -rf build dist installers failed-test.log pluginval.log
    if bash tools/ci/mac-build.sh "$a" "$min" && bash tools/ci/mac-package.sh "$a"; then cp installers/* out/
    else echo "::error::The $name installer could not be made."; BAD=1; fi
done
ls -la out
[ -z "$BAD" ]
#FILE# tools/ci/mac-build.sh
#!/bin/bash
# Builds and tests The Reese King for ONE kind of Mac. Works on either kind: Apple Silicon and Intel Macs can both compile for each other.
# Usage: mac-build.sh arm64|x86_64 <minimum macOS>      Env: DEVFLAG=ON|OFF, PLUGINS="A,B" (empty = all)
set -euo pipefail
cd "$(dirname "$0")/../.."
ARCH="$1"; MIN="$2"; HOST="$(uname -m)"
echo "This Mac: $HOST, macOS $(sw_vers -productVersion). Building for: $ARCH"
chmod +x tools/ci/*.sh installer/mac/*.sh installer/mac/scripts/*      # files pushed from Windows arrive without it

echo "::group::Configure"
command -v ninja >/dev/null || brew install ninja
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=$ARCH" "-DCMAKE_OSX_DEPLOYMENT_TARGET=$MIN" \
      "-DFX_DEVELOPER_BUILD=${DEVFLAG:-OFF}" "-DFX_PLUGINS=${PLUGINS//,/;}"
echo "::endgroup::"

echo "::group::Compile"
cmake --build build --config Release --parallel 4
echo "::endgroup::"

echo "::group::Collect"
rm -rf dist installers; mkdir -p dist/Standalone installers
find build -maxdepth 5 -path "*_artefacts/Release/VST3/*.vst3" -prune -exec cp -R {} dist/ \;
find build -maxdepth 5 -path "*_artefacts/Release/Standalone/*" -name "*.app" -prune -exec cp -R {} dist/Standalone/ \;
cp build/OCRActivate_artefacts/Release/OCRActivate dist/
for bin in dist/*.vst3/Contents/MacOS/* dist/Standalone/*.app/Contents/MacOS/* dist/OCRActivate; do
    archs="$(lipo -archs "$bin")"; echo "$bin: $archs"
    [ "$archs" = "$ARCH" ] || { echo "::error::$bin is '$archs', expected $ARCH"; exit 1; }
done
echo "::endgroup::"

# ---- test. Intel Macs can't run Apple Silicon code; the other way round works through Rosetta when it's installed.
RUN=(); CAN=1
if [ "$HOST" != "$ARCH" ]; then
    CAN=0
    if [ "$HOST" = arm64 ] && arch -x86_64 /usr/bin/true 2>/dev/null; then RUN=(arch -x86_64); CAN=1; fi
fi
if [ $CAN = 0 ]; then
    echo "::warning::The $ARCH plug-in was compiled on a $HOST Mac, so it could not be test-run there."
    exit 0
fi
curl -fsSL --retry 3 -o pv.zip https://github.com/Tracktion/pluginval/releases/latest/download/pluginval_macOS.zip
unzip -o -q pv.zip -d pv
for b in dist/*.vst3; do
    ok=0
    for try in 1 2; do
        echo "pluginval: $b (try $try)"
        if ${RUN[@]+"${RUN[@]}"} pv/pluginval.app/Contents/MacOS/pluginval --strictness-level 5 --skip-gui-tests --validate-in-process \
              --timeout-ms 300000 --validate "$b" 2>&1 | tee pluginval.log; then ok=1; break; fi
    done
    if [ $ok = 0 ]; then
        # don't throw the build away: mac-package.sh marks its installer FAILED-TEST and puts this log next to it
        echo "::warning::pluginval failed on $b ($ARCH). The installer is marked FAILED-TEST."
        cp pluginval.log failed-test.log
    fi
done
#FILE# tools/ci/mac-sign.sh
#!/bin/bash
# Signs every .vst3 bundle, standalone .app + OCRActivate in a folder with your Developer ID (hardened runtime, timestamp).
# Without the certificate secrets it ad-hoc signs instead (works, but Gatekeeper warns on other Macs).
# Secrets (same names as your other OCR Audio cloud builds):
#   MACOS_CERT_P12 (base64 .p12 with "Developer ID Application" + "Developer ID Installer"), MACOS_CERT_PASSWORD,
#   MACOS_DEV_ID_APP  e.g. "Developer ID Application: OCR Audio LLC (TEAMID1234)"
set -euo pipefail
DIR="$1"
if [ -n "${MACOS_CERT_P12:-}" ]; then
    KEYCHAIN="$RUNNER_TEMP/ocr-signing.keychain-db"
    KC_PASS="$(uuidgen)"
    echo "$MACOS_CERT_P12" | base64 --decode > "$RUNNER_TEMP/cert.p12"
    security delete-keychain "$KEYCHAIN" 2>/dev/null || true      # one Mac can sign twice (Silicon, then Intel)
    security create-keychain -p "$KC_PASS" "$KEYCHAIN"
    security set-keychain-settings -lut 21600 "$KEYCHAIN"
    security unlock-keychain -p "$KC_PASS" "$KEYCHAIN"
    security import "$RUNNER_TEMP/cert.p12" -P "$MACOS_CERT_PASSWORD" -A -t cert -f pkcs12 -k "$KEYCHAIN"
    security set-key-partition-list -S apple-tool:,apple: -k "$KC_PASS" "$KEYCHAIN" > /dev/null
    security list-keychains -d user -s "$KEYCHAIN" $(security list-keychains -d user | tr -d '"')
    rm -f "$RUNNER_TEMP/cert.p12"
    ID="$MACOS_DEV_ID_APP"
    OPTS=(--options runtime --timestamp)
else
    echo "No Apple certificate secrets - ad-hoc signing (users may need right-click > Open / System Settings > Privacy)"
    ID="-"
    OPTS=()
fi
shopt -s nullglob
for b in "$DIR"/*.vst3 "$DIR"/*.component "$DIR/OCRActivate"; do
    [ -e "$b" ] || continue
    codesign --force --deep ${OPTS[@]+"${OPTS[@]}"} --sign "$ID" "$b"
    codesign --verify --strict --verbose=1 "$b"
done
# standalone apps: keep the microphone permission under the hardened runtime
for a in "$DIR"/Standalone/*.app; do
    codesign --force --deep ${OPTS[@]+"${OPTS[@]}"} --entitlements "$(dirname "$0")/standalone.entitlements" --sign "$ID" "$a"
    codesign --verify --strict --verbose=1 "$a"
done
echo "Signed bundles in $DIR"
#FILE# tools/ci/mac-package.sh
#!/bin/bash
# Signs dist/ and makes ONE installer per plug-in in installers/ (plus the bundle once there are two or more plug-ins).
# Usage: mac-package.sh arm64|x86_64
set -euo pipefail
cd "$(dirname "$0")/../.."
# Look inside the finished files: an unlocked DEV build must never become a release, whatever the settings said.
kind() { grep -raohE 'OCR-AUDIO-BUILD-KIND:(DEV-UNLOCKED|RELEASE-LICENSED)' "$1" | sort -u | tr '\n' ' '; }
WANTED="RELEASE-LICENSED"; [ "${DEVFLAG:-OFF}" = ON ] && WANTED="DEV-UNLOCKED"
if [ "$WANTED" = DEV-UNLOCKED ] && [ "${GITHUB_REF_TYPE:-}" = tag ]; then echo "::error::A version tag can't be a DEV build."; exit 1; fi
for f in dist/*.vst3 dist/Standalone/*.app dist/OCRActivate; do
    [ -e "$f" ] || continue
    k="$(kind "$f" || true)"; echo "$f: ${k:-nothing found}"
    [ "$k" = "OCR-AUDIO-BUILD-KIND:$WANTED " ] || { echo "::error::$f is not a $WANTED build (${k:-no mark}). Nothing was packaged."; exit 1; }
done
bash tools/ci/mac-sign.sh dist
MODE=singles
[ "$(ls -d dist/*.vst3 | wc -l)" -gt 1 ] && MODE=both      # with one plug-in the bundle would just be a second copy
PKG_ARCH="$1" bash installer/mac/build-pkg.sh dist installers build/installer/plugins.txt "$MODE" "${PLUGINS:-}"
if [ -f failed-test.log ]; then
    for p in installers/*.pkg; do mv "$p" "${p%.pkg}-FAILED-TEST.pkg"; cp failed-test.log "${p%.pkg}-FAILED-TEST.txt"; done
fi
if [ "$WANTED" = DEV-UNLOCKED ]; then for p in installers/*.pkg; do mv "$p" "${p%.pkg}-DEV-UNLOCKED.pkg"; done; fi      # nobody mistakes it for the real one
ls -la installers
#FILE# tools/mac-cloud.ps1
# THE REESE KING - Mac cloud build in one go: upload this folder's code, build Apple Silicon + Intel on GitHub's Macs,
# wait, download the installers. Same way of working as the ACCENT LABS one.
#   -Flavor release|dev   just do that build (the Builder's "2. Send to cloud and build")
#   -Menu                 the terminal menu: Mac, Windows, licensing, Macs, GitHub (REESEKING-TERMINAL.bat)
param(
    [ValidateSet('', 'release', 'dev')] [string]$Flavor = '',
    [switch]$Menu,
    [int]$Poll = 30
)
$ErrorActionPreference = 'Continue'     # Windows PowerShell treats gh's normal stderr output as errors otherwise
$env:GIT_TERMINAL_PROMPT = '0'; $env:GH_PROMPT_DISABLED = '1'; $env:GCM_INTERACTIVE = 'never'; $env:GH_NO_UPDATE_NOTIFIER = '1'
$env:GH_TELEMETRY = 'false'; $env:DO_NOT_TRACK = 'true'     # gh's usage reporting pops up stray terminal windows on Windows
$Root = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'LicenseSetup.ps1')              # only its functions: reading, writing and testing the license key

function Say($t, $c = 'Gray') { Write-Host $t -ForegroundColor $c }
function Fail($t) { throw "$t" }
function Nap([int]$s) { Start-Sleep -Seconds ([Math]::Min($s, $Poll)) }
# Windows PowerShell's ConvertFrom-Json hands back a JSON list as ONE object: flatten it
function Json($lines) { $t = (@($lines) -join "`n").Trim(); if (-not $t) { return }; $t | ConvertFrom-Json | ForEach-Object { $_ } }
function Runs { Json (& gh run list --repo $repo --workflow build.yml --limit 20 --json 'databaseId,headSha,status,conclusion,displayTitle' 2>$null) }
function RunInfo($id) { Json (& gh run view $id --repo $repo --json 'status,conclusion,jobs' 2>$null) | Select-Object -First 1 }

# ============================================================================ which Macs (same file as the Builder's "Choose Macs")
$MacFile = Join-Path $Root 'cloud-macs.txt'
$SiliconMacs = @('intel-mac', 'macos-26', 'macos-15', 'xcode-27', 'macos-latest', 'macos-15-xlarge', 'macos-26-xlarge', 'xcode-27-xlarge', 'macos-latest-xlarge')
# intel-mac = no Apple Silicon Mac needed: the Intel Mac makes both installers
$IntelMacs = @('macos-26-intel', 'macos-15-intel', 'macos-15-large', 'macos-26-large', 'macos-latest-large')
function Get-Macs {
    $saved = @(); if (Test-Path $MacFile) { $saved = @(Get-Content $MacFile) }
    $si = @($saved | Where-Object { $SiliconMacs -contains $_ }) + 'none'; $in = @($saved | Where-Object { $IntelMacs -contains $_ }) + 'none'
    if ($si[0] -eq 'none' -and $in[0] -eq 'none') { return @{ silicon = 'intel-mac'; intel = 'macos-26-intel' } }
    return @{ silicon = $si[0]; intel = $in[0] }
}
function Show-Macs($m) { if ($m.silicon -eq 'intel-mac' -and $m.intel -ne 'none') { return "one Intel Mac ($($m.intel)) makes both installers" } return "$($m.silicon) + $($m.intel)" }
function Choose-Macs {
    $pick = @()
    foreach ($k in @(@('Apple Silicon', $SiliconMacs), @('Intel', $IntelMacs))) {
        Say ""; Say "  Mac for the $($k[0]) installer:" Green
        for ($i = 0; $i -lt $k[1].Count; $i++) {
            $id = $k[1][$i]
            Say ("    {0}  {1}{2}" -f ($i + 1), $id, $(if ($id -eq 'intel-mac') { '   (made on the Intel Mac, no waiting - recommended)' } elseif ($i -eq 0) { '   (recommended)' } elseif ($id -match 'large$') { '   (paid GitHub plan)' } else { '' }))
        }
        Say "    0  skip this installer"
        $a = (Read-Host "  Number (Enter = 1)").Trim(); if (-not $a) { $a = '1' }
        $n = 0; if (-not [int]::TryParse($a, [ref]$n) -or $n -lt 0 -or $n -gt $k[1].Count) { Fail "'$a' isn't on the list. Nothing changed." }
        if ($n -gt 0) { $pick += $k[1][$n - 1] }
    }
    if ($pick.Count -eq 0) { Fail "Pick at least one Mac. Nothing changed." }
    Set-Content -Path $MacFile -Value $pick -Encoding ASCII
    Say "[OK] Macs: $($pick -join ' + ')" Green
}

# ============================================================================ Mac cloud build
function Start-Run {
    $before = @(Runs | ForEach-Object { $_.databaseId })
    & gh workflow run build.yml --repo $repo --ref main -f "flavor=$flavor" -f "silicon=$($macs.silicon)" -f "intel=$($macs.intel)" 2>&1 | ForEach-Object { Say "      $_" }
    if ($LASTEXITCODE -ne 0) { Fail "Couldn't start the build. Connect GitHub again (it adds the 'workflow' permission), then retry." }
    for ($i = 0; $i -lt 30; $i++) {
        Nap 4
        $new = @(Runs | Where-Object { $_.headSha -eq $local -and $before -notcontains $_.databaseId })
        if ($new.Count -gt 0) { return $new[0].databaseId }
    }
    Fail "The build didn't appear. Look at https://github.com/$repo/actions"
}

function Send-Code {
    # Uploads a clean copy, never the folder itself: an old .git in or above the folder can't get in the way
    $work = Join-Path $env:LOCALAPPDATA 'ReeseKing\cloud-upload'
    if (Test-Path $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    & robocopy "$Root" "$work" /E /XD .git build build-release build-dev build-logs dist JUCE .vs /XF *.zip *BACKUP*.json signing_key.json cloud-macs.txt /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { Fail "Couldn't copy the code (robocopy $LASTEXITCODE)." }
    & gh repo view $repo --json name 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        & gh repo create $repo --private --description "THE REESE KING (OCR Audio) - cloud builds" 2>&1 | ForEach-Object { Say "      $_" }
        if ($LASTEXITCODE -ne 0) { Fail "Couldn't create $repo." }
    }
    Push-Location $work
    try {
        & git init -q 2>$null
        if (-not (Test-Path (Join-Path $work '.git'))) { Fail "Git couldn't prepare the upload folder $work." }
        & git config core.autocrlf false; & git config core.safecrlf false
        & git config user.name $login; & git config user.email "$login@users.noreply.github.com"
        & git checkout -q -B main 2>$null
        & git add -A 2>$null
        foreach ($f in 'installer/mac/build-pkg.sh', 'installer/mac/scripts/postinstall', 'tools/ci/mac-sign.sh', 'tools/ci/mac-all.sh', 'tools/ci/mac-build.sh', 'tools/ci/mac-package.sh') { & git update-index --chmod=+x $f 2>$null }
        $tree = "$(& git write-tree)".Trim()
        $remote = "$(& gh api "repos/$repo/commits/main" --jq .sha 2>$null)".Trim()
        if ($remote -notmatch '^[0-9a-f]{40}$') { $remote = '' }     # empty repository
        $remoteTree = ''
        if ($remote) { $remoteTree = "$(& gh api "repos/$repo/git/commits/$remote" --jq .tree.sha 2>$null)".Trim() }
        if ($remoteTree -and $remoteTree -eq $tree) { Say "      [OK] GitHub already has exactly this code ($($remote.Substring(0,7)))." Green; return $remote }
        & git commit -q -m "THE REESE KING $ver" 2>$null
        & git remote add origin "https://github.com/$repo.git" 2>$null
        & git -c credential.helper= -c "credential.helper=!gh auth git-credential" push --force -q origin main 2>&1 | ForEach-Object { Say "      $_" }
        if ($LASTEXITCODE -ne 0) { Fail "Upload failed (see above). Connect GitHub again, then retry." }
        $sha = "$(& git rev-parse HEAD)".Trim()
        for ($i = 0; $i -lt 8; $i++) {
            if ("$(& gh api "repos/$repo/commits/main" --jq .sha 2>$null)".Trim() -eq $sha) { Say "      [OK] GitHub now has this code ($($sha.Substring(0,7)))." Green; return $sha }
            Nap 3
        }
        Fail "GitHub doesn't show the new code yet. Try again in a minute."
    } finally { Pop-Location }
}

# Why a build stopped: GitHub's own summary (it includes billing / no-Mac messages) + the error log.
# Always writes the file, even when GitHub has no log, and shows the important lines here.
function Save-Report($id) {
    $log = Join-Path $env:USERPROFILE 'Downloads\The Reese King Mac build error.txt'
    $sum = @(& gh run view $id --repo $repo 2>&1 | ForEach-Object { "$_" })
    $err = @(& gh run view $id --repo $repo --log-failed 2>&1 | ForEach-Object { "$_" })
    $hits = @($err | Where-Object { $_ -match 'error:|##\[error\]|CMake Error|FAILED:' } | ForEach-Object { ($_ -split "`t")[-1] -replace '^\S+Z ', '' } | Select-Object -Unique -First 12)
    @("THE REESE KING Mac build #$id", "https://github.com/$repo/actions/runs/$id", '', '===== WHAT GITHUB SAYS =====') + $sum + @('', '===== ERRORS =====') + $hits + @('', '===== LOG (end) =====') + @($err | Select-Object -Last 600) | Set-Content -LiteralPath $log -Encoding UTF8
    Say "      ---- what GitHub says ----" Yellow
    $sum | Where-Object { "$_".Trim() } | Select-Object -First 30 | ForEach-Object { Say "      $_" }
    $hits | ForEach-Object { Say "      $_" Red }
    Say "      Saved: $log  - send that file to Claude." Yellow
}

# Everything asked for was published, even if one Mac needed the other one's help (GitHub still calls that run "failure")
function Test-Published($id) { return @((RunInfo $id).jobs | ForEach-Object { $_ } | Where-Object { $_.name -eq 'Publish installers' -and $_.conclusion -eq 'success' }).Count -gt 0 }

function Build-Mac([string]$flavor) {
    foreach ($t in 'git', 'gh') { if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { Fail "$t isn't installed ($(if ($t -eq 'git') { 'https://git-scm.com/download/win' } else { 'https://cli.github.com' }))." } }
    $login = "$(& gh api user --jq .login 2>$null | Select-Object -First 1)".Trim()
    if (-not $login) { Fail "Not logged in to GitHub. Connect GitHub first." }
    $repo = "$login/$(if ($env:OCRFX_REPO_NAME) { $env:OCRFX_REPO_NAME } else { 'ReeseKing' })"
    $ver = (Get-Content -Raw (Join-Path $Root 'plugins.json') | ConvertFrom-Json).version
    $macs = Get-Macs
    $title = "The Reese King $flavor build: $($macs.silicon) + $($macs.intel)"      # = run-name in build.yml

    Say "[1/6] $($flavor.ToUpper()) $ver   ->   $repo" Green
    if ($flavor -eq 'dev') { Say "      DEV = unlocked forever, no license. For you, not for customers." Yellow }
    elseif ((Get-HeaderState) -notmatch '^[0-9a-fA-F]{200,}$') { Fail "Licensing is OFF in this code, so a RELEASE build would be unlocked for everyone. Set the key first (Licensing in the terminal menu, or LICENSE SETUP in the Builder)." }
    else { Say "      License: 30-day trial, then an OCRA key. Signing key $(Get-HeaderFingerprint $script:HeaderFile)" }
    Say "      Macs: $(Show-Macs $macs)"

    Say "[2/6] Uploading the code in $Root ..." Cyan
    $local = Send-Code

    # exactly one build of this: follow one that's running, reuse one that finished, redo only the part that stopped
    Say "[3/6] Checking builds on GitHub ..." Cyan
    $runs = @(Runs)
    foreach ($o in @($runs | Where-Object { $_.status -ne 'completed' -and $_.displayTitle -ne $title -or ($_.status -ne 'completed' -and $_.headSha -ne $local) })) {
        if ($o.headSha -eq $local -and $o.displayTitle -notlike "The Reese King $flavor *") { continue }     # RELEASE and DEV can build side by side
        & gh run cancel $o.databaseId --repo $repo 2>$null | Out-Null
        Say "      Stopped a build of $(if ($o.headSha -ne $local) { 'older code' } else { 'the same code on other Macs' }) (#$($o.databaseId))"
    }
    $id = $null
    $same = @($runs | Where-Object { $_.headSha -eq $local -and $_.displayTitle -eq $title } | Sort-Object { [long]$_.databaseId } -Descending)
    $going = @($same | Where-Object { $_.status -ne 'completed' })
    if ($going.Count -gt 0) { $id = $going[0].databaseId; Say "      This is already building (#$id) - following it." Green }
    elseif ($same.Count -gt 0 -and ($same[0].conclusion -eq 'success' -or (Test-Published $same[0].databaseId))) { $id = $same[0].databaseId; Say "      This was already built (#$id) - going straight to the download." Green }
    elseif ($same.Count -gt 0) {
        $id = $same[0].databaseId
        Say "      The last build of this code (#$id) didn't finish: $($same[0].conclusion)." Yellow
        Save-Report $id      # before re-running: a re-run hides the old reason
        & gh run rerun $id --repo $repo --failed 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) { Say "      Re-running only the parts that didn't finish." Green; Nap 8 } else { $id = $null }
    }
    if (-not $id) { $id = Start-Run; Say "      Started #$id." Green }

    # follow it to the end. A job waiting for one of GitHub's Macs just waits: cancelling puts it at the back of the queue.
    Say "[4/6] Building on GitHub's Macs - about 20-45 minutes. Leave this running." Cyan
    Say "      https://github.com/$repo/actions/runs/$id"
    $start = Get-Date; $last = ''; $warned = $false
    while ($true) {
        $info = RunInfo $id
        if ($info) {
            $jobs = @($info.jobs | ForEach-Object { $_ })
            $line = ($jobs | Where-Object { @('Pick the Macs', 'Check both installers') -notcontains $_.name -and $_.conclusion -ne 'skipped' } | ForEach-Object {
                $state = $(if ($_.status -eq 'completed') { $_.conclusion } elseif ($_.status -eq 'queued') { 'waiting for a Mac' } else { $_.status })
                "$($_.name -replace '^macOS ', ''): $state" }) -join '  |  '
            if ($line -and $line -ne $last) { Say ("      {0:hh\:mm\:ss}  {1}" -f ((Get-Date) - $start), $line); $last = $line }
            if ($info.status -eq 'completed') { break }
            if (-not $warned -and ((Get-Date) - $start).TotalMinutes -ge 20 -and @($jobs | Where-Object { $_.status -eq 'queued' -and $_.name -like 'macOS*' }).Count -gt 0) {
                Say "      (GitHub's Macs are busy, so it waits its turn. It is NOT cancelled.)" Yellow; $warned = $true
            }
        }
        if (((Get-Date) - $start).TotalMinutes -ge 180) { Say "[!] Still going after 3 hours. Run this again later: it picks this build up." Yellow; return }
        Start-Sleep -Seconds $Poll
    }

    $published = @($jobs | Where-Object { $_.name -eq 'Publish installers' -and $_.conclusion -eq 'success' }).Count -gt 0
    $uploaded = $published -or @($jobs | Where-Object { $_.name -eq 'Publish installers' } | ForEach-Object { $_.steps } | Where-Object { $_.name -eq 'Upload to the release' -and @('success', 'failure') -contains $_.conclusion }).Count -gt 0
    $downloads = Join-Path $env:USERPROFILE 'Downloads'
    if ($info.conclusion -eq 'success') { Say "[5/6] [OK] Build finished." Green }
    elseif ($published) {
        Say "[5/6] [OK] Build finished. One Mac had a problem, so the other one made its installer too." Green
        Save-Report $id
    } else {
        Say "[5/6] [X] Part of the build didn't finish ($($info.conclusion))." Red
        Save-Report $id
    }

    Say "[6/6] Downloading ..." Cyan
    # RELEASE and DEV installers have the same file names, so they get separate folders
    $dest = Join-Path $downloads "The Reese King Mac Installers\$($flavor.ToUpper())"
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Get-ChildItem $dest -Filter '*-macOS-*' -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
    $missing = @()
    foreach ($kind in @($(if ($macs.silicon -ne 'none') { 'AppleSilicon' }), $(if ($macs.intel -ne 'none') { 'Intel' })) | Where-Object { $_ }) {
        if (-not $uploaded) { $missing += $kind; continue }      # the release still holds files from an earlier build
        for ($i = 0; $i -lt 6; $i++) {
            if ($i) { Nap 10 }
            & gh release download "build-$flavor" --repo $repo --dir $dest --pattern "*-macOS-$kind*" --clobber 2>&1 | Out-Null
            if ($LASTEXITCODE -eq 0) { break }
        }
        if (@(Get-ChildItem $dest -Filter "*-macOS-$kind*.pkg" -ErrorAction SilentlyContinue).Count -eq 0) { $missing += $kind }
    }
    Get-ChildItem $dest -Filter '*.pkg' | ForEach-Object { Say ("      {0}  ({1:N0} MB)" -f $_.Name, ($_.Length / 1MB)) Green }
    if (@(Get-ChildItem $dest -Filter '*FAILED-TEST*').Count -gt 0) { Say "[!] FAILED-TEST = it was made, but the automatic plug-in test found a problem. Send Claude the FAILED-TEST .txt next to it." Yellow }
    if ($missing.Count -eq 2 -or ($missing.Count -gt 0 -and @(Get-ChildItem $dest -Filter '*.pkg').Count -eq 0)) { Fail "No installer came out of this build. The reason is above." }
    Say "$(if ($missing.Count) { '[!]' } else { '[OK] Done:' }) $dest" Green
    Say "     AppleSilicon.pkg = M-series Macs,  Intel.pkg = Intel Macs."
    try { Start-Process explorer.exe "`"$dest`"" } catch { }
    if ($missing.Count -gt 0) { Fail "The $($missing -join ' and ') installer is MISSING. The reason is above and in the txt in Downloads." }
}

# ============================================================================ licensing
function Show-License {
    $k = Get-HeaderKey
    if (-not $k) { Say "  License:    OFF - no signing key in this code. RELEASE builds are blocked until you set one." Red; return }
    Say "  License:    ON   signing key $(Get-KeyFingerprint $k)" Green
    Say "  Server:     $($k.activate_url)"
    $a = Get-InstalledActivation
    if (-not $a) { Say "  This PC:    not activated yet" }
    else {
        $ok = $false; try { $ok = Test-TokenSignature $a.token $k } catch { }
        if ($ok) { Say "  This PC:    activated ($($a.key)) and The Reese King accepts it" Green }
        else { Say "  This PC:    activated ($($a.key)) with a DIFFERENT signing key - The Reese King won't accept it" Red }
    }
}
function Save-License($k, [string]$url) {
    if ($k.activate_url -notmatch '^https://') { $k.activate_url = $url }
    if ($k.activate_url -notmatch '^https://') { Fail "That file has no server address in it. Set the server address first, then load the key." }
    if ([string]$k.modulus_hex -notmatch '^[0-9a-fA-F]{512}$' -or [string]$k.exponent_hex -notmatch '^[0-9a-fA-F]+$') { Fail "That isn't a full OCR signing key. Nothing changed." }
    $s = Read-LicSettings
    if (-not $s.website -and $k.website) { $s.website = $k.website }
    $s.appUrl = $k.activate_url -replace '/functions/activateLicense/?$', ''
    Write-PluginHeader $k $s
    Save-LicSettings $s
    Say "[OK] Saved. The next RELEASE build uses it." Green
}
function Licensing-Menu {
    while ($true) {
        Say ""; Say "  LICENSING" Yellow; Show-License; Say ""
        Say "    1  Use the key from another OCR plug-in (LicenseServerConfig.h or your key backup .json)"
        Say "    2  Change the server address"
        Say "    3  Test the server"
        Say "    0  Back"
        $a = (Read-Host "  Number").Trim()
        try {
            if ($a -eq '' -or $a -eq '0') { return }
            elseif ($a -eq '1') {
                Say "  Drag the file (or that plug-in's folder) into this window and press Enter:"
                $p = (Read-Host "  ").Trim().Trim('"', "'")
                if (-not $p) { continue }
                if (Test-Path -LiteralPath $p -PathType Container) { $p = Join-Path $p 'Source\ocr_licensing\LicenseServerConfig.h' }
                if (-not (Test-Path -LiteralPath $p)) { Fail "Can't find $p" }
                $new = Read-KeyFromText ([System.IO.File]::ReadAllText($p))
                if (-not $new) { Fail "There's no signing key in that file. Nothing changed." }
                $old = Get-HeaderKey
                if ($old -and (Get-KeyFingerprint $old) -ne (Get-KeyFingerprint $new)) {
                    Say "  This is a DIFFERENT key ($(Get-KeyFingerprint $new)) than the one in the code now ($(Get-KeyFingerprint $old))." Red
                    Say "  People activated with the old key won't be unlocked in builds made with the new one." Red
                    if ((Read-Host "  Type YES to change it") -cne 'YES') { Say "  Nothing changed."; continue }
                }
                Save-License $new $(if ($old) { $old.activate_url } else { '' })
            }
            elseif ($a -eq '2') {
                $u = (Read-Host "  Base44 app address, like https://ocrplugins.base44.app").Trim().TrimEnd('/') -replace '/functions/.*$', ''
                if (-not $u) { continue }
                if ($u -notmatch '^https://[^/\s"]+$') { Fail "That's not a full address. It starts with https:// and has nothing after the name." }
                $k = Get-HeaderKey
                if ($k) { $k.activate_url = Get-ActivateUrl $u; Save-License $k '' }
                else { Fail "Load the key first (1), then change the address." }
            }
            elseif ($a -eq '3') {
                $k = Get-HeaderKey; if (-not $k) { Fail "Load the key first (1)." }
                Say "  Testing $($k.activate_url) ..."
                $r = Invoke-Json $k.activate_url @{ license_key = 'OCRA-TEST-TEST-TEST'; machine_id = '0123456789abcdef'; product = 'builder-test' }
                $j = ConvertFrom-JsonSafe $r.body
                if ($j -and $j.error -eq 'invalid_key') { Say "  [OK] The server is live and refuses a made-up key, as it should." Green }
                elseif ($j -and $j.error -eq 'not_configured') { Fail "The server is up, but the secret OCRA_PRIVATE_KEY is missing in Base44." }
                elseif ($r.status -eq 0) { Fail "Can't reach it: $($r.body)" }
                else { Fail "Unexpected answer: HTTP $($r.status)" }
            }
        } catch { Say "[X] $($_.Exception.Message)" Red }
    }
}

# ============================================================================ run
function Run-Bat([string]$file, [string[]]$a) {
    & cmd.exe /c (Join-Path $PSScriptRoot $file) @a | Out-Host
    if ($LASTEXITCODE -ne 0) { Fail "$file stopped with an error (see above)." }
}
if (-not $Menu) {
    try { Build-Mac $(if ($Flavor) { $Flavor } else { 'release' }); exit 0 } catch { Say "[X] $($_.Exception.Message)" Red; exit 1 }
}
Set-Location $Root
while ($true) {
    $m = Get-Macs
    Say ""
    Say "============================================================" DarkYellow
    Say "  THE REESE KING  -  OCR AUDIO  -  BUILD TERMINAL" Green
    Say "============================================================" DarkYellow
    Show-License
    Say "  Macs:       $(Show-Macs $m)"
    Say ""
    Say "    1  Mac RELEASE      (trial + license, for customers)"
    Say "    2  Mac DEV          (unlocked, for you)"
    Say "    3  Windows RELEASE  + installer"
    Say "    4  Windows DEV      (unlocked, for you)"
    Say "    5  Install the last Windows build on this PC"
    Say "    6  Licensing"
    Say "    7  Choose Macs"
    Say "    8  Connect GitHub / switch account"
    Say "    0  Quit"
    $a = (Read-Host "  Number").Trim()
    try {
        switch ($a) {
            '1' { Build-Mac 'release' }
            '2' { Build-Mac 'dev' }
            '3' {
                if ((Get-HeaderState) -notmatch '^[0-9a-fA-F]{200,}$') { Fail "Licensing is OFF, so a RELEASE build would be unlocked for everyone. Set the key first (6)." }
                Run-Bat 'build-windows.bat' @('release', 'ALL'); Run-Bat 'build-installers-windows.bat' @('both', 'ALL')
            }
            '4' { Run-Bat 'build-windows.bat' @('dev', 'ALL') }
            '5' { Run-Bat 'install-windows.bat' @() }
            '6' { Licensing-Menu }
            '7' { Choose-Macs }
            '8' { Start-Process -FilePath cmd.exe -ArgumentList "/c `"`"$(Join-Path $PSScriptRoot 'cloud-setup.bat')`"`"" -Wait }
            '0' { exit 0 }
        }
    } catch { Say "[X] $($_.Exception.Message)" Red }
}
