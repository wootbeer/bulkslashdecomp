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
CMake uses an installed SDL3, or fetches 3.2.20. The Windows program is made on Linux with MinGW:
```
cmake -S port -B build/win -DCMAKE_TOOLCHAIN_FILE=port/mingw.cmake
cmake --build build/win
```
It is a single `bulkslash.exe` without a console window, that needs nothing but a graphics driver with Vulkan. The code is
meant to build with Visual Studio too, but that wasn't tried.

## Running
`bulkslash DISC.chd` (or .cue, .bin, .iso), Japanese or with the English patch 1.001: the same program plays both. With a
`.bin` alone there is no CD music: name the `.cue`.
Without a name, it takes an image that lies beside the program, or asks for one, and remembers it; drop another one on the
program to change it.

It is portable: saves, settings and `disc.txt` are in the folder `data` beside the program, and an image beside the program is
found again wherever the folder is moved. `--data FOLDER` puts them elsewhere. Where nothing can be written beside the
program, they are in `%APPDATA%\Bulk Slash` or `~/.local/share/Bulk Slash`; what is there is copied to `data` once.

Every line of the settings menu is an option too, only for that time: `--shape 16:9 --resolution 1440 --glow strong
--rumble light --button-a "Z,Mouse 4,West"`. `--original` and `--modern` set everything; options after them change it further.

Keys at first: arrows, Enter (Start), Z X C (A B C), A S D (X Y Z), Q W (L R); F11: full screen. Pads work too. All can be
changed on the settings' page BUTTONS: each button of the Saturn's pad takes two keys, mouse buttons (with those at its
sides) or turns of the wheel, and one button, trigger or right stick of a pad. Enter, then press it; Delete empties it.
The page CONTROLS has the rumble (off at first), and what the right stick does: nothing, L and R, or what it does on
Sega's Twin-Stick, for the English version's controller type D.
F1 or the pad's Back button opens the settings; they are kept in `settings.txt` beside the saves.
The window can have any size and shape, and comes back as it was left. `--size 1280x720` sets it.
`--help` lists the options with their values; `--no-window --fast --keys 200:s --frames 400 --shot a.bmp` is for tests.

## How it works
- `port/tools/translate.py` makes `port/gen/` (never committed) from `match/`. All variables stay at their Saturn
  addresses, high byte first, in one block of memory (`src/memory.h`); data comes from the player's disc at run time.
- `src/english.c` has what the English patch changed in the code, and is asked when that disc is in. Its texts are read
  where they are on the disc.
- `src/chd.c` reads `.chd` images by itself. `tests/chd.c` compares all sectors with what `chdman` gives.
- `src/input.c` has the keys, the mouse and the pad (`tests/input.c` tries it with a made-up pad), `src/rumble.c` the rumble:
  hits, explosions, the sword, the charged bomb, jumps and changing, stronger when nearer.
- `src/hle.h` lists the library routines that have C of our own. The other routines of Sega's libraries (99 of them)
  are run from the player's disc by a small SH-2, `src/sh2.c`. They are to be replaced one by one. The game's own code
  never runs that way.
- `src/sgl.c` does what SGL did each frame, and on the second CPU: models, sprites, sorting.
- `src/render.c` and `shaders/` draw: VDP1's quads at the chosen resolution, then VDP2's screens in
  one pass, then the effects of a stage, then all of it at the window's size with the player's colors.
  After changing a shader run `python port/tools/compile_shaders.py`.

- `src/sound.c` gives the game's commands to Sega's sound driver, which runs from the player's disc on a 68000
  (`src/m68k.c`) with the sound chip in `src/scsp.c`. The voices (`PCM_`) are played by `sound.c` itself.
  `tests/m68k.py` compares the 68000 with Musashi. `--wav FILE` records what is played.
- `src/movie.c` plays the films with the decoder in `src/cinepak.c`. `tests/film.py` compares it with ffmpeg's.

## Modern features
All are off at first. "Everything modern" in the settings, or `--modern`, turns them on, except what is a matter of taste
(smooth textures, shiny floors, motion blur, sharper, colors, scan lines, echo, deep bass,
night mode); "Everything as on the Saturn", or `--original`, turns them off again.

- **Picture shape** (`src/wide.c`): a stage can be 4:3, 16:10, 16:9, 21:9, 32:9, or as the window is, from 9:16 (more to
  see above and below) to 32:9. Menus, films and briefings stay 4:3. The panels stand at the sides, and come to the middle
  while something lies across the places where their picture is cut.
- **Resolution**: the window's, the Saturn's own, or 480 to 4320 lines, whatever the window's size.
- **Smooth motion** (`src/motion.c`): the game makes 30 pictures a second in the stages; the port shows as many as the
  monitor can. Every thing drawn is known again by a note `translate.py` puts before each call that draws, and is shown
  on its way from the last frame to this one. That costs up to one frame (1/30 s) of delay.
