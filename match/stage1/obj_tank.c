/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern s32 angles_to_vector();
extern s32 check_far();
extern s32 check_road();
extern s32 choose_road();
extern s32 distance();
extern s32 explode_object();
extern s32 free_object_parts();
extern s32 get_angles_to_player();
extern s32 rotate_matrix();
extern s32 scatter_object();
extern void shoot_if_seen();
extern s32 slCalcPoint();
extern void slLoadTranslate();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();
extern s32 turn_angle();
extern u16 strength;
void obj_tank(s8 number)
{
    s8 gun;
    s32 way;
    s32 turn;
    s16 angles[2];
    Vector place;
    s16 unused[2];

    gun = objects[number].after;
    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8160;
        objects[number].hit_by |= 0x8080;
        objects[number].shape = 0;
        objects[number].radius = 24;
        objects[number].turn_order = 2;
        objects[number].position.y -= 0x150000;
        objects[number].model = 38;
        objects[number].points = 30;
        objects[number].life = 128;
        objects[number].work[1] = 0;
        objects[number].work[2] = 0;
        objects[number].work[9] = 0;
        if (!objects[number].argument)
            angles_to_vector(objects[number].angle.y, 0, 0x80000, &objects[number].speed);
        else
            objects[number].step = -1;
        objects[number].work[29] = 0;
        objects[number].work[30] = objects[number].position.x >> 16;
        objects[number].work[31] = objects[number].position.z >> 16;
        objects[gun].flags |= 64;
        objects[gun].matrix_flags |= 128;
        objects[gun].turn_order = 2;
        objects[gun].model = 39;
        objects[gun].position.x = -0x70000;
        objects[gun].position.y = -0xC0000;
        objects[gun].position.z = 0;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        switch (objects[number].step) {
        case 0:
            way = -1;
            objects[number].position.x += objects[number].speed.x;
            objects[number].position.z += objects[number].speed.z;
            if (!check_road(&objects[number].position)) {
                objects[number].position.x -= objects[number].speed.x;
                objects[number].position.z -= objects[number].speed.z;
                way = choose_road(number, -1);
            } else if (!objects[number].work[2]) {
                way = choose_road(number, 0);
            } else
                objects[number].work[2]--;
            if (way >= 0 && way != (u16)objects[number].angle.y >> 14) {
                objects[number].work[1] = way << 14;
                objects[number].step = 1;
            }
            place.x = objects[number].work[30] * 0x10000;
            place.y = objects[number].position.y;
            place.z = objects[number].work[31] * 0x10000;
            if (!objects[number].work[29]) {
                if (distance(&objects[number].position, &place) > 0x3000000)
                    objects[number].work[29] = 1;
            } else if (distance(&objects[number].position, &place) <= 0x3FFFFF)
                objects[number].work[29] = 0;
            break;
        case 1:
            turn = objects[number].angle.y;
            if (turn != objects[number].work[1])
                objects[number].angle.y = turn_angle(turn, objects[number].work[1], 512);
            else {
                objects[number].step = 0;
                objects[number].work[2] = 16;
                angles_to_vector(objects[number].angle.y, 0, 0x80000, &objects[number].speed);
            }
            break;
        }
        if (!objects[number].work[9]) {
            if (!(objects[number].age & 3)) {
                get_angles_to_player(&objects[number].position, angles);
                objects[number].work[12] = angles[0];
            }
            objects[gun].angle.y = turn_angle(objects[gun].angle.y, objects[number].work[12], 512);
        } else {
            objects[gun].offset.x = -(objects[number].work[9]-- * 0x10000);
        }
        if (slRandom() < (strength >> 3) + 0x1000 && !(objects[number].age & 7)) {
            slPushUnitMatrix();
            slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
            rotate_matrix(2, &objects[gun].angle);
            slCalcPoint(0x440000, -0xE0000, 0, &place);
            shoot_if_seen(number, 5, &place, -0x8000, objects[gun].angle.y, objects[gun].angle.z);
            slPopMatrix();
            objects[number].work[9] = 8;
        }
        if (!objects[number].life) {
            objects[number].number = 0;
            objects[number].argument = 0;
            objects[number].after = -1;
            explode_object(number);
            objects[gun].argument = 0x2000;
            scatter_object(gun);
        }
    }
}







