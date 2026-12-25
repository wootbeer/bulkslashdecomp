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
    s16 v69;
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[5] = "GAME";
    s8 local20[5] = "OVER";

    message_frames = 16;
    message_wait = 64;
    local.f0 = 7;
    local.f2 = 11;
    local.f4 = 12;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 12);
    fly_in_text(*(Block12 *)&local, 3, 5, 0);
    local.f0 = 20;
    local.f2 = 11;
    local.f4 = 12;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local20, message_characters, 12);
    fly_in_text(*(Block12 *)&local, 2, 5, 0);
    v69 = local.f6;
    fill_text(text_locate(0, (u8)local.f2), v69, 40, 0);
}



