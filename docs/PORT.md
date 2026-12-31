# The port

`port/` turns the matched C into a native program with SDL3 and its GPU interface (Vulkan). How to build it is in
[BUILDING.md](../BUILDING.md).

## How it works
- `port/tools/translate.py` makes `port/gen/` (never committed) from `match/`. All variables stay at their Saturn addresses,
  big-endian, in one block of memory (`src/memory.h`). Data is read from the player's disc at run time.
- `src/hle.h` lists the library routines rewritten in C. The rest of Sega's libraries run from the player's disc on a small
  SH-2 interpreter (`src/sh2.c`). The game's own code never runs that way.
- `src/sgl.c`: what SGL did each frame, and on the second CPU: models, sprites, sorting.
- `src/render.c` and `shaders/`: VDP1's quads, then VDP2's layers in one pass, then the effects, then the picture at the
  window's size. After changing a shader run `python port/tools/compile_shaders.py`.
- `src/sound.c`: Sega's sound driver runs from the disc on a 68000 (`src/m68k.c`) with the sound chip in `src/scsp.c`.
- `src/movie.c`, `src/cinepak.c`: the films.
- `src/disc.c`, `src/chd.c`: disc images.
- `src/english.c`: the code changes of the English patch. Its texts come from the disc.
- `src/input.c`, `src/mouse.c`, `src/touch.c`, `src/rumble.c`: controls. `src/menu.c`: the settings.

The modern features never change the game's variables (cheats do). What the game decides by what is on the screen is
still worked out for 320 dots.

## Notes on the features
- **Smooth motion** (`src/motion.c`): the stages run at 30 frames a second. Everything drawn gets a note from `translate.py`, so
  it can be found again in the next frame and drawn in between. Costs up to one game frame of delay.
- **Widescreen** (`src/wide.c`): stages only; menus, films and briefings stay 4:3.
- **View distance** (`src/far.c`): the game creates an object only when the player is two squares away, and its behavior starts
  then. That stays. Farther away only its picture is shown, made in a copy of the game's memory. What flies or drives off
  gets no such picture.
- **Ground**: the Saturn shows VDP1's picture a frame late, so the game sends the ground late as well. The port has no such delay
  and uses the newest table (`read_ground()`).
- **Auto resolution** (`src/pace.c`): measures how long the card needs, then lowers the resolution, and only after that the
  framerate.
- **Water and floors**: screen-space reflections. The game doesn't mark water; `water_at` in `vdp2.frag` knows it by the pieces
  of the ground's map.
- **Film motion** (`src/between.c`): makes the pictures between those of the 15 fps films. Scene cuts are left alone.
- **All effects at once** (`src/effects.c`): the game has two channels for sound effects. Each effect is played once on a second
  copy of the chip and kept, then mixed freely.
- **Speakers** (`src/room.c`): places those effects around the player. Needs all effects at once.
- **Input**: pads and keys are read again right before the game reads them. Short taps are kept until then.

## Android
`port/android`, `src/android/phone.c`, `phone.h`. SDL is 3.4.16 there, with the patches in `port/android/sdl`.
- The disc is copied into the app, since a `.cue` couldn't find its `.bin` files otherwise.
- Phones have shader variants of their own (`_lean`, `_anew`, `_sky`, `_kept`), from the same files. Many mobile drivers are very slow
  with big shaders. Effects are compiled while the game runs, and one that a driver refuses is left out.
- A custom GPU driver is loaded with libadrenotools at the start. If the game doesn't get as far as drawing with it, the
  phone's own driver is used at the next start.

## Files it writes
In `data` beside the program (or `--data FOLDER`): `settings.txt`, `disc.txt`, the saves `BUL_SLA__0N.bup`, `log.txt` and, if turned
on, `performance.txt`. If the program's folder is read-only: `%APPDATA%\Bulk Slash` or `~/.local/share/Bulk Slash`. A save that can't be
read is kept as `.damaged`. The last start's log is kept as `before-log.txt`. After a crash the log ends with where it was;
`port/tools/crash.py PROGRAM LOG` names the routines, with the program of the same release.

## Tests
The pilot build plays a stage by itself:
```
python port/tests/pilot_addresses.py
cmake -S port -B build/pilot -DPILOT=ON
cmake --build build/pilot
build/pilot/bulkslash --no-window --fast --keys 200:s,300:s,400:s,500:s,600:s,700:a,... --pilot 4 --frames 6000 DISC
```
`--hash N` prints a sum of the game's variables every N frames, which must be the same with all settings. `--shot a.bmp`, `--wav a.wav`
and `--pilot-every N --pilot-folder DIR` write pictures and sound. The other tests are in `port/tests/`.
