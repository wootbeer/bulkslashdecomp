/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fill_text();
extern s32 fly_in_text();
extern s32 text_locate();

void draw_game_over(void)
{
    s16 height;
    Box box;
    s8 first[5] = "GAME";
    s8 second[5] = "OVER";

    message_frames = 16;
    message_wait = 64;
    box.x = 7;
    box.y = 11;
    box.width = 12;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 12);
    fly_in_text(box, 3, 5, 0);
    box.x = 20;
    box.y = 11;
    box.width = 12;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, 12);
    fly_in_text(box, 2, 5, 0);
    height = box.height;
    fill_text(text_locate(0, (u8)box.y), height, 40, 0);
}
