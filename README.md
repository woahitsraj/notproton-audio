# NotProton Audio

**[Download NotProton-Audio.zip](https://github.com/woahitsraj/notproton-audio/releases/latest/download/NotProton-Audio.zip)** · [Release notes and checksum](https://github.com/woahitsraj/notproton-audio/releases/latest)

Follow the Mac’s current sound output while a Windows game is running. Install once and turn it on separately for any game using NotProton’s Rosetta runner. No game files or individual game IDs are required.

## Install

1. Quit your games and fully quit Steam. Unzip NotProton-Audio.zip.
2. In Finder press Shift-Command-G and open `~/Library/Application Support/notproton/`.
3. Create an `audio` folder there if needed and copy `audio/NotProtonAudio.dylib` into it. Copy `plugins/notproton-audio.conf` into the existing `plugins` folder. Create the folder if needed. Keep your other plugins.
4. Reopen Steam. In **Library → game → Properties → Compatibility**, choose a NotProton Rosetta runner and enable **NotProton Audio → Follow Mac sound output**. Launch the game.
5. Switch the sound output in macOS Control Center. A brief pause is normal. The in-game device name may stay the same.

The option starts off for each game. To turn it off, uncheck it and restart the game. To uninstall, quit Steam and remove only `plugins/notproton-audio.conf` and `audio/NotProtonAudio.dylib`.

## Compatibility

Built for macOS 15 or later, NotProton 1.3.1 and CrossOver 26.3 under Rosetta. Works independently of your graphics backend. Native Mac games and FEX are unsupported. Avoid games that prohibit plugins.

The plugin routes playback-only streams created by Wine’s Core Audio driver. It leaves the macOS default, volume and microphone alone. It cannot correct a game’s speaker mix, change its saved device ID or revive an audio engine that stops sending audio. Some games may still require a restart.

Use one output switching plugin per game. If you have [Metaphor Audio Fix](https://github.com/woahitsraj/MetaphorMacosAudioFix), enable **Metaphor Audio Fix → Follow macOS audio output** for that game and leave **Follow Mac sound output** off there. This plugin adapts the [original MIT-licensed routing code](https://github.com/woahitsraj/MetaphorMacosAudioFix/blob/v0.2.0/macos/FollowOutput.c).

## Build

Pushing a version tag such as `v0.1.0` publishes the ZIP and checksum on GitHub. To build locally, run `./build.sh` with Apple Command Line Tools installed. The archive and checksum are written to `dist/`. The library is ad hoc signed. For diagnostics, look for `[NotProtonAudio]` in the game’s `notproton-wine.log`.
