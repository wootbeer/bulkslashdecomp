/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle();
extern s32 slRandom();
extern s32 new_shots_fan();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern s32 explode_object();
extern s32 distance();
extern s32 collide_with_map();
extern s32 check_far();
extern s32 angles_to_vector();
extern s32 angles_between();
extern Player player;
extern Object objects[112];
extern u32 slSquart();
void obj_hover_gunner(s8 number)
{
    Vector home;
    ANGLE angles[2];
    s32 speed, dx, dz;
    Vector *way;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8140;
        objects[number].hit_by |= 0x8080;
        objects[number].position.y -= 0x100000;
        objects[number].shape = 0;
        objects[number].radius = 24;
        objects[number].turn_order = 7;
        objects[number].model = 53;
        objects[number].points = 10;
        objects[number].life = 16;
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
        objects[number].work[1] = (slRandom() & 15) + 32;
        objects[number].work[2] = 0;
        objects[number].work[3] = 0;
        objects[number].work[4] = 0;
        objects[number].work[6] = 0;
        objects[number].work[28] = 0;
        objects[number].work[29] = objects[number].position.x >> 16;
        objects[number].work[30] = objects[number].position.y >> 16;
        objects[number].work[31] = objects[number].position.z >> 16;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        if (!objects[number].step) {
            speed = objects[number].work[2] << 15;
            way = &objects[number].speed;
            angles_to_vector(objects[number].angle.y, 0, speed, way);
            collide_with_map(&objects[number].position, way, 64, 24);
            objects[number].position.x += objects[number].speed.x;
            objects[number].position.y += objects[number].speed.y;
            objects[number].position.z += objects[number].speed.z;
            dx = slSquart((objects[number].speed.x >> 16) * (objects[number].speed.x >> 16) + (objects[number].speed.z >> 16) * (objects[number].speed.z >> 16));
            if (speed && (u32)dx < (speed >> 1) >> 16 && objects[number].angle.y == objects[number].work[3])
                objects[number].work[3] = slRandom();
            if (!objects[number].work[8]) {
                if (!objects[number].work[9]) {
                    dx = objects[number].position.x - player.position.x;
                    if (dx < 0)
                        dx = -dx;
                    if (dx <= 0x1FFFFFF) {
                        dz = objects[number].position.z - player.position.z;
                        if (dz < 0)
                            dz = -dz;
                        if (dz <= 0x1FFFFFF)
                            objects[number].work[8] = 3;
                    }
                } else
                    objects[number].work[9]--;
            }
            home.x = objects[number].work[29] * 0x10000;
            home.y = objects[number].position.y;
            home.z = objects[number].work[31] * 0x10000;
            if (objects[number].work[1]) {
                if (!--objects[number].work[1]) {
                    if (!objects[number].work[28])
                        get_angles_to_player(&objects[number].position, angles);
                    else
                        angles_between(&objects[number].position, &home, angles);
                    objects[number].work[3] = angles[0];
                }
            } else
                objects[number].work[1] = (slRandom() & 31) + 64;
            angles[0] = turn_angle(objects[number].angle.y, objects[number].work[3], 1024);
            if (objects[number].angle.y != angles[0]) {
                objects[number].angle.y = angles[0];
                if (objects[number].work[2] > 0)
                    objects[number].work[2]--;
            } else if (objects[number].work[2] <= 23)
                objects[number].work[2] += 2;
            if (!objects[number].work[28]) {
                if (distance(&objects[number].position, &home) > 0x3000000)
                    objects[number].work[28] = 1;
            } else if (distance(&objects[number].position, &home) <= 0x3FFFFF)
                objects[number].work[28] = 0;
            if (objects[number].work[8] && !(objects[number].age & 15)) {
                new_shots_fan(0, &objects[number].position, 0x8018, objects[number].angle.y, 0, 3);
                objects[number].work[8]--;
                objects[number].work[9] = 64;
            }
        } else {
            objects[number].position.y += objects[number].speed.y;
            if (objects[number].speed.y < 0x80000)
                objects[number].speed.y += 0x8000;
            if (objects[number].position.y > -0x100000) {
                objects[number].work[0] = objects[number].angle.y;
                objects[number].work[1] = 0;
                objects[number].work[2] = 8;
                objects[number].number = 0;
                objects[number].argument = 9;
                explode_object(number);
            }
        }
        if (!objects[number].life && objects[number].step >= 0)
            objects[number].step = -1;
    }
}




