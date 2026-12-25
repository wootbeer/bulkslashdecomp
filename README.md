# Bulk Slash Decomp and Port

A decomp of **Bulk Slash** (Hudson Soft, 1997, Sega Saturn) into readable C, and later a native port for Windows, Linux,
the Steam Deck and Android.

Unofficial fan project, not affiliated with the rights holders. **No game files are included.** You need your own copy
of the game.

## Status
There is nothing to play yet. What is left is in [docs/PLAN.md](docs/PLAN.md).

- [x] All 14 of the game's programs build from assembly back to the original, byte for byte (SHA-1 match): the resident
      program and the 13 overlays. Their pictures, maps and sound are taken from your disc as they are
- [ ] Names for its routines and variables: begun, 118 of 5,562 (a routine that seven stages share counts seven times)
- [ ] C that compiles to the same bytes
- [ ] The port

## Game Files
Put your disc image in `gamefiles/`: `.chd`, `.bin` or `.iso`. So far the project is made from this version:

| Version | `1ST.BIN` SHA-1 |
|---|---|
| English patch 1.001 | `ca6e334e589e82d9cbf55cef6e65ecaf100b43e3` |

The original Japanese disc (T-14310G) is not compared yet.

## Building
See [BUILDING.md](BUILDING.md).

## Docs
- [docs/PLAN.md](docs/PLAN.md): the road map
- [docs/NOTES.md](docs/NOTES.md): how the game is put together

## License
The project's own code is GPL-3.0; see [COPYING](COPYING). The game itself remains the property of its rights holders.
