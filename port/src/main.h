/* The window, the player's settings and the picture */
#ifndef MAIN_H
#define MAIN_H

#include <SDL3/SDL.h>
#include "port.h"

typedef struct {
    int shape;                      /* of a stage's picture: 4:3, 16:10, 16:9, 21:9, 32:9, the window's */
    int panels_out;                 /* the panels are at its sides */
    int resolution;                 /* 0: the window's, 1: the Saturn's, then more and more lines */
    int auto_resolution;            /* pace.c: fewer lines when the card is too slow, but as many as the window has */
    int fov;                        /* degrees across a 4:3 picture; the game's are 60 */
    int sampling;                   /* 1 to 4: so many dots across and down for one of those */
    int smooth_motion;              /* as many pictures as the monitor shows */
    int far_view;                   /* 0 to 2: so many times farther */
    int far_objects;                /* the same, for what stands around */
    int vsync;                      /* 0: a picture is shown when it is ready, see render_waits() */
    int full_screen;
    int full_speed;                 /* a phone's card may be asked not to save power: phone_full_speed() */
    int show_fps;                   /* pictures shown in a second, in a corner */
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
    int touch, touch_size, touch_opacity;           /* touch.c: automatic, always, off; 0 to 3; 1 to 10 */
    int touch_steering;             /* 0: drawing a finger over the screen does nothing, 1 to 10: how far it turns */
    int touch_stick;                /* 0: it is where the thumb comes down, 1: always at its place */
    int touch_swapped;              /* the stick is at the right */
    int touch_moved[9][2];          /* where the player put the buttons and the stick: thousandths of the height from their places */
    int rumble;                     /* 0 to 2: off, light, strong */
    int right_stick;                /* nothing, L and R, or the right one of Sega's Twin-Stick */
    int control_style;              /* 0: the game's own layouts, 1: as in newer games, see input.c */
    int smooth_films;
    int film_motion;                /* between.c: 60 a second, 30 */
    int swap_sticks;                /* 0 to 2: never, as the plane, always: each does what the other did */
    int invert_left, invert_right;  /* the same: up is down */
    int mouse, mouse_speed, invert_mouse;           /* it steers; 1 to 10 */
    int energy_stays, time_stays, weapon_stays, strong_shots, all_stages;   /* cheats.c */
    int weapon;                     /* 0: what the player finds; 1 to 3 */
    int performance_log;            /* perf.c */
    int window_width, window_height;                /* 0: not set yet */
} Settings;
extern Settings settings;
extern const Settings as_on_the_saturn, modern;

const char *save_folder(void);      /* with a / at its end */

/* menu.c */
void settings_text(char *text, size_t size);    /* as in settings.txt */
void settings_read(void);
void settings_write(void);
void settings_write_window(void);     /* only its size and full screen: the rest may be from the command line */
void settings_all(const Settings *s);
void settings_given(void);
int settings_option(const char *name, const char *value);       /* --NAME VALUE; how many of both were used, 0: no such name */
void settings_help(void);
void settings_set(const char *text);  /* lines of NAME VALUE */
int menu_event(const SDL_Event *e); /* 1: it was for the menu */
int menu_shown(void);
int menu_shows_touch(void);         /* 1: the controls on the screen are to be seen beside it, 2: the player moves them */
int menu_restarts(void);            /* 1, once: the player wants the game to start again */
int menu_quits(void);               /* the same: to leave it */
void menu_open(int by_finger);
void menu_after_state(void);              /* after a save state was made, or one couldn't be loaded: says so */
void menu_place(float x, float y, float size);      /* where its picture is in the window, and how large a dot of it */
SDL_Surface *menu_picture(void);    /* 320 by 240 */
SDL_Surface *menu_fps(int count);  /* the same, clear but for the number */
SDL_Surface *menu_loading(float done);      /* the same; done: 0 to 1 */

/* main.c */
void events(void);
void log_line(const char *format, ...);     /* to log.txt beside the settings */
void crash_begin(void);                    /* from now on a crash is told there */

/* perf.c. All times are from SDL_GetTicksNS() */
enum { TIME_GAME, TIME_FAR, TIME_MOTION, TIME_SOUND, TIME_PICTURE, TIME_WAIT, TIME_HAND, TIME_CARD, TIMES };
int perf_on(void);
void perf_add(int what, Uint64 from);           /* from then until now */
void perf_picture(int width, int height);
void perf_card(float ms);           /* the card drew a picture in so long */
void perf_frame(int blanks);
void perf_pause(void);

/* pace.c */
void pace_begin(SDL_GPUDevice *device);
void pace_end(void);
void pace_work(Uint64 from, SDL_GPUFence *drawn, SDL_GPUFence *shown);
void pace_chip(float ms);
int pace_turns(Uint64 refresh);
float pace_ease(void);
int pace_stage(void);
void pace_size(float by);
void pace_forget(void);
void pace_rest(int menu);

/* render.c */
float render_least(void);           /* how far the lines can go down: 1: not at all */
int render_waits(void);             /* for the monitor, before the next picture is drawn */
void render_stay(void);             /* the last picture for another turn of the monitor */
int render_start(void);             /* the graphics card; 0: there is none with Vulkan */
int render_init(SDL_Window *window, int width, int height);      /* the size without a window */
void render_frame(float part);      /* part: how far from the frame before to this one, 0 to 1 */
void render_again(int on);
void render_new(void);              /* the game made its next frame */
int render_save(const char *path);
void render_end(void);
float picture_shape(void);          /* width / height that a stage's picture has */
#endif
