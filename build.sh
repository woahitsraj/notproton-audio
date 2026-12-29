#!/bin/sh
set -eu
cd "$(dirname "$0")"
root=build/NotProton-Audio
lib="$root/audio/NotProtonAudio.dylib"
mkdir -p "$root/audio" "$root/plugins" dist
clang -arch x86_64 -arch arm64 -mmacosx-version-min=15.0 -O2 -Wall -Wextra -Werror -fblocks -dynamiclib FollowOutput.c \
  -framework CoreFoundation -framework CoreAudio -framework AudioToolbox \
  -install_name @rpath/NotProtonAudio.dylib -o "$lib"
codesign -s - -f "$lib"
codesign --verify --strict "$lib"
cp notproton-audio.conf "$root/plugins/"
cp README.md LICENSE "$root/"
archive=NotProton-Audio.zip
rm -f "dist/$archive"
(cd build && zip -qX "../dist/$archive" NotProton-Audio/audio/NotProtonAudio.dylib \
  NotProton-Audio/plugins/notproton-audio.conf NotProton-Audio/README.md NotProton-Audio/LICENSE)
(cd dist && shasum -a 256 "$archive" > "$archive.sha256")
