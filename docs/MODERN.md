# More modern graphics and sound: what could follow

Scoped on 26 December 2026. What is there already is in [PORT.md](PORT.md): picture shapes, resolutions, glow, light of
explosions, darker corners, mirroring water and floors, redrawn pixel art, a sharper picture, motion blur, calm ground, colors, scan lines, volumes, night mode, more effects at once,
speakers all around and headphones, echo, deep bass, clear sound.
Not wanted: packs of textures, sounds or music; real shadows (the game's are painted into its pictures).

All of it is to be off at first, with a line of its own in the settings, and none of it may change the game's variables
(`--hash` checks that).

## Graphics
| Idea | Size | Notes |
| --- | --- | --- |
| HDR monitors | medium | SDL can ask for such a window (`SDL_WindowSupportsGPUSwapchainComposition`). The effects' pictures need finer steps than 8 bits, then what shines (`scene`) can be brighter than white. Can only be judged on such a monitor, so after there is a Windows build |

## Later, perhaps
3D for glasses and headsets, a photo mode, rumble.

## Not worth it
- Rays of the sun: no stage's sky has one.
- Ray tracing and new lighting for everything: the pictures have no data for it, and light is painted into them.
- Rounder models: the flat, angular shapes are the game's look, and the seams would open.
