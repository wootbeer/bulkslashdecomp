/* by itself: its declarations differ from the others' */
#include "stage.h"

extern u8 message_characters[];
extern s16 message_frames;
extern s16 message_wait;
extern void draw_letters();
extern s32 fly_in_text();

void draw_mission_complete(void)
{
    Box box;
    s8 first[8] = "MISSION";
    s8 second[9] = "COMPLETE";

    message_frames = 16;
    message_wait = 32;
    box.x = 10;
    box.y = 9;
    box.width = 21;
    box.height = 3;
    box.text = message_characters;
    draw_letters(first, message_characters, 21);
    fly_in_text(box, 5, 5, 1);
    box.x = 8;
    box.y = 13;
    box.width = 24;
    box.height = 3;
    box.text = message_characters;
    draw_letters(second, message_characters, 24);
    fly_in_text(box, 5, 5, 1);
}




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
