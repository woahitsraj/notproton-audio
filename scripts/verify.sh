#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tag=${1:?Pass a version tag}
name=NotProton-Audio
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
verify() {
  codesign --verify --strict --check-notarization -R='anchor apple generic and certificate leaf[field.1.2.840.113635.100.6.1.13] exists and certificate leaf[subject.OU] = "7HF3FFL9S6"' "$1"
}
(cd dist && shasum -a 256 -c "$name.dmg.sha256" "$name.zip.sha256")
verify "dist/$name.dmg"
xcrun stapler validate "dist/$name.dmg"
ditto -x -k "dist/$name.zip" "$tmp"
root="$tmp/NotProton-Audio"
verify "$root/audio/NotProtonAudio.dylib"
lipo "$root/audio/NotProtonAudio.dylib" -verify_arch x86_64
lipo "$root/audio/NotProtonAudio.dylib" -verify_arch arm64
cmp README.md "$root/README.md"
cmp LICENSE "$root/LICENSE"
cmp notproton-audio.conf "$root/plugins/notproton-audio.conf"
