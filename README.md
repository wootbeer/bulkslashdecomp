# Bulk Slash (1997 Saturn) Decomp and Port

You will need the game files from a licensed copy in order to play it.

A decomp of Bulk Slash (Hudson Soft, Sega Saturn) into readable C that compiles to the
same bytes, and a native port made from it with [SDL 3](https://libsdl.org).

Unofficial, and not affiliated with the rights holders. **No game data is included.**
You need your own copy of the game to build or play this.

Available for Windows, Linux / Steam Deck and Android.

## Features
- The whole game, from title to ending, with its sound, films and saves.
- Plays the Japanese disc, or the English patch 1.001.
- **Widescreen:** 16:10, 16:9, 21:9, 32:9 or any window, with the HUD at the sides.
- **Higher resolutions** up to 8K, and anti-aliasing.
- **Smooth motion** at your display's framerate.
- **Field of view**, and longer view distance for buildings, objects and enemies.
- **Effects:** bloom, light from explosions, ambient occlusion, water and floor reflections, motion blur.
- **Picture:** redrawn or soft textures, smoother movies, sharpening, scan lines, color settings.
- **Sound:** all effects at once, 5.1, 7.1 or headphones, echo, bass, clearer sound, separate volumes.
- **Controls:** modern dual-stick or original layout, keyboard and mouse with mouse steering, rumble. Everything can be remapped.
- **Android:** touch controls, and custom GPU drivers (like Turnip on Snapdragon).
- **Save states:** six slots, at any point in the game. They only work with the version that made them, so use the game's own saves to keep your progress. Don't load states from people you don't trust.
- **Cheats**, restart from the menu, an FPS counter.
- Portable, no runtimes to install, and every setting works on the command line.

It starts close to the original. **Modern preset** in the settings turns on most of the new features.

## Game Files
A disc image as `.chd`, `.cue`, `.iso` or `.bin`. A lone `.bin` has no CD music, so use the `.cue`.

| Version | `1ST.BIN` SHA-1 |
|---|---|
| Japan (T-14310G, V1.001) | `a77616a014df36ab76b4942452a3d4bd6ce90122` |
| English patch 1.001 | `ca6e334e589e82d9cbf55cef6e65ecaf100b43e3` |

The game asks for the image once. You can also put it next to the program.

## Download
Get the latest build from the [Releases](https://github.com/wootbeer/bulkslashdecomp/releases) page.
- **Windows 10/11:** unzip it anywhere and run `bulkslash.exe`.
- **Linux:** extract the `.tar.gz` and run `bulkslash`. Needs glibc 2.31 or newer.
- **Steam Deck (untested):** in Desktop Mode, extract it with your disc image in the same folder,
  add `bulkslash` to Steam as a non-Steam game, then play it from Gaming Mode.
- **Android 11 or newer:** install the `.apk`. Needs a 64-bit device with Vulkan 1.1.

All need a graphics driver with Vulkan. The first start takes a little longer, while shaders are prepared.

## Playing
F1 opens the settings (Back, View or Select on a controller). F11 is full screen.

| Saturn | Keyboard |
|---|---|
| D-pad | Arrows or WASD |
| Start | Enter |
| A, B, C | Z, X, C |
| X, Y, Z | 1, 2, 3 |
| L, R | Q, E |

Settings and saves are in the `data` folder next to the program. `bulkslash --help` lists the command line options.

## Issues and Limitations
Known:
- Steam Deck is untested. Android is tested on a Retroid Pocket 6 only.
- Flying enemies still appear at the original distance, so they don't act early.

Else:
- Please see the "Issues" section in GitHub. Attach `data/log.txt` (after a restart:
  `data/before-log.txt`). For slow spots, turn on
  Screen > Performance log and attach `data/performance.txt` too.
- Android: long-press the app icon and choose **Share log**.

## Decomp
All 14 of the game's programs build back to the original, byte for byte. The game's own code is
readable C in [match/](match). Sega's libraries stay as assembly, made from your disc.
The branch [original-named](https://github.com/wootbeer/bulkslashdecomp/tree/original-named) is a copy
from before any port work.

- [BUILDING.md](BUILDING.md): how to build the decomp and the port
- [docs/PORT.md](docs/PORT.md): how the port works
- [docs/MATCHING.md](docs/MATCHING.md): how to write C that matches
- [docs/NOTES.md](docs/NOTES.md) and [docs/STRUCTURES.md](docs/STRUCTURES.md): how the game is put together

## Changes
See [CHANGELOG.md](CHANGELOG.md).

## Credits
- [SDL](https://libsdl.org): windowing, graphics, audio and input
- [libadrenotools](https://github.com/bylaws/libadrenotools) by Billy Laws (BSD-2-Clause): custom GPU drivers on Android
- Hyllian's xBR, whose rule the redrawn textures follow
- [SaturnRecomp](https://github.com/sonsegajp/SaturnRecomp), for its notes on the Saturn's hardware

## License
The project's own code is GPL-3.0; see [COPYING](COPYING). The game itself remains the property of its rights holders.
