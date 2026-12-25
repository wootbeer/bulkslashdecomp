# How the game is put together

## Programs
`1ST.BIN` is loaded at `06004000` at the start and stays. It loads one overlay at a time at `06026000`, over data of its
own that it needs only at the start, and calls it there (`run_overlay`).

| Program | File | What |
|---|---|---|
| main | `1ST.BIN` | start-up, SGL, files, sound, backup memory, the order of things |
| title | `TITLE.ALL` | title and options |
| select | `SEL_DEMO.ALL` | stage select and the story |
| movie | `MOVIE.BIN` | plays the opening (`BS_OP.CPK`) |
| stage1-7 | `ALL.ST1`-`ALL.ST7` | the game |
| ending | `END.ALL` | the ending |
| ranking | `RANK.ALL` | best scores and name entry |
| error | `ERR.ALL` | an error screen |

## Overlay files
The first sector is a list of sections, four big-endian longs each: first sector, number of sectors, where it is loaded,
0. A count of 0 ends it. The first section is the code; the others go to low work RAM, VDP1 and VDP2 memory and sound
RAM. `BVD.BIN` has the same form and no code.

The stages are one program linked seven times, each with its own enemies: more than 400 routines are the same in all.

## Libraries
Their version texts are in the programs: SGL 2.10, GFS_SGL 2.11, PCM 1.16, CPK 1.20 (in movie and ending). The C library
is newlib.

## The compiler
GCC: `r14` is a frame pointer in every routine (`mov r15,r14` ... `mov r14,r15`), constants follow each routine, and a
`switch` is `mova table,r0` / `mov.w @(r0,r1),r1` / `add r1,r0` / `jmp @r0`. The texts of a routine come before it.

It is Cygnus's for the Saturn, `cygnus-2.7-96q3 SOA-960904` (`cc1` for DOS; it runs in DOSBox). C written for it gives the
game's bytes for `allow_soft_reset`, `soft_reset_asked` and `sub_06006688`, 64 bytes in all, constants included. These
three are too short to tell the optimization level: they are the same with `-O`, `-O2` and `-O3`.
- `-m2` is on: without it a 32-bit multiplication calls `__mulsi3`, and `random` has `mul.l`
- `-O` or `-O2` isn't settled. `sub_060066B0` loads the address of a variable twice, as `-O` does and `-O2` doesn't
- `random` and `sub_060066B0` don't match yet; how their C is written is also open

## Rankings
`first_rankings` (`06004F24`): ten scores of 12 bytes: the score, a number, three letters. The game copies them to
`rankings` when it has none of its own.
