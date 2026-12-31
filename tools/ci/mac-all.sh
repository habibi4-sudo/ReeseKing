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
