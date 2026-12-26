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

## More of the same

**Two halves of 8 bytes**: a `struct { s32 x, y; } d;` (or `s8 *pair[2]`, `ANGLE a[4]`) lives in two registers in a row, and comparing its
members copies them first (`mov r8,r2; mov r10,r1; cmp/gt r1,r2`). Bigger ones lie on the stack: `mov.l r4,@r14` with the value still used
from r4 is `Vector d; d.x = a - b;`.

**Floats**: `float v[3]` keeps the values on the stack, `65536.0f` is read from memory; u32 to float and back is written out by the compiler
(two branches).

**Loops**
- A strength-reduced address (`add r8,r7` before and after the inner loop) is `to = squares + i * 256;` in the head of the outer one.
- `for (i = i0; i < n; i++)` with `cmp/ge; bt.s` in front, `do/while` without; `while (n--)` copies the value before it counts down.
- Clearing: `s8 *p = (s8 *)&x; s32 n = 28; for (i = 0; i < n; i++) *p++ = 0;`: the limit in a variable gives `cmp/ge`.
- `i = 0; global = i;`, then `for (; i < 40; i++)`: a zero that shares the loop's register.
- `for (n = a0; n >= 0; n = objects[n].after)` with an s8 n of its own copies the parameter; `while (a0 >= 0)` doesn't.
- The chain is often walked with a variable nobody set (`add_object_parts`): the bug is the original's.

**Variables**
- `near = place.z & MASK; z = near; near -= old;` when a value is copied away and then changed in place.
- `far = v[0]; ...; s16 v = c ? 4 : -4` has a `mov r1,r6` after the choice that an s32 doesn't.
- `stop = 0; if (a || b) stop = 1;` differs from `if/else` with both values.
- `x = c ? b : a` with the constant loaded between `tst` and the branch; `x = a; if (c) x = b;` loads it before `tst`.
- Declaration order gives the places on the stack.
- `T *p = x;` at the declaration loads the address before anything else.

**Expressions**
- `<< 12`, `<< 14` are shifts, `* 0x1000` is `mul.l`; `x * 0x10000` and `x << 16` differ in what they share.
- `(x & 0xF00) >> 7`, `(x & 0x300) >> 4` give logical shifts then the mask.
- `(u16)a >> 14 & 1` tests a bit with shifts; `(angle) & 0x4000 ? 1 : 0` doesn't.
- `(row - 33) * 94 + (column - 33)`: constants stay with their variable.
- `(table + j)[i * 5]` for the order in which an index is added up.
- `a + (s16)(b + 0x4000)` keeps the constant with b.
- `t * a` and `a * t` differ (`mul.l r3,r5`).
- `arg &= ~0xF8; if (!(arg & 7)) arg |= 4;` on the field itself, not on a copy.
- `ABS(a - b)` works the difference out twice; `v = a - b; if (v < 0) v = -v;` doesn't. `x < 0 ? -x : x` and `x >= 0 ? x : -x` both occur.
- One long `||` with the same expression twice (`z < R && x < R`), not a variable for it.
- `next.x < LO || next.x > HI` is one unsigned test.
- `flag++` gives `add #1`, `flag = 1` gives `mov #1`.
- `if (a) x = 0; else x = 1;` is a branch, `a ? 0 : 1` an xor.
- Arguments are worked out from right to left: nested calls go straight into the list.
- `f(x, y++)` is read, copied, added, stored, extended.
- `s32 (*f)()` against `void`: a void routine's address goes into r1, one with a result into r0.

**Structs**
- Tables with a head (`{ u16 count, room; u16 unknown[2]; u16 buildings[31][4]; }`) are one struct; the address is worked out from it every time.
- A struct of 4-byte things is copied by a routine of its own, one of bytes by `memcpy`.
- A menu's variables are one struct: a member is read again after a store through a pointer.
- `volatile`: `BIOS_BUP_VECTOR_ADDRESS`, `voice_pcm`, `slave_steps`.

