/* The English patch 1.001: the same game, but for its texts, voices and films, and a fourth layout of the buttons */
#ifndef ENGLISH_H
#define ENGLISH_H

#include "memory.h"

extern int english;             /* 1: that disc is in */
void english_look(void);        /* which one is it? Once 1ST.BIN is in memory */
u32 radar_buttons(void);        /* those that show the map */

/* in place of the original's */
u32 english_set_buttons(u32 layout);
u32 english_part_pad_cursor(u32 number);
u32 english_draw_pad_menu(void);
u32 english_pad_menu_step(void);

#endif