- **View distance**: buildings show 2 or 3 times as far away, and the far haze moves back with it.
- **Smooth edges** (2x2 to 4x4 dots for each one shown), **smooth textures**: soft, or drawn anew
  (`drawn.glsl`: slanted edges of pixel art become lines, by the rule of Hyllian's xBR), **smooth transparency** (instead of every
  second dot).
- **Glow** of explosions, shots, engines and lamps, **light of explosions** on the ground, buildings and machines near them, and
  **darker corners** where things stand or meet: `shaders/glow.frag`, `effects.frag`, `corners.frag`. For these the quads also
  write down each dot's distance and which way it faces, and `vdp2.frag` what shines and what is a panel. Panels never glow.
- **Water mirrors** the sky, buildings and machines, with moving ripples, in stage 1 (the sea) and 6 (the ice). The game
  doesn't mark water: `water_at` in `vdp2.frag` knows it by the pieces of the ground's map. It can only mirror what is on
  the screen, so it fades when the camera looks down.
- **Shiny floors**: the same mirror without ripples, over the floor's own color, in the night city (2), the tunnels (5) and
  the fortress (7).
- **Motion blur** (`blur.frag`): each dot is spread along the way it moved in a part of the game's frame. Your machine and
  the panels stay sharp.
- **Calm distant ground**: up to 25 of the ground's dots are averaged for one far away, so that it flickers less.
- **Sharper**: small differences stand out more, without bright seams (`fit.frag`).
- **Colors**: brightness, contrast, gamma, saturation, the deeper tones of a TV, scan lines.
- **Effects at once** (`src/effects.c`): the game has two channels for sound effects, and one cuts off or keeps out another.
  Each effect is played once on a second copy of the chip and kept; then all that the game asks for are mixed, and follow
  the camera while they sound. The driver goes on with the game's commands, only silently.
- **Speakers** (`src/room.c`): stereo, headphones, 5.1, 7.1, or what the system has. The effects come from where they happen,
  behind the player too; music stays in front, the voices come from the middle. On headphones the farther ear hears an
  effect up to 0.6 ms later and duller. This needs "effects at once: all": the driver itself only knows left and right.
- **Echo** of each stage's place: streets, tunnels, the fortress; none in space, and less above the roofs of the cities.
- **Deep bass** under 90 Hz, by the bass speaker if there is one.
- **Clear sound**: curves instead of lines between samples, and the smoothest voice that fits its 8 bits. It is a small gain:
  1 to 1.6 dB nearer to the original in a test with a made-up voice.
- **Volumes** for music, effects and voices, and a **night mode**. The mix is held under the limit instead of clipping.

The game doesn't notice any of it: what it decides by what is on the screen is still worked out for 320 dots.
In the pilot build, `--hash N` prints a sum of the game's variables every N frames: it is the same for all settings.

## State
- [x] Title, menu, stage select, briefing, demos; all seven stages, won with their bosses by the pilot (below)
- [x] Ending, staff roll, the navigators' films, ranking
- [x] Saves: the four places of the game's own menu (CONFIG, BACKUP SELECT) are the files `BUL_SLA__0N.bup` beside the
      settings. Tried: new ones, choosing, coming back after a restart, a full disk, damaged files. The Saturn deleted what
      it couldn't read; here it is kept as `.damaged`
- [x] Sound effects, songs, voices and CD music (measured, not compared with a real Saturn by ear)
- [x] Films: every picture is the same as ffmpeg's, sound and length are right
- [x] The English version: menus, all four controller types, briefings, saves, all seven stages won, staff roll
- [x] `.chd` images: LZMA, deflate, FLAC (all that `chdman` makes at first; not Zstandard)
- [x] Windows, 64 bits. Under Wine all seven stages, pictures, sound, films and saves are the same as on Linux, byte for
      byte. Not tried yet: a real Windows with a real graphics card and pad
- [ ] Steam Deck, Android
- [x] The modern features above, and a settings menu. Not tried yet: a real graphics card's speed, monitors over 60 Hz
- [x] Choosing keys, mouse and pad buttons; rumble. Tried with a made-up pad, not with a real one

## The pilot
A build for tests that plays a stage by itself: it flies to each target and hits what the player's shots could hit.
Its energy and time don't run out, walls don't stop it; the enemies, bosses and the stage's end are the game's.

    python port/tests/pilot_addresses.py
    cmake -S port -B build/pilot -DPILOT=ON
    build/pilot/bulkslash --no-window --fast --keys 200:s,300:s,400:s,500:s,600:s,700:a,... --pilot 4 --frames 6000 DISC

`--say-pictures`: when each picture is shown, and how far it is between two frames. `--pilot-hit N`: how hard it hits (24); `--pilot-every N --pilot-folder DIR`: a picture every N frames.
