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
float scsp_level(void);                                 /* 0 to 1: the volume of all */
int scsp_playing(void);                                 /* how many voices sound, for tests */

#endif
