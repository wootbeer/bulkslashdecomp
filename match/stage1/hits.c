/* Hits */
#include "stage.h"

extern Object objects[112];
extern Player player;
extern Shot shots[64];
extern PlayerShot player_shots[48];
extern s32 check_balls(), slMulFX();
extern void hit_objects_shots(), hit_player_objects(), hit_player_shots_objects();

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

void hit_player_shots(void)
{
    s8 shot;
    s16 balls;
    s32 value;
    Vector place;

    shot = next_harmful_shot[64];
    while (shot >= 0) {
        if ((s8)shots[shot].hit >= 0) {
            balls = check_balls(&player.position, player.radius, &shots[shot].position, (u16)shots[shot].radius, &place);
            if (balls >= 0) {
                if (player.hit >= 0) {
                    player.energy_change -= shots[shot].damage;
                    value = balls * 0x10000;
                    player.push.x = slMulFX(place.x, value);
                    player.push.y = slMulFX(place.y, value);
                    player.push.z = slMulFX(place.z, value);
                    player.damage_type = (u8)shots[shot].damage_type;
                }
                player.hit |= -0x8000;
                shots[shot].hit |= 128;
            }
        }
        shot = next_harmful_shot[shot];
    }
}

void hit_shots_shots(void)
{
    u8 values[12];
    s8 shot, shot2;

    shot = next_target_shot[64];
    while (shot >= 0) {
        if (shots[shot].hit >= 0) {
            shot2 = next_striking_shot[48];
            while (shot2 >= 0) {
                if (!(player_shots[shot2].hit & 1) && (s16)check_balls(&player_shots[shot2].matrix.place, player_shots[shot2].radius, &shots[shot].position, (u16)shots[shot].radius, values) >= 0) {
                    if (player_shots[shot2].damage > 0)
                        shots[shot].hit |= -0x8000;
                    player_shots[shot2].hit |= -0x8000;
                }
                shot2 = next_striking_shot[shot2];
            }
        }
        shot = next_target_shot[shot];
    }
}

void hit_task(void)
{
    hit_player_shots();
    hit_player_objects();
    hit_player_shots_objects();
    hit_shots_shots();
    hit_objects_shots();
}
