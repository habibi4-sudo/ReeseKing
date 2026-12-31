#!/bin/sh
# Everything that must be true before a version goes to customers.   sh tools/ci/release-check.sh [folder with JUCE]
#   needs: cmake, ninja (or make), a C++ compiler; pluginval is used when PLUGINVAL points at it
# Plug-in formats tested: the VST3 in pluginval (strictness 8), the engine and window directly. A run in the DAWs themselves is still yours: see TESTING.md.
set -e
cd "$(dirname "$0")/../.."; ROOT=$PWD; B=${BUILD_DIR:-$ROOT/build-check}; OUT=$B/results; FAIL=0; mkdir -p "$OUT"
step () { printf '\n== %s\n' "$1"; }
step "Versions agree"
V=$(python3 -c "import json;p=json.load(open('plugins.json'));assert p['version']==p['plugins'][0]['version'];assert p['plugins'][0]['code']=='RsKg' and p['companyCode']=='Ocra' and p['bundleIdPrefix']=='com.ocraudio.reeseking';print(p['version'])")
grep -q "THE REESE KING  $V" README.md || { echo "README says another version"; FAIL=1; }
grep -q "^## $V" CHANGELOG.md || { echo "CHANGELOG has nothing about $V"; FAIL=1; }; echo "$V"
step "Build"
cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release -DFX_SNAPSHOTS=ON -DFX_DEVELOPER_BUILD=OFF ${1:+-DFX_JUCE_DIR="$1"} > "$OUT/configure.log"
cmake --build "$B" --config Release --parallel > "$OUT/build.log" 2>&1 || { tail -40 "$OUT/build.log"; exit 1; }
T=$(find "$B" -type f \( -name ReeseKing_Test -o -name "ReeseKingTest" -o -name "ReeseKing_Test.exe" -o -name "ReeseKingTest.exe" \) | head -1); P=$(find "$B" -type d -name "*.vst3" | head -1)
step "Own tests"
"$T" "$OUT" > "$OUT/tests.log" 2>&1 || FAIL=1; grep -E "ok |FAIL|ALL GOOD" "$OUT/tests.log"
if [ -n "$PLUGINVAL" ]; then step "pluginval, strictness 8"; "$PLUGINVAL" --strictness-level 8 --timeout-ms 200000 --validate "$P" > "$OUT/pluginval.log" 2>&1 && echo "passed" || { tail -25 "$OUT/pluginval.log"; FAIL=1; }; fi
printf '\n'; [ $FAIL = 0 ] && echo "READY: $V" || echo "NOT READY"; exit $FAIL
