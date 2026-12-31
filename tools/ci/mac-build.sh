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
