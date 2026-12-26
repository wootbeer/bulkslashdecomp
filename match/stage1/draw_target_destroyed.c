/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_target_destroyed(void)
{
    Box box;
    s8 first[7] = "TARGET";
    s8 second[10] = "DESTROYED";

    message_frames = 8;
    message_wait = 12;
    box.x = 11;
    box.y = 9;
    box.width = 18;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 18);
    fly_in_text(box, 3, 1, 0);
    box.x = 6;
    box.y = 13;
    box.width = 27;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, 27);
    fly_in_text(box, 2, 0, 0);
}






void draw_target_cleared(void)
{
    Box box;
    s8 first[7] = "TARGET";
    s8 second[8] = "CLEARED";

    message_frames = 8;
    message_wait = 12;
    box.x = 11;
    box.y = 9;
    box.width = 18;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 18);
    fly_in_text(box, 3, 1, 0);
    box.x = 9;
    box.y = 13;
    box.width = 21;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, 21);
    fly_in_text(box, 2, 0, 0);
}
