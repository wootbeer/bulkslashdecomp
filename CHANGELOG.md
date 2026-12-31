# Changelog

## [Unreleased]

### Added
- A community build for the Anbernic RG DS Plus, with the radar on the second screen (`port/handheld`). Made and maintained by KClough.
- `log.txt` says where the game crashed, and the last start's log is kept as `before-log.txt`.

### Fixed
- After a pause, the sound could crackle for some seconds: its buffer wasn't filled up again.
- "Effects at once: All": after a save state was loaded into a newly started game, the effects had the echo of the music in them, and took much longer to be made.

## [1.1.0] - 2026-12-28

### Added
- Save states, in the settings: six slots, at any point in the game. They only work with the version that made them. Thanks to KClough.
- A build option for Linux handhelds with a phone's graphics chip (`-DMOBILE_GPU=ON`). Thanks to KClough.

### Changed
- Android: the stages are drawn faster, so Auto resolution can stay higher. Thanks to KClough.

### Fixed
- Android: the picture could stay at the size it had before Android hid its bars. 16:9 then didn't fill the screen, and everything was stretched a little.

## [1.0.1] - 2026-12-28

### Added
- Cheat: All stages. The stage select goes on to every stage that isn't cleared.

### Fixed
- The arrow to the next target often pointed the wrong way. Thanks to KClough.

## [1.0.0] - 2026-12-28

First release. Compared with the Saturn original:

### Added
- Windows, Linux / Steam Deck and Android versions, for the Japanese disc or the English patch 1.001.
- Widescreen (16:10, 16:9, 21:9, 32:9 or any window), with the HUD at the sides.
- Resolutions up to 8K, anti-aliasing, and Auto resolution to keep the framerate up.
- Smooth motion at the display's framerate. The original runs at 30 fps in the stages.
- Field of view, and view distance for buildings, objects and enemies.
- Glow, light from explosions, ambient occlusion, water and floor reflections, motion blur, smooth transparency.
- Smooth or redrawn textures, smoother movies, sharpening, TV colors, scan lines, brightness, contrast, gamma and saturation.
- All sound effects at once, 5.1, 7.1 and headphones, echo, deep bass, clear sound, night mode, separate volumes.
- Remappable keyboard, mouse and controller, mouse steering, stick swap and invert, rumble.
- Android: touch controls, custom GPU drivers, Share log.
- Cheats: energy, time, weapons, stronger shots.
- Restart and Quit in the menu, Original and Modern presets, FPS counter, command line options.

### Changed
- Modern controls by default: left and right turn the plane, L and R slide it. Controls > Control style has the original.
- The picture is drawn at the window's resolution.
- Saves are files next to the program instead of the Saturn's memory.

### Fixed
- The ground and sky were shown a frame late.
- Sound effects cut each other off (Effects at once: All).
- The ground jumped while jumping and flying (Smooth motion).
- The distant ground flickered (Distant ground: Calm).
- Uneven movement in the movies (Film motion).
- A damaged save was deleted. It is now kept as a `.damaged` file.
