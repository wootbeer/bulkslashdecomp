/* The window, the player's settings and the picture */
#ifndef MAIN_H
#define MAIN_H

#include <SDL3/SDL.h>
#include "port.h"

typedef struct {
    int smooth_mesh;                /* half transparent where VDP1 draws every second dot */
    int smooth_textures;
    const char *shot;               /* a picture of the last frame is written here */
    int scale;                      /* of a picture without a window */
} Settings;
extern Settings settings;

const char *save_folder(void);      /* with a / at its end */

/* render.c */
int render_init(SDL_Window *window);
void render_frame(void);
int render_save(const char *path);
void render_end(void);

#endif
