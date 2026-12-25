/* Hits */
#include "stage.h"

extern Object objects[112];
extern void hit_objects_shots(), hit_player_objects(), hit_player_shots(), hit_player_shots_objects(), hit_shots_shots();

void flash_object(u8 number)
{
    s16 *objects_now;
    s32 value;

    if (objects[number].flags & 32) {
        number = objects[number].root;
        while (number != 255) {
            if (objects[number].flags & 64) {
                objects_now = (u8 *)objects + (value = number * 240);
                objects_now[1] |= 1;
            }
            number = objects[number].after;
        }
    } else if (objects[number].flags & 64 && objects[number].life > 0)
        objects[number].hit = objects[number].hit | 1;
}

void hit_task(void)
{
    hit_player_shots();
    hit_player_objects();
    hit_player_shots_objects();
    hit_shots_shots();
    hit_objects_shots();
}
