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
    s16 v25, v26;
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[4];

    local12[0] = continue_count_low + 48;
    local12[1] = 0;
    message_frames = 8;
    message_wait = -1;
    local.f0 = 30;
    local.f2 = 11;
    local.f4 = 3;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 3);
    fly_in_text(*(Block12 *)&local, 5, 0, 0);
    v25 = local.f4;
    v26 = local.f6;
    fill_text(text_locate((u8)local.f0, (u8)local.f2), v26, v25, 0);
}



