/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_left(void)
{
    Box box;
    s8 first[5] = "LEFT";

    message_frames = 4;
    message_wait = 12;
    box.x = 14;
    box.y = 11;
    box.width = 12;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 12);
    fly_in_text(box, 4, 4, 0);
}
