/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_time_up(void)
{
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[5] = "TIME";
    s8 local20[3] = "UP";

    message_frames = 16;
    message_wait = 32;
    local.f0 = 9;
    local.f2 = 11;
    local.f4 = 12;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 12);
    fly_in_text(*(Block12 *)&local, 5, 5, 2);
    local.f0 = 23;
    local.f2 = 11;
    local.f4 = 6;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local20, message_characters, 6);
    fly_in_text(*(Block12 *)&local, 5, 5, 2);
}



