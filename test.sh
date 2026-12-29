#!/bin/sh
# Run after ./build.sh, on a Mac with a sound output.
set -eu
cd "$(dirname "$0")"
out=build/test
mkdir -p "$out"
clang -dynamiclib tests/fake_winecoreaudio.c -framework AudioToolbox -o "$out/winecoreaudio.so"
clang tests/check.c -o "$out/check"
"$out/check" build/NotProton-Audio/audio/NotProtonAudio.dylib "$out/winecoreaudio.so" > "$out/log" 2>&1 ||
  { cat "$out/log"; exit 1; }
cat "$out/log"
grep -q 'Hooked 2 calls' "$out/log"
grep -q 'Watching macOS output' "$out/log"
echo PASS
