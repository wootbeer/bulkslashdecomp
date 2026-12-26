/* What the port's own files share */
#ifndef PORT_H
#define PORT_H

#include <stdio.h>
#include "memory.h"
#include "game.h"
#include "sh2.h"

#if defined(__GNUC__)
#define PRINTF_LIKE __attribute__((format(printf, 1, 2)))
#else
#define PRINTF_LIKE
#endif

/* addresses that stand for routines the game calls through the BIOS's tables */
#define HOST_CALLS 0x07B00000u
enum { HOST_NOTHING, HOST_EXIT, HOST_BUP_INIT };    /* the other backup routines follow, in the table's order */

/* base.c */
void memory_init(void);
void set_overlay(const char *file);
extern const Program *overlay;

/* main.c */
void fail(const char *format, ...) PRINTF_LIKE;
void frame_shown(int blanks);                       /* waits until it is time for the next picture */
void wait_blank(void);                              /* lets a 60th of a second go by with nothing new shown */
void quit_game(void);
u32 host_call(u32 which, u32 a, u32 b, u32 c, u32 d);
u16 pad_buttons(void);                              /* as the Saturn's: 0 is pressed */

/* disc.c */
int disc_open(const char *path, char *why, int size);
int disc_read(u32 sector, void *to);                /* the 2048 bytes of a sector */
int disc_read_raw(u32 sector, void *to);            /* all 2352; 0 if the image hasn't them */
typedef struct {
    char name[16];
    u32 first, size;
} DiscFile;
extern DiscFile disc_files[];
extern int disc_file_count;

/* sgl.c: SGL's variables, from 060FFC00 on */
#define SGL 0x060FFC00u
#define VDP2_REGISTERS 0x060FFCC0u                  /* SGL's copy of them */
void sgl_drain(void);

/* A sprite or polygon to draw: VDP1's command, but with exact corners */
typedef struct {
    float x[4], y[4], w[4];                         /* on the screen, times w */
    float front;                                    /* what is nearer than this (in w) isn't drawn */
    u16 control, mode, color, picture, size, gouraud;
    u8 window;
    u32 depth, group, number;                       /* what they are sorted by */
} Quad;
typedef struct {
    s16 left, top, right, bottom;
} Window;
extern Quad *quads;                                 /* in the order to draw them in */
extern int quad_count;
extern Window windows[2];
extern int screen_width, screen_height;             /* in VDP1's dots */

/* gfs.c */
int file_read(int id, u32 offset, void *to, u32 size);      /* any bytes of a file */

/* movie.c */
void movie_sound(s16 *to, int samples);             /* adds a film's sound */

/* sound.c */
int sound_open(void);
int sound_record(const char *path);
void sound_close(void);
void sound_frame(int blanks);                       /* the sound that goes with a picture */
void music_play(u32 sector, u32 count);             /* CD audio */
void music_stop(void);

/* backup.c */
u32 backup_call(u32 which, u32 a, u32 b, u32 c, u32 d);

#endif
