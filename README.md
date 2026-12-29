# NotProton Audio

**[Download for Mac (.dmg)](https://github.com/woahitsraj/notproton-audio/releases/latest/download/NotProton-Audio.dmg)** · [ZIP](https://github.com/woahitsraj/notproton-audio/releases/latest/download/NotProton-Audio.zip) · [Release notes and checksum](https://github.com/woahitsraj/notproton-audio/releases/latest)

Follow the Mac’s current sound output while a Windows game is running. Install once and turn it on separately for any game using NotProton’s Rosetta or ARM64 (FEX) runner. No game files or individual game IDs are required.

## Install

To build and install from this source, quit Steam and run `sh install.command` in this folder. The steps below are for installing a downloaded release by hand.

The release library is signed with Developer ID and notarized by Apple. Eject the disk image after copying the files.

1. Quit your games and fully quit Steam. Open **NotProton-Audio.dmg** or extract the ZIP.
2. In Finder press Shift-Command-G and open `~/Library/Application Support/notproton/`.
3. Create an `audio` folder there if needed and copy `audio/NotProtonAudio.dylib` into it. Copy `plugins/notproton-audio.conf` into the existing `plugins` folder. Create the folder if needed. Keep your other plugins.
4. Reopen Steam. In **Library → game → Properties → Compatibility**, choose a NotProton Rosetta or ARM64 runner and enable **NotProton Audio → Follow Mac sound output**. Launch the game.
5. Switch the sound output in macOS Control Center. A brief pause is normal. The in-game device name may stay the same.

The option starts off for each game. To turn it off, uncheck it and restart the game. To uninstall, quit Steam and remove only `plugins/notproton-audio.conf` and `audio/NotProtonAudio.dylib`.

## Compatibility

Built for macOS 15 or later, NotProton with a Rosetta or ARM64 (FEX) runner. ARM64 support is new and has not been tested with a game. On ARM64, NotProton loads plugins into x64 and 32-bit Windows programs only. Works independently of your graphics backend. Native Mac games are unsupported. Avoid games that prohibit plugins.

The plugin routes playback-only streams created by Wine’s Core Audio driver. It leaves the macOS default, volume and microphone alone. It cannot correct a game’s speaker mix, change its saved device ID or revive an audio engine that stops sending audio. Some games may still require a restart.

Use one output switching plugin per game. If you have [Metaphor Audio Fix](https://github.com/woahitsraj/MetaphorMacosAudioFix), enable **Metaphor Audio Fix → Follow macOS audio output** for that game and leave **Follow Mac sound output** off there. This plugin adapts the [original MIT-licensed routing code](https://github.com/woahitsraj/MetaphorMacosAudioFix/blob/v0.2.0/macos/FollowOutput.c).

## Build

To build locally, run `./build.sh` with Apple Command Line Tools installed, then `./test.sh` to check the hooks on this Mac. The archive and checksum are written to `dist/`. Local builds use ad hoc signatures. For diagnostics, look for `[NotProtonAudio]` in the game’s `notproton-wine.log`.

## Publishing

On the signing Mac, set `SIGN_ID` to your Developer ID Application identity and `NOTARY_PROFILE` to a validated notarytool Keychain profile. From a clean, published main branch, run `./scripts/release.sh VERSION` with a version such as `0.2.0`. The script signs the Mac code, submits it to Apple, attaches the ticket to the disk image and stages a GitHub draft. The tag workflow verifies the signed downloads before publication. The signing key stays on the Mac.
