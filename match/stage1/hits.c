/* Hits */
#include "stage.h"

extern Object objects[112];
extern Player player;
extern PlayerShot player_shots[48];
extern Shot shots[64];
extern s32 check_ball_cylinder(), check_balls(), slMulFX(), slPopMatrix(), slPushMatrix(), ask_player_shot_blast();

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

void hit_player_objects(void)
{
    s8 object;
    s32 value;
    s16 balls;
    Vector place2;

    slPushMatrix();
    object = next_solid_object[112];
    while (object >= 0) {
        if ((s8)objects[object].hit_by < 0 && (s8)objects[object].hit >= 0) {
            value = 0;
            switch (objects[object].shape) {
            case 0:
                balls = check_balls(&player.position, player.radius, &objects[object].matrix.place, objects[object].radius, &place2);
                if (balls >= 0)
                    value = 1;
                break;
            case 1:
            case 2:
                balls = check_ball_cylinder(&player.position, player.radius, (u16)(objects[object].shape - 1), &objects[object].matrix, &objects[object].radius, &place2);
                if (balls >= 0)
                    value = 1;
                break;
            }
            if (value) {
                if ((s8)player.hit >= 0 && objects[object].damage) {
                    player.hit |= 128;
                    player.energy_change -= objects[object].damage;
                    player.push.x = slMulFX(place2.x, balls * 0x10000);
                    player.push.y = slMulFX(place2.y, balls * 0x10000);
                    player.push.z = slMulFX(place2.z, balls * 0x10000);
                    player.damage_type = objects[object].damage_type;
                }
                if (objects[object].damage)
                    flash_object((u8)object);
                objects[object].hit |= 128;
                objects[object].hit_from.x = place2.x;
                objects[object].hit_from.y = place2.y;
                objects[object].hit_from.z = place2.z;
            }
        }
        object = next_solid_object[object];
    }
    slPopMatrix();
}

void hit_player_shots_objects(void)
{
    s32 object, root2, shot, value, balls, object2;
    Vector place2;

    slPushMatrix();
    object = next_target_object[112];
    while (object >= 0) {
        if (objects[object].hit >= 0) {
            root2 = -1;
            shot = next_striking_shot[48];
            while (shot >= 0) {
                if (player_shots[shot].flags & 1 && player_shots[shot].hits < 0 && player_shots[shot].root != root2) {
                    value = 0;
                    switch (objects[object].shape) {
                    case 0:
                        balls = check_balls(&player_shots[shot].matrix.place, player_shots[shot].radius, &objects[object].matrix.place, objects[object].radius, &place2);
                        if ((s16)balls >= 0)
                            value = 1;
                        break;
                    case 1:
                    case 2:
                        balls = check_ball_cylinder(&player_shots[shot].matrix.place, player_shots[shot].radius, (u16)(objects[object].shape - 1), &objects[object].matrix, &objects[object].radius, &place2);
                        if ((s16)balls >= 0)
                            value = 1;
                        break;
                    }
                    if (value) {
                        player_shots[shot].hit |= -0x8000;
                        root2 = player_shots[shot].root;
                        if (player_shots[shot].damage > 0) {
                            flash_object((u8)object);
                            objects[object].hit_from.x = place2.x;
                            objects[object].hit_from.y = place2.y;
                            objects[object].hit_from.z = place2.z;
                            if (objects[object].flags & 16) {
                                object2 = objects[object].root;
                                while (object2 >= 0) {
                                    objects[object2].hit |= -0x8000;
                                    if (objects[object2].life > 0) {
                                        objects[object2].life -= player_shots[shot].damage;
                                        if (objects[object2].life <= 0) {
                                            objects[object2].hit_by &= 0x7F7F;
                                            objects[object2].life = 0;
                                            player.points += objects[object2].points;
                                            if (player_shots[shot].kind == 5 && !(objects[object2].hit_by & 2048))
                                                ask_player_shot_blast(&objects[object2].matrix.place, player_shots[shot].argument + 1);
                                        }
                                    }
                                    object2 = objects[object2].after;
                                }
                            } else {
                                objects[object].hit |= -0x8000;
                                if (objects[object].life > 0) {
                                    objects[object].life -= player_shots[shot].damage;
                                    if (objects[object].life <= 0) {
                                        objects[object].hit_by &= 0x7F7F;
                                        objects[object].life = 0;
                                        player.points += objects[object].points;
                                        if (player_shots[shot].kind == 5 && !(objects[object].hit_by & 2048))
                                            ask_player_shot_blast(&objects[object].matrix.place, player_shots[shot].argument + 1);
                                    }
                                } else
                                    player_shots[shot].hit |= 1;
                            }
                        }
                    }
                }
                shot = next_striking_shot[shot];
            }
        }
        object = next_target_object[object];
    }
    slPopMatrix();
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

void hit_objects_shots(void)
{
    s8 object, shot;
    s32 value, balls;
    Vector place2;

    slPushMatrix();
    object = next_fragile_object[112];
    while (object >= 0) {
        if (!(objects[object].hit & 0x4000)) {
            shot = next_harmful_shot[64];
            while (shot >= 0) {
                value = 0;
                switch (objects[object].shape) {
                case 0:
                    balls = check_balls(&shots[shot].position, shots[shot].radius, &objects[object].matrix.place, objects[object].radius, &place2);
                    if ((s16)balls >= 0)
                        value = 1;
                    break;
                case 1:
                case 2:
                    balls = check_ball_cylinder(&shots[shot].position, shots[shot].radius, (u16)(objects[object].shape - 1), &objects[object].matrix, &objects[object].radius, &place2);
                    if ((s16)balls >= 0)
                        value = 1;
                    break;
                }
                if (value) {
                    objects[object].hit |= 0x4000;
                    shots[shot].hit |= 0x4000;
                    flash_object((u8)object);
                    objects[object].hit_from.x = place2.x;
                    objects[object].hit_from.y = place2.y;
                    objects[object].hit_from.z = place2.z;
                    if (objects[object].life > 0) {
                        objects[object].life -= shots[shot].damage;
                        if (objects[object].life <= 0) {
                            objects[object].hit_by &= 0x3F7F;
                            objects[object].life = 0;
                        }
                    } else
                        shots[shot].hit |= 1;
                }
                shot = next_harmful_shot[shot];
            }
        }
        object = next_fragile_object[object];
    }
    slPopMatrix();
}

void hit_task(void)
{
    hit_player_shots();
    hit_player_objects();
    hit_player_shots_objects();
    hit_shots_shots();
    hit_objects_shots();
}
