/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_mission_complete(void)
{
    struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } local;
    s8 local12[8] = "MISSION";
    s8 local20[9] = "COMPLETE";

    message_frames = 16;
    message_wait = 32;
    local.f0 = 10;
    local.f2 = 9;
    local.f4 = 21;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local12, message_characters, 21);
    fly_in_text(*(Block12 *)&local, 5, 5, 1);
    local.f0 = 8;
    local.f2 = 13;
    local.f4 = 24;
    local.f6 = 3;
    local.f8 = message_characters;
    draw_letters(local20, message_characters, 24);
    fly_in_text(*(Block12 *)&local, 5, 5, 1);
}




extern s8 data_06042C5C[];
extern s16 message_frames, message_wait;
void draw_mission_failure(void)
{
    Box box;
    s8 first[8] = "MISSION";
    s8 second[8] = "FAILURE";

    message_frames = 16;
    message_wait = 32;
    box.x = 10;
    box.y = 9;
    box.width = 21;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, box.width);
    fly_in_text(box, 5, 5, 2);
    box.x = 10;
    box.y = 13;
    box.width = 21;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, box.width);
    fly_in_text(box, 5, 5, 2);
}
