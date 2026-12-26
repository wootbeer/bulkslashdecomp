/* by itself: its declarations differ from the others' */
#include "stage.h"

extern s8 continue_count_low;
extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fill_text();
extern s32 fly_in_text();
extern s32 text_locate();

void draw_continue_count(void)
{
    s16 width, height;
    Box box;
    s8 digits[4];

    digits[0] = continue_count_low + 48;
    digits[1] = 0;
    message_frames = 8;
    message_wait = -1;
    box.x = 30;
    box.y = 11;
    box.width = 3;
    box.height = 3;
    box.text = message_characters;
    draw_letters(digits, message_characters, 3);
    fly_in_text(box, 5, 0, 0);
    width = box.width;
    height = box.height;
    fill_text(text_locate((u8)box.x, (u8)box.y), height, width, 0);
}
