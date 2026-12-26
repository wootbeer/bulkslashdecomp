/* A 68000, for the sound driver on the player's disc */
#ifndef M68K_H
#define M68K_H

#include "memory.h"

typedef struct {
    u32 d[8], a[8], pc, other_sp;       /* other_sp: of the mode it isn't in */
    u32 x, n, z, v, c;                  /* 0 or 1 */
    u32 supervisor, trace, mask, stopped;
    s32 cycles;                         /* left to run */
} M68k;

/* What it is connected to: src/scsp.c, or a test */
u32 m68k_read8(u32 address);
u32 m68k_read16(u32 address);
void m68k_write8(u32 address, u32 value);
void m68k_write16(u32 address, u32 value);
int m68k_interrupt(void);               /* the level that is asked for */

void m68k_reset(M68k *cpu);
void m68k_run(M68k *cpu, int cycles);   /* what it took too much is taken off the next time */
u32 m68k_status(const M68k *cpu);
void m68k_set_status(M68k *cpu, u32 value);

#endif
