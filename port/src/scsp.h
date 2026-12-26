/* The Saturn's sound chip, and the 68000 beside it that runs the driver */
#ifndef SCSP_H
#define SCSP_H

#include "memory.h"

#define SOUND_RAM 0x05A00000u
enum { SCSP_RATE = 44100 };

void scsp_reset(void);
void scsp_power(int on);                                /* starts the driver from the beginning, or stops it */
/* the next samples, left and right in turn; cd: the CD's, or 0 */
void scsp_run(s16 *out, int samples, const s16 *cd);
int scsp_fine(int on);                                  /* between samples a curve, not a line; 1: it was otherwise */
float scsp_level(void);                                 /* 0 to 1: the volume of all */
int scsp_playing(void);                                 /* how many voices sound, for tests */

/* Another chip, as this one is now. The calls above are then for the one in use; 0: the first again */
typedef struct Chip Chip;
Chip *scsp_copy(void);
void scsp_restore(Chip *to, const Chip *from);
void scsp_use(Chip *c, u32 its_ram);

#endif
