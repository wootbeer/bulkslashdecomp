/* What the translated game code (port/gen) stands on */
#ifndef GAME_H
#define GAME_H

#include "memory.h"
#include "hle.h"
#include "../gen/missing.h"

typedef struct {
    u32 address;
    void (*code)(void);
    int arguments;
    const char *name;
} Routine;

typedef struct {
    const char *name, *file;
    const Routine *routines;
    int count;
} Program;

typedef struct {
    u32 address;
    int size;
    const char *bytes;
} Text;

extern const Program programs[];
extern const int program_count;
extern const Text texts[];
extern const int text_count;

/* The routine at an address: of main, of the overlay that is loaded, or one of ours in place of the library's */
u32 call_at(u32 address, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h);
u32 not_translated(const char *name);
const Routine *routine_at(u32 address);
/* A routine of Sega's libraries that src/ has no C for: run from the disc by sh2.c */
u32 library(u32 address, int count, ...);

/* What translate.py puts before calls that draw. site: which call it is; which: of how many things, or -1 */
enum { IN_THE_WORLD = 1, ON_THE_RADAR = 2, OF_A_TREE = 4, FLAT = 8, SHINES = 16, SHINES_A_LITTLE = 32 };
void drawn_by(int site, int kind, int which);
void tree_by(int site, int kind, int which);
u32 draw_sprite_by(int site, int kind, int which, u32 routine, u32 place, u32 attributes, u32 angle);
u32 on_screen(u32 routine, int object, u32 place, u32 size);
void before_map(void);
u32 draw_wide_map(void);

void effect_asked(u32 id, u32 place);               /* effects.c: a sound effect is wanted; place: 0, or where */

#endif
