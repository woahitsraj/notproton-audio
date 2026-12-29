#!/bin/sh
# Builds, checks and installs the plugin for the current user.
set -eu
cd "$(dirname "$0")"
if pgrep -xq steam_osx; then
  echo "Quit Steam completely, then run this again."
  exit 1
fi
if ! xcode-select -p >/dev/null 2>&1; then
  xcode-select --install || true
  echo "Finish installing Apple's Command Line Tools, then run this again."
  exit 1
fi
sh build.sh
sh test.sh
support="$HOME/Library/Application Support/notproton"
mkdir -p "$support/audio" "$support/plugins"
# Remove first: macOS can reject a signed library that was overwritten in place.
rm -f "$support/audio/NotProtonAudio.dylib"
cp build/NotProton-Audio/audio/NotProtonAudio.dylib "$support/audio/"
cp notproton-audio.conf "$support/plugins/"
echo "Installed. Open Steam and turn on Follow Mac sound output for your game."
