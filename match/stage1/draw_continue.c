/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_continue(void)
{
    Box box;
    s8 first[9] = "CONTINUE";

    message_frames = 16;
    message_wait = -1;
    box.x = 5;
    box.y = 11;
    box.width = 24;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 24);
    fly_in_text(box, 5, 0, 1);
}
