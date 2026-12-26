# More modern graphics and sound: what is possible

Scoped from the code on 26 December 2026; nothing here is built or tried yet. What is already there is in
[PORT.md](PORT.md). Not wanted: packs of textures, sounds or music.

All of it is to be off at first, with a line of its own in the settings, and none of it may change the game's variables
(`--hash` checks that).

## What the port gives us
- Every corner of a model has its distance (`w` in `Quad`), and its place a frame ago (`before_x`...). Sprites have only
  a depth to be sorted by.
- The ground's place under each dot is worked out in `vdp2.frag`, so its distance can be too.
- A sound that comes from somewhere has its place (`sound_play_at`), and the game knows where the ear is.

## What is in the way
- There is no depth picture: things are drawn from far to near, as on the Saturn.
- `vdp2.frag` puts scene and panels together in one go. A glow or blur would smear the panels.
- The stages never set a light (`slLight` is only used in the menus), so the sun's place has to be chosen for each stage.

## Graphics, in this order

| # | Idea | Size | Notes |
| --- | --- | --- | --- |
| 1 | Colors: CRT tones, brightness, contrast, saturation; scan lines | small | On the finished picture |
| 2 | Calmer ground: more dots averaged where it is far away | small to medium | Against flicker in the distance; near dots stay sharp |
| 3 | **Scene, panels and depth apart** | medium | Shows nothing by itself; 4 to 10 need it |
| 4 | Glow of explosions, shots, engines and lamps | small after 3 | |
| 5 | Explosions and shots light up what is near them | medium after 3 | Needs a list of the pictures that shine |
| 6 | Darker corners where things meet (ambient occlusion) | medium after 3 | Buildings and machines stand on the ground better |
| 7 | Real shadows of buildings and machines | large after 3 | Try stage 1 first: shadows painted in the pictures could double up |
| 8 | Water that mirrors sky and buildings | medium to large after 3 | The game doesn't mark water: a list by hand for each stage |
| 9 | Motion blur | small after 3 | The player's machine stays sharp |
| 10 | HDR monitors | medium after 4 | Can only be judged on such a monitor |

## Sound, in this order

| # | Idea | Size | Notes |
| --- | --- | --- | --- |
| 1 | Volumes for songs, effects and voices | small to medium | Songs and effects share a chip: its voices have to be told apart |
| 2 | Cleaner mixing: finer steps between samples, no clipping | small | The voices are 8 bits at 22 kHz; what is lost stays lost |
| 3 | Night mode, more bass | small | |
| 4 | **More effects at once** | medium | The game has two channels for effects and drops what doesn't fit. A second copy of the driver and chip would play the rest |
| 5 | Sounds all around: 5.1, 7.1, headphones | medium | The game sets left and right once, when a sound starts, and front and back sound the same. Ours would follow the camera |
| 6 | Echo between buildings and in stage 7 | small to medium | A matter of taste |

## Later, perhaps
3D for glasses and headsets, and a photo mode, both after graphics 3; rumble.

## Not worth it
- Ray tracing and new lighting for everything: the pictures have no data for it, and light is painted into them.
- Rounder models: the flat, angular shapes are the game's look, and the seams would open.
