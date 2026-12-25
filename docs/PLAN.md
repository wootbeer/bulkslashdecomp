# Plan

## 1. Byte-exact assembly (done)
- [x] All 14 programs build back to the original, of the Japanese disc and of the English patch (`tools/build.py`)
- [x] Code told from data, by following it. Some of Sega's hand-written library code (SGL) is still shown as numbers

## 2. Names
- [x] The same routine in several programs gets its name in all
- [x] A first batch: start-up, files, overlays, GFS, some of SGL, GCC's helpers, the messages over the game
- [x] The rest of Sega's libraries: SGL, PCM, sound, Cinepak, backup memory
- [x] The stages: the player's robot, enemies, bosses, navigators, maps
- [x] Title, stage select, ranking, ending
- [x] Variables and structures
- [ ] The numbers in the code: flags, kinds, palettes

## 3. C that compiles to the same bytes
- [x] The compiler: Cygnus 2.7-96Q3, with `-m2` and `-O` (see [NOTES.md](NOTES.md))
- [x] A tool that compiles C and compares it with the original, routine by routine (`tools/cmatch.py`)
- [x] The game's own routines: 873 of 875 (`tools/left.py` counts them). Sega's libraries stay assembly: the port replaces them
- [ ] `part_navigator_data` (select and ending, one piece of source): the same but for one copy of `number` to itself that ours keeps and the original doesn't
- [ ] A copy for history, before any modern feature: branch `original-named`

## 4. The port
SDL3, CMake; Windows, Linux, Steam Deck, Android. The original's look and play by default.
- [ ] What replaces SGL, VDP1, VDP2, the sound driver and the CD
- [ ] Modern features, off by default

[SaturnRecomp](https://github.com/sonsegajp/SaturnRecomp), a Saturn runtime, can be read for how the hardware behaves
(its `docs/HARDWARE.md`). It has no license, so none of its code can go in here.
