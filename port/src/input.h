/* The player's keys, mouse buttons and pad, and which button of the Saturn's pad each of them is */
#ifndef INPUT_H
#define INPUT_H

#include <stdio.h>
#include <SDL3/SDL.h>
#include "port.h"

enum { BUTTONS = 13, SLOTS = 3, PAD_SLOT = 2 };     /* for each button two keys or mouse buttons, and one of the pad */
extern const char *const button_names[BUTTONS], *const button_keys[BUTTONS], *const button_helps[BUTTONS];
extern int bound[BUTTONS][SLOTS];                   /* what input_code gives; 0: nothing */

void input_defaults(void);
void input_event(const SDL_Event *e);               /* pads that come and go, the mouse's wheel */
u16 input_buttons(void);                            /* 1 is pressed */
int input_code(const SDL_Event *e, int *pad);       /* what was pressed, or 0; pad: 1 if on a pad */
void input_bind(int button, int slot, int code);    /* and takes it from the button that had it */
const char *input_name(int code);                   /* 8 letters at most */
int input_pad(void);                                /* is there one? */
void input_close(void);

/* rumble.c */
void rumble(float low, float high, int milliseconds);
void rumble_effect(u32 id, u32 place);              /* the game asked for this sound */
void rumble_frame(void);
void input_rumble(float low, float high, int milliseconds);     /* in input.c: the motors, 0 to 1 */

#endif
