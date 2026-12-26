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

#endif
