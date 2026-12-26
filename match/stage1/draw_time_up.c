/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_time_up(void)
{
    Box box;
    s8 first[5] = "TIME";
    s8 second[3] = "UP";

    message_frames = 16;
    message_wait = 32;
    box.x = 9;
    box.y = 11;
    box.width = 12;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 12);
    fly_in_text(box, 5, 5, 2);
    box.x = 23;
    box.y = 11;
    box.width = 6;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, 6);
    fly_in_text(box, 5, 5, 2);
}