## Which register, which stack slot

The compiler can say why: `-dl -dg -dL` write what the register and loop passes found.

- A variable's priority is `floor(log2(uses)) * uses / life`. A use in a loop counts once more for each loop it is in. The
  highest takes its register first, the lowest numbered that is free.
- `do { ... } while (0)`, as macros have it, counts as a loop: what is inside weighs more. `push_player_from_walls` and
  `find_radar_dots` need one. A constant used inside is loaded before it, unless a variable is read first:
  `do { x = at.z; at.z = x + 0x100000; } while (0);`.
- A constant or address is lifted out of a loop as long as `threshold * uses * life >= instructions in the loop`; the
  threshold falls with each one lifted. A few instructions more (`around[n] = 0; around[n] |= a; around[n] |= b;`) and the last is
  not lifted any more.
- What has no register gets its stack slot in the order of declaration, then what was pushed out, by the register it had.
  Two variables in one slot were pushed out of the same register.
- An expression with a result that is needed twice in a call: `f(x, a + (y = b + 28) & 63)` keeps the order that the sum in one
  expression loses.
- To keep two values from being joined, set the local more than once, or use one local for several things.

## And more

- Whether a routine has a result is seen where it is called: the address in r0, r12 or r13 means a result (`s32`, or none
  declared), r1 or r2 `void`. Its width counts too: ends of `case`s with calls are joined only if the results have the same
  type (`music_play` is `s16`, `sound_play` `s32`).
- Addresses outside the program are casts of constants, not variables: `((s32 *)0x06056000)[model]`.
- A test that can't fail (`if (time < 0)` after an unsigned division, `x / 512` of what is never negative) leaves no code, but
  what was in registers before it is loaded again after it.
- `s16 lag = a - b; x * (lag >> 7)`; `abs()` is built in and differs from the macro; `abs((u16)(a - b))`.
- `*p++` three times; `count = i = 0;`; `x = y = z = 0` stores z first.
- `player.blink--; player.hidden = player.blink & 1;`, `n = work[4] - 2; work[4] = n; if (work[4] <= 0)`,
  `state = work[3]--; if (!state)`, `x--; if (!x)`, `if (!--x)`, `if (!x--)`: all of them differ.
- `x = -256; if (c) x = 256;`, `if`/`else` and `?:` differ. So do two `case`s with the same body and one body for both.
- `angle += turn > limit ? limit : turn;`, `up = field; field = (up += a) > most ? most : up;`
- `{ s16 last = count - 1; choice = step(choice, by, last); }`: the argument in a variable is worked out before the others are loaded.
- An array's initialiser with mostly zeros is a `memset` and stores, otherwise a `memcpy`. A string written in a call lies
  between the routine's tables and its code.
- `Vector *to = &dark, *from = &clear;` when the addresses of locals are worked out before they are needed.
- One local used for a value and then for what is made of it: `level = slDivFX(...); level = (s16)(slMulFX(most, level) >> 16);`.
  Two locals put the result in another register (`cd_music_task`).
- `((x | 0x2000) & 0xE000) >> 13`: with the mask before the shift there is no `extu.w`.
- `angle = turn <= step ? angle + turn : old + step;` with `old` a copy; `(u32)x >> 16` is `shlr16`, a cast `swap.w`;
  `>> 16 >> 4` is not `>> 20`.
- An empty `if` leaves its `tst`. `if (kind) switch (kind)` tests twice.
- A text that two routines have is there once if they are in the same file: they were in the original.
- A routine's result that nobody uses still takes r0 at the call, and that can change registers and stack slots all over the
  routine (`part_navigator_data`: with `fill_text` as `void` the whole routine came out different, as `s32` it is the same). So check first
  what each called routine is declared to return.
- When registers differ and the C doesn't seem to: `cc1 -dumpbase A -dl -dg` writes what the compiler thinks (`A.LRE`: how
  often each variable is used; `A.GRE`: which register each gets, and which are taken away again and for which instruction).
