/* Where a sound comes from: see room.c */
#ifndef ROOM_H
#define ROOM_H

#include "memory.h"

/* What is mixed has always these eight, in SDL's order */
enum { FL, FR, FC, LFE, BL, BR, SL, SR, CHANNELS };

typedef struct { float later, b0, b1, dull; } Ear;
typedef struct { int begun; Ear is[2], want[2]; float x[2], y[2], low[2]; } Ears;

void room_system(int channels);                         /* how many the system has */
int room_channels(void);                                /* how many to play: 2, 6 or 8 */
int room_around(void);
int room_headphones(void);
void room_speakers(const float from[3], float volume, float to[CHANNELS]);
void room_ears(Ears *e, const float from[3], float volume);
void room_ears_mix(Ears *e, const s16 *samples, int count, int at, float *to, int n);
int room_echoes(void);
void room_echo(const float *from, float *to, int n);
void room_bass(float *bus, int n);

#endif
