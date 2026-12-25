# Structures
Found while naming. The Japanese disc and the English patch share these addresses.

"Proved" = read off the code that writes and reads the field. "Guess" = fits, not checked. Names with a `?` in [symbols.txt](../decomp/symbols.txt) are guesses too.
All numbers are hex offsets unless said otherwise; sizes in bytes; w = 16 bit, l = 32 bit, b = 8 bit. xyz = three l, 16.16; up is negative y.

## Game flow (proved unless marked)
- main runs overlays with run_overlay; each leaves its answer in next_program (06022518).
- MOVIE.BIN -> TITLE.ALL. Title: -1 = play, 0 = demo (after 0x708 frames without a button).
  title_result: 2 play, 1 demo, -1 options, -2 START taken back.
- play_game: SEL_DEMO.ALL (navigator menu if any is cleared, stage menu, briefing) -> ALL.ST1-7 -> back to select; after the last END.ALL (movie, staff roll, the navigator's movie if navigator_level >= 0x2000) -> RANK.ALL.
- Stages come in groups: 0-2, 3-5, 6 (table stage_groups in select).
- RANK.ALL: result (only if all 7 cleared) -> prize picture from 100000 points (one of 3 per navigator) -> name entry if the score is in the best ten -> ranking. Saves before showing the ranking; -1 = leave.
- Name entry changes some names: SEX -> SOX, AHO -> YOU, AAA -> CAP.
- stage_end_asked (06023436): 1 demo over, -2 destroyed, -3 time out; stage_result (06021FC2): above 0 cleared, below 0 lost. time_left counts 18000 (decimal) frames at 30/s.
- second_battle (06023614): the second part of a boss battle: set in stages 4 and 7 with new sections and music, by the boss of stage 6 and by the last boss.
- In stage 4 the plane carries the explosives. The stages' own names, from the briefings: 1 Grün, 2 Gold, 3 Braune, 4 Schwarz, 5 Rot.
- Messages over the game: 0-8 destroyed, cleared, complete, failure, warning, time up, continue, count, game over.
- Two CPUs: the slave runs player_task, player_shot_task, spark_task, weather_task (proved, through the slave-call in stage_loop).

## Odd thing worth knowing
- Title, select, ranking and ending keep their small shared variables at 06014F7C-06014F9A. That is inside main's own C library (free() starts at 06014F7C), so they overwrite its code. It does no harm because the game never calls free(). The generated source therefore says ".long free" for the menus' cursor variable; that is not a call.

## objects (060613F0, 112 decimal x F0) - proved
0-63 enemies, 64-79 flybys, 80-111 effects/items (kinds 0-13); each range has its own free list.
+00 w flags: 1 in use, 2 root, 4 child, 8000 started/draw, 80 sprite not model, 10 parts share damage, 20/40 flashing parts
+02 w hit: 80 touched player, 8000 by a player's shot, 4000 by an enemy shot, 100 off screen, 1 flash
+04 w matrix flags; +06 w what can hit it; +08 w kind; +0A w number in the stage's map (8000 = keep)
+0C b damage type; +0D b hit shape (0 ball, 1 and 2 cylinder); +0E w radius; +10 w height; +12 w step (own state)
+14 xyz place; +20 xyz speed; +2C xyz offset; +38 xyz hit direction; +44 xyz scale; +50 3w middle; +56 w turning order; +58 3w angles
+5E b parts; +5F b root; +60 b part before; +61 b part after (-1 end); +62 b own number in the chain; +63 b parent
+64 w hidden; +66 w model or picture; +68 w frame; +6A w sprite flags; +6C w color; +6E w sprite angle; +70 l sprite scale
+74 w life; +76 w points; +78 w age; +7C w argument; +7E w damage it does; +80 matrix 4x3 (+A4 world place); +B0-+EE own work
- Tables: object_routines 0605A21C (by kind), object_parts 0605A35C.
- +7A is the kind's own counter. A negative low byte of the flags: drawn as a sprite.
- Kinds in every stage: 7 bomb flash, 8 target, 9 a target's shield, 10 item box, 11 navigator, 12 item, 13 start of the boss, 14 falling piece, 15 explosion, 16 gun turret, 17 tank, 18 helicopter, 19 diver, 20 flying robot, 21 antiaircraft gun, 25 item taken, 64 boss. From 32 on they are the stage's own: in stage 1 34 tripod, 35 hovering gunner, 40 flamethrower, 49 floating sign, 50 bridge, 51 rocket tank, 52 car, 53 sailboat, 65 and 66 broken part and light of the boss.

## Enemy shots (shots 0605F7F0, 64 decimal x 70) - proved
+00 flags, +02 hit, +04 flags (80 hits the player, 8000 can be shot down), +06 kind, +08 damage type, +0A radius, +0C xyz, +18 speed, +24 offset, +30 scale, +3C turning order, +3E 3w angles, +44 model, +46 frame, +48 sprite flags, +4A color, +4C sprite angle, +50 l sprite scale, +54 step, +56 damage, +58 argument, +5A age, +5C hidden, +5E.. own work

## Player's shots and effects (player_shots 0605A760, 48 decimal x B0) - proved
0-39 shots, 40-47 effects.
+00 flags, +02 hit, +06 what it can hit, +08 kind, +0A radius, +0C xyz, +18 speed, +24 offset, +30 turning order, +32 3w angles, +38 scale, +44 l sprite scale, +48 b parts, +49 b root, +4A b before, +4B b after, +4C b own number, +4D b parent, +4E picture, +50 frame, +52 sprite flags, +54 color, +56 angle, +5A damage, +5C argument, +5E age, +62 hidden, +64 matrix (+88 world place), +94.. own work, +A0 the object it follows (homing)
+60 frames of a sword's swing, +AA the mark of a target that is locked on
- Kinds: table 060590CC: 0 gun, 1 Flame, 2 Bezier, 3 Napalm, 4 charged bomb, 5 its blast, 6 homing missile, 8 trail of the sword, 9 flame of the jet, 10 shadow, 11 the player's explosion, 12 rings, 13 hit flash, 14 thruster, 15 weapon or sword in the hand.

## Sparks (0605CB00, 124 decimal x 28) - proved
+00 flags, +02 age, +04 xyz, +10 scale, +1C 3w angles, +22 b kind, +23 b turning order, +24 b model, +25 b next, +26 w argument

## Weather (0605DF40, 146 decimal x 1C) - proved
+00 flags, +02 age, +04 xyz, +10 l speed/scale, +14 w angle, +16 w color, +18 w picture. Only stages 2, 4, 6.

## Menu parts (parts, 64 decimal x A0; same in title, select, ranking, ending) - proved
+00 flags, +02 flags (300 = how the sprite is drawn), +04 kind, +06 step, +08 xyz, +14 speed, +20 offset, +2C scale, +38 3w middle, +3E turning order, +40 3w angles, +46 b parts, +47 b root, +48 b before, +49 b after, +4A b own number, +4B b parent, +4C w hidden, +4E w picture, +50 w frame, +52 w sprite flags, +54 w color, +56 w angle, +58 l sprite scale, +5C w argument, +60 matrix, +90.. own work

## Player (0605C9F0) - proved unless marked
+00 flags, +02 hit, +08 xyz, +14 old xyz, +20 speed, +2C wanted speed, +44 push out of walls, +58 kick-back, +5C acceleration, +64 l speed shown (max 999), +68 l throttle (0-100000), +70 points to add, +74 pitch, +76 yaw, +7A tilt, +7E camera height (0-4000)
+80 on the ground, +82 in the air, +84 jump, +86 state (0 normal, 1-2 sword, 4 destroyed), +88 radius, +8A form (0 robot, 1 plane), +8C charge, +90 transforming, +94 energy change, +98 weapon wanted (guess), +9A weapon 0-3, +A0 weapon energy (max 780), +A8 animation, +AC frames, +B0 frame, +B6 picture, +C0 hidden, +C4 blink after a hit
+38 walking speed before it is turned by the yaw, +E6 turning speed; next_form counts the frames of a change of form
- Energy itself is 060235D0 (1000 = full); score 06023544 (max 999999 decimal).

## Map - proved
- 06092000: objects of the stage. A table of 257 w, the first object of each of 16 x 16 squares of 512 (place_objects takes 8 off for the middle of the map), then entries of 0E bytes: kind (low 14 bits) and angle (top 2), strength needed, x, y, z, argument, number in the low byte with the room in the top 4 bits.
- height_map (0605A214) points to 256 x 256 words: low 7 bits height x 16, bits 8-14 the open space under it x 16. The top is the sum of both: `((h & 0x7F00) >> 4) + (h & 127) * 16`.
- 0026C000: kind of ground, a byte for each square of 32 (C0 = water), 128 in a row.
- 06094000: table of models, by picture number.
- targets (0605A4F0, 16 decimal x 14): +0 on, +2 number, +4 x, +C z, +10/+12 place on the big map.

## Navigators - proved
- navigator 0-6 or -1; navigator_level 0-4000, a new step at 2000. At a stage's end raise_navigator_level adds by what each likes: 0 time as robot, 2 time as plane, 1 points, 3 time left, 4 items taken of those made, 5 energy, 6 a count of long chains (guess for 6).
- Voices: name entry uses clip navigator*8 + 2..5 of VCDM.DAT; the menus +0 and +1.
- Lines 1-17 in the stage, each with a priority (line_priorities); a new one replaces a less important one.

## Save (176 decimal bytes) - proved
000 rankings, ten x 0C: +0 l score (shown times 10), +4 b stage (7 = all), +5 b navigator (7 = none), +6 three letters
078 8b navigators_cleared; 080 8w navigator_levels; 090 22 bytes, one for each word of saved_words (pictures won: 3 per navigator, then 1 without)
0A8 b count of cleared navigators; 0A9 b difficulty; 0AA b stereo; 0AB b pad type; 0AC "USE" (last used) or "NOUS"

## Mistakes in the original
- `main` clears the first byte of 060FFC00 1024 times instead of 1 KB.
- `fly_in_text_task` tests `y < 40 && y < 28`; the first was meant for x.
- `add_object_parts` walks the chain with a variable nobody has set.

## Where the names come from
What the code does, the texts in the programs, the readme of the English patch, and what has been written about the game (Wikipedia, Hardcore Gaming 101, almarsguides for the controls). No scan of the manual was found. The names of the libraries' routines (`CPK_`, `STM_`, `GFS_`, `sl...`) are Sega's.
