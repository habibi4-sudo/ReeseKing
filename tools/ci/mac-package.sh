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
