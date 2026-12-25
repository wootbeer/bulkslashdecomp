# Matching the C

The compiler is Cygnus 2.7-96Q3's `cc1 -O -m2`, run in DOSBox by the tools. A routine is done when the assembly
that comes out has the original's bytes.

## The tools

| | |
|---|---|
| `tools/autodraft.py PROGRAM -r N` | writes C for every routine that isn't done, compiles it, tries the options of `tools/draft.py` on the nearest, N rounds |
| `tools/permute.py PROGRAM` | shuffles the near ones: names, order, temporaries, casts |
| `tools/trydraft.py PROGRAM FILE [-w]` | tries versions written by hand. The file has a head, and before each version `//// NAME`. `-w` keeps a match as the routine's draft |
| `tools/look.py PROGRAM FILE ROUTINE...` | shows the best draft of a routine and what differs; FILE can be changed and given to trydraft |
| `tools/adopt.py PROGRAM` | moves what matches from `build/draft` to `match/PROGRAM`, with names, in the original's files |
| `tools/cmatch.py FILE...` | compiles files of `match/` and compares each routine |

## How the original was written

K&R C, no prototypes: arguments are int, results s32 unless declared. Things that give different code though they mean the same:

**Variables**
- One local that is used again for something else keeps its register: a routine with four cases and a different variable in each
  seldom matches, with the same one in all it often does. Parameters are changed in place (`angle -= x`).
- `v = a + b; v &= 0xFF; x = v + c;` differs from the same in one expression. Each `v op= y` is an instruction on v's register.
- `s16`/`u16`/`s8` locals are extended after each change (`exts.w`, `extu.b`); an s32 with a cast where it is used is extended there.
- A local that isn't used takes stack (`add #-12,r15` with nothing in it: `Vector unused;`).
- Tables: `s16 t[6][3] = {...}` in a routine is copied with `memcpy` or word by word, its data lies before the routine.
  `s8 text[8] = "WARNING"` is copied by `mov.b @r1+`.

- Locals filled at the start are initialisers: `Vector a = { 0, 0, 0 };`, `struct { s8 *text; s32 x, y; } t[2] = { { "A", 20, 4 }, ... };`.
  Stores to the stack that nothing reads are such locals too. An ordinary variable can be one of them: `u8 at = 0;` before a table is
  set before the table, and variables declared after it later.
- A register that later has the result (r0) and earlier something else: the same variable is returned
  (`v = pad; ...; v = 0; if (c) v = 1; return v;`).
- 8 bytes of unused stack are a `Point`, 12 a `Vector`; arrays of 8 bytes or less stay in registers.

**Signs**
- A global that is tested without `extu.w` is signed, with it unsigned. `!(pad_now[0] & button_up)` with `and; extu.w; tst`: at least one of them is u16.
- `x & 255` gives `mov.w; extu.b`, `(u8)x` gives `mov.b` of the low byte.
- s16 = -1 is `mov #-1`; u16 = 0xFFFF comes from the pool. `|= 0x8100` on an s16 is a `mov.w` constant.

**Expressions**
- Absolute values are `x >= 0 ? x : -x` (a macro), often followed by `>> 16`.
- `cond ? a : b` puts the copy in the branch's delay slot where `if`/`else` doesn't.
- `a = b = c = 0` differs from three statements.
- `x * 30 << 3` isn't `x * 240`.
- Constants: `a + 0x4000 - b` is worked out as `a - b + 0x4000` unless a variable or a cast to s16 holds the first part.

**Arrays and structs**
- `objects[i].field` everywhere, not a pointer kept in a local. An index by axis needs the member to be an array:
  `objects[i].speed[axis]` with `extern ObjectAxes objects[]`; a cast doesn't give the same.
- An address "symbol + constant" in the code is a field or a fixed element: `next_target_shot[64]`, not a variable of its own.
- `table[i]` with a table of structs multiplies the index each time; a local `i` of s16 taken from a field is loaded once.
- A struct given by value (`fly_in_text(box, ...)`): put together on the stack, read by 4 bytes, no address taken.

- `a1[at++] = x` in both arms, and `*p = *p * 2 - 225` / `*p = *p * 2 - 224` in several: written out each time, the compiler joins the ends.
- `v = f(...) << 16` when only the shifted value is used.

**Control**
- `switch` also for two or three cases: tests in the middle first, a range (`case 1: case 2:`) is one test, and the value is
  signed (`cmp/gt`) even if it was read as u8.
- The same ends are put together by the compiler: write `if (r >= 0) hit = 1;` in each case, not a `goto`.
- `while (i >= 0) { ...; i = next[i]; }`: the test is copied before the loop. `for (;;)` with a `break` isn't.
- `if (bad) return -1; ... return r;` and `if/else` with one result variable differ; try both.
- A `for` whose step is last, with a store in the branch's delay slot: the store is the last statement of the body.

**Registers**: if only the names of two registers differ, the order in which variables are first used, or how many times, isn't
the original's: one variable for two things, a temporary more or less, an expression written the other way round (`b + a`).
