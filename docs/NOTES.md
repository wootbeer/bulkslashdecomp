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

It is Cygnus's for the Saturn, `cygnus-2.7-96q3 SOA-960904`, with `-O -m2`. With `-O2` routines come out different
(`music_fade_out` loads an address twice, as `-O` does), and without `-m2` a 32-bit multiplication is a call.

What the C has to be like:
- A variable that is used for two loops stays one variable (`i` in `load_stage`): two of them get other registers
- An address added up as a number, `(from & 0xFFF) + (u32)palettes`, isn't the same as `palettes + (from & 0xFFF)`: it
  changes which registers are used (`color_fade_task`)
- The order of statements shows, also in what a loop starts with (`load_overlay`)
- A result kept in a local before it is stored in a global isn't the same as storing it and reading it back (`random`)

## The English patch
Version 1.001 keeps every program's size and addresses. It changes texts, the font, the voices and films, and some code
(in the port: `port/src/english.c`):
- `1ST.BIN`: `set_buttons` is new, and starts at `06004CD0`; `play_game` and `play_demo` call it there. It knows a fourth
  layout, D, made for Sega's Twin-Stick. Its tables: the buttons (`06004DAC`, 2 rows of 8 words), what moves and turns
  (`06004DCC`, 4 rows of 8), and the buttons that call the navigator (`06004DAA`: X Y Z, or R for D). The patch
  doesn't put the last one back when another layout is chosen after D; the port does.
- `TITLE.ALL`: `part_pad_cursor`, `draw_pad_menu` and `pad_menu_step` for the fourth layout, and a new routine at
  `06026550` that clears the texts and moves four of them.
- All stages: `player_face_boss` and `map_task` use the word at `06004DAA` instead of 0x70, and the small map is always
  shown (`big_map_shown` is always 1).

Many texts are drawn with new letters in KANJI.FON, two to a cell. `tools/cmatch.py --en` reports the changed routines as
different, since `match/` has the original's.

## Rankings
`first_rankings` (`06004F24`): ten scores of 12 bytes: the score, a number, three letters. The game copies them to
`rankings` when it has none of its own.
