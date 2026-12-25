# Building

## The decomp
Needs Python 3, GNU binutils for `sh-elf` (on Debian and Ubuntu, and so in WSL: `apt install binutils-sh-elf`; tested
with 2.40) and your disc image in `gamefiles/`. A `.chd` also needs `chdman`, which comes with MAME
(`apt install mame-tools`).
```
python tools/build.py
```
Add `--en` for the English patch, here and to the other tools: its files go to `decomp/en/` and `build/en/`.

The assembly is the game's own code, so it isn't in the repo: this takes the files from your disc, makes
`decomp/*.s` from them, builds each program and checks that it is the same as the original. If the tools aren't in
`PATH`, set `SH_PREFIX` to what comes before `as` (such as `C:/sh/bin/sh-elf-`), and `CHDMAN` to `chdman`.

What the assembly is made from:
- `decomp/symbols.txt`: names of routines and variables, by program. A name given in one is given to the same routine in
  the others
- `decomp/hardware.txt`: the Saturn's registers and the boot ROM's routines
- `decomp/entries.txt`: code that can't be found by following the program

## The C
`match/PROGRAM/*.c` is C that the game's own compiler turns into the same bytes:
```
python tools/cmatch.py
```
Needs that compiler, Cygnus 2.7-96Q3 for the Saturn, which isn't in the repo: put the folder with `CC1.EXE`, `CPP.EXE`,
`GO32.EXE` and `EMU387` at `compiler/`, or set `COMPILER_DIR` to it. It is a DOS program and is run in
[DOSBox](https://www.dosbox.com) (`dosbox` in `PATH`, or `DOSBOX` set to it). `-v` shows both sides of a routine that differs.

## Tools
- `tools/disc.py`: takes the files out of the disc image, to `build/jp/disc/` and `build/en/disc/`
- `tools/modules.py`: the programs, and where each is loaded
- `tools/sh2.py`: SH-2 instructions
- `tools/codemap.py`: finds the code; run it for how much of each program is code
- `tools/names.py`: names, and the same routine in several programs
- `tools/gen_asm.py`: makes the assembly, and counts the names
- `tools/left.py`: which of the game's routines have no matching C yet

For finding C that matches (these need `pycparser`):
- `tools/autodraft.py`: a first draft of each routine, in `build/draft/`
- `tools/trydraft.py PROGRAM FILE`: compiles several versions of a routine and shows how far each is from the original
- `tools/permute.py PROGRAM ROUTINE`: makes small changes to a draft until it matches
- `tools/adopt.py PROGRAM`: puts the drafts that match in `match/`, in the files that `match/files.txt` lists
