/* The window, the player's settings and the picture */
#ifndef MAIN_H
#define MAIN_H

#include <SDL3/SDL.h>
#include "port.h"

typedef struct {
    int shape;                      /* of a stage's picture: 4:3, 16:10, 16:9, 21:9, 32:9, the window's */
    int panels_out;                 /* the panels are at its sides */
    int resolution;                 /* 0: the window's, 1: the Saturn's, then more and more lines */
    int sampling;                   /* 1 to 4: so many dots across and down for one of those */
    int smooth_motion;              /* as many pictures as the monitor shows */
    int far_view;                   /* 0 to 2: so many times farther */
    int full_screen;
    int smooth_textures;
    int smooth_mesh;                /* half transparent where VDP1 draws every second dot */
    int tv_colors;                  /* darker in the middle, as a TV of that time */
    int brightness, contrast, gamma, saturation;    /* -5 to 5 */
    int scan_lines;                 /* 0 to 3 */
    int glow, explosion_light, corners;             /* 0 to 2 each: off, light, strong */
    int water, floors, motion_blur; /* the same */
    int sharper;                    /* the same */
    int calm_ground;                /* many of its dots for one where it is far away */
    int volume, music_volume, effects_volume, voice_volume;     /* 0 to 10 */
    int more_effects;               /* all sound effects that the game asks for, not only two */
    int speakers;                   /* stereo, as the system has it, headphones, 5.1, 7.1 */
    int echo, bass;                 /* 0 to 2 each: off, light, strong */
    int clear;                      /* finer steps between samples than the chip has */
    int night;                      /* quiet things louder, loud ones quieter */
    int rumble;                     /* 0 to 2: off, light, strong */
    int right_stick;                /* nothing, L and R, or the right one of Sega's Twin-Stick */
    int window_width, window_height;                /* 0: not set yet */
} Settings;
extern Settings settings;
extern const Settings as_on_the_saturn, modern;

const char *save_folder(void);      /* with a / at its end */

/* menu.c */
void settings_read(void);
void settings_write(void);
void settings_write_window(void);     /* only its size and full screen: the rest may be from the command line */
int settings_option(const char *name, const char *value);       /* --NAME VALUE; how many of both were used, 0: no such name */
void settings_help(void);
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
