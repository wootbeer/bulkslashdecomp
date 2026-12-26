# More modern graphics and sound: what could follow

Scoped on 26 December 2026. What is there already is in [PORT.md](PORT.md): picture shapes, resolutions, glow, light of
explosions, darker corners, colors, scan lines, volumes, night mode, more effects at once.
Not wanted: packs of textures, sounds or music; real shadows (the game's are painted into its pictures).

All of it is to be off at first, with a line of its own in the settings, and none of it may change the game's variables
(`--hash` checks that).

## Graphics
| Idea | Size | Notes |
| --- | --- | --- |
| Calmer ground: more dots averaged where it is far away | small to medium | Against flicker in the distance; near dots stay sharp |
| Motion blur | small | The player's machine stays sharp |
| Water that mirrors sky and buildings | medium to large | The game doesn't mark water: a list by hand for each stage |
| HDR monitors | medium | Can only be judged on such a monitor |

## Sound
| Idea | Size | Notes |
| --- | --- | --- |
| Sounds all around: 5.1, 7.1, headphones | medium | `effects.c` knows each effect's place already |
| Cleaner voices: finer steps between samples | small | They are 8 bits at 22 kHz; what is lost stays lost |
| Echo between buildings and in stage 7, more bass | small to medium | A matter of taste |

## Later, perhaps
3D for glasses and headsets, a photo mode, rumble.

## Not worth it
- Ray tracing and new lighting for everything: the pictures have no data for it, and light is painted into them.
- Rounder models: the flat, angular shapes are the game's look, and the seams would open.
