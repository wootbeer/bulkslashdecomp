/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_left(void)
{
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[5] = "LEFT";

    message_frames = 4;
    message_wait = 12;
    local.f0 = 14;
    local.f2 = 11;
    local.f4 = 12;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 12);
    fly_in_text(*(Block12 *)&local, 4, 4, 0);
}



