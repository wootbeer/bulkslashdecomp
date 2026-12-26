# Bulk Slash Decomp and Port

A decomp of **Bulk Slash** (Hudson Soft, 1997, Sega Saturn) into readable C, and a native port (SDL3) that runs on Linux; Windows,
the Steam Deck and Android are to follow.

Unofficial fan project, not affiliated with the rights holders. **No game files are included.** You need your own copy
of the game.

## Status
There is nothing to download yet, only to build. What is left is in [docs/PLAN.md](docs/PLAN.md).

- [x] All 14 of the game's programs build from assembly back to the original, byte for byte (SHA-1 match): the resident
      program and the 13 overlays. Their pictures, maps and sound are taken from your disc as they are
- [x] Names for all 5,556 routines of its 14 programs (one that seven stages share counts seven times), and for every variable that the C uses. The libraries have Sega's own names
- [x] Readable C for all of the game's own routines, that compiles to the same bytes with the game's own compiler
      ([match/](match)). Sega's libraries stay as they are
- [x] The port: all seven stages from the title to the ending, with sound and films, and modern graphics and sound that are
      off at first (see [docs/PORT.md](docs/PORT.md))
- [x] It plays the Japanese disc and the English patch, as `.chd`, `.cue`, `.bin` or `.iso`; keys, mouse and pad can be chosen
- [x] It runs on Linux and Windows; the Windows program was tried under Wine only

## Game Files
Put your disc image in `gamefiles/`: `.chd`, `.bin` (track 1) or `.iso`. The project is made from the original Japanese disc;
the English patch builds too, from the same names:

| Version | `1ST.BIN` SHA-1 |
|---|---|
| Japan (T-14310G, V1.001) | `a77616a014df36ab76b4942452a3d4bd6ce90122` |
| English patch 1.001 | `ca6e334e589e82d9cbf55cef6e65ecaf100b43e3` |

## Building
See [BUILDING.md](BUILDING.md).

## Docs
- [docs/PLAN.md](docs/PLAN.md): the road map
- [docs/MATCHING.md](docs/MATCHING.md): what the C has to look like for the compiler to give the same bytes
- [docs/NOTES.md](docs/NOTES.md) and [docs/STRUCTURES.md](docs/STRUCTURES.md): how the game is put together

## License
The project's own code is GPL-3.0; see [COPYING](COPYING). The game itself remains the property of its rights holders.
