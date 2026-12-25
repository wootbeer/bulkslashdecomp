/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_target_destroyed(void)
{
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[7] = "TARGET";
    s8 local20[10] = "DESTROYED";

    message_frames = 8;
    message_wait = 12;
    local.f0 = 11;
    local.f2 = 9;
    local.f4 = 18;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 18);
    fly_in_text(*(Block12 *)&local, 3, 1, 0);
    local.f0 = 6;
    local.f2 = 13;
    local.f4 = 27;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local20, message_characters, 27);
    fly_in_text(*(Block12 *)&local, 2, 0, 0);
}






void draw_target_cleared(void)
{
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[7] = "TARGET";
    s8 local20[8] = "CLEARED";

    message_frames = 8;
    message_wait = 12;
    local.f0 = 11;
    local.f2 = 9;
    local.f4 = 18;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 18);
    fly_in_text(*(Block12 *)&local, 3, 1, 0);
    local.f0 = 9;
    local.f2 = 13;
    local.f4 = 21;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local20, message_characters, 21);
    fly_in_text(*(Block12 *)&local, 2, 0, 0);
}
