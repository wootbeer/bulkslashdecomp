/* The window, the player's settings and the picture */
#ifndef MAIN_H
#define MAIN_H

#include <SDL3/SDL.h>
#include "port.h"

typedef struct {
    int wide;                       /* stages fill a wide window */
    int panels_out;                 /* and their panels are at its sides */
    int smooth_motion;              /* as many pictures as the monitor shows */
    int sampling;                   /* 1 to 4: so many dots across and down for one of the window's */
    int smooth_textures;
    int smooth_mesh;                /* half transparent where VDP1 draws every second dot */
    int far_view;                   /* 0 to 2: so many times farther */
    int volume;                     /* 0 to 10 */
    int full_screen;
} Settings;
extern Settings settings;
extern const Settings as_on_the_saturn, modern;

const char *save_folder(void);      /* with a / at its end */

/* menu.c */
void settings_read(void);
void settings_write(void);
void settings_set(const char *text);  /* lines of NAME VALUE */
int menu_event(const SDL_Event *e); /* 1: it was for the menu */
int menu_shown(void);
void menu_open(void);
SDL_Surface *menu_picture(void);    /* 320 by 240 */

/* render.c */
int render_init(SDL_Window *window, int width, int height);      /* the size without a window */
void render_frame(float part);      /* part: how far from the frame before to this one, 0 to 1 */
void render_new(void);              /* the game made its next frame */
int render_save(const char *path);
void render_end(void);
float picture_shape(void);          /* width / height that a stage's picture has */

#endif
