# The port

`port/` turns the matched C into a program for today's computers, with SDL3 and its GPU interface (Vulkan).

## Building
Needs Python 3 with `pycparser`, CMake 3.20, a C compiler, and your disc set up as in the README.
```
python tools/build.py
python port/tools/translate.py
cmake -S port -B build/port
cmake --build build/port --config Release
```
CMake uses an installed SDL3, or fetches 3.2.20. So far this was only built and run on Linux.

## Running
`bulkslash DISC.cue` (or .bin, .iso). With a `.bin` alone there is no CD music: name the `.cue`.

Keys: arrows, Enter (Start), Z X C (A B C), A S D (X Y Z), Q W (L R); F11: full screen. Pads work too.
`--help` lists the options; `--no-window --fast --keys 200:s --frames 400 --shot a.bmp` is for tests.

## How it works
- `port/tools/translate.py` makes `port/gen/` (never committed) from `match/`. All variables stay at their Saturn
  addresses, high byte first, in one block of memory (`src/memory.h`); data comes from the player's disc at run time.
- `src/hle.h` lists the library routines that have C of our own. The other routines of Sega's libraries (102 of them)
  are run from the player's disc by a small SH-2, `src/sh2.c`. They are to be replaced one by one. The game's own code
  never runs that way.
- `src/sgl.c` does what SGL did each frame, and on the second CPU: models, sprites, sorting.
- `src/render.c` and `shaders/` draw: VDP1's quads at the window's size, then VDP2's screens in one pass.
  After changing a shader run `python port/tools/compile_shaders.py`.

- `src/sound.c` gives the game's commands to Sega's sound driver, which runs from the player's disc on a 68000
  (`src/m68k.c`) with the sound chip in `src/scsp.c`. The voices (`PCM_`) are played by `sound.c` itself.
  `tests/m68k.py` compares the 68000 with Musashi. `--wav FILE` records what is played.
- `src/movie.c` plays the films with the decoder in `src/cinepak.c`. `tests/film.py` compares it with ffmpeg's.

## State
- [x] Title, menu, stage select, briefing, demos; all seven stages, won with their bosses by the pilot (below)
- [x] Ending, staff roll, the navigators' films, ranking
- [ ] Saves: the game writes one and finds it again; the save menus are not tried yet
- [x] Sound effects, songs, voices and CD music (measured, not compared with a real Saturn by ear)
- [x] Films: every picture is the same as ffmpeg's, sound and length are right
- [ ] The English version, and `.chd` images
- [ ] Windows, Steam Deck, Android
- [ ] Modern features: widescreen, smoother motion. `--smooth-mesh` is a first one

## The pilot
A build for tests that plays a stage by itself: it flies to each target and hits what the player's shots could hit.
Its energy and time don't run out, walls don't stop it; the enemies, bosses and the stage's end are the game's.

    python port/tests/pilot_addresses.py
    cmake -S port -B build/pilot -DPILOT=ON
    build/pilot/bulkslash --no-window --fast --keys 200:s,300:s,400:s,500:s,600:s,700:a,... --pilot 4 --frames 6000 DISC

`--pilot-hit N`: how hard it hits (24); `--pilot-every N --pilot-folder DIR`: a picture every N frames.
