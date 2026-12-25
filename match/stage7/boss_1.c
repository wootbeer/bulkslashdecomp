/* Boss 1 */
#include "stage.h"

typedef struct { s16 f0; } Of_strength;
extern Object objects[112];
extern u8 WORK_RAM_LOW[];
extern u16 strength;
extern Player player;
extern s32 scatter_object(), remove_object_part(), angles_to_vector(), check_map(), direction_to_angles(), get_angles_to_player(), new_shot();
extern s32 slRandom(), stop_at_walls(), turn_angle(), slPushMatrix(), slPopMatrix(), slCalcPoint();
extern void add_to_vector(), slLoadMatrix();

s32 boss_7_check_part(object, part)
    s32 object;
    s32 part;
{
    if (part < 0 || objects[part].life > 0)
        return part;
    objects[part].argument = 0;
    part = remove_object_part(object, objects[part].index);
    scatter_object(part);
    return -1;
}

s32 boss_7_1_arm_task(s32 object, s32 arm)
{
    s32 gun;

    if (arm >= 0) {
        gun = objects[arm].work[0];
        arm = boss_7_check_part(object, arm);
        if (arm >= 0) {
            if (objects[object].work[30] && gun >= 0)
                objects[gun].work[1] = objects[object].work[30] - 1;
        } else if (gun >= 0)
            objects[gun].life = 0;
    }
    return arm;
}

void obj_boss_drone(u8 object)
{
    Vector unused;
    s16 kind;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -0x7F80;
        objects[object].radius = 24;
        objects[object].life = 32;
        objects[object].points = 1;
        objects[object].turn_order = 13;
        objects[object].model = 58;
        objects[object].step = 0;
        objects[object].age = 0;
    }
    if (!objects[object].step) {
        if (!(objects[object].age & 63)) {
            if (objects[object].age <= 255) {
                objects[object].work[4] = slRandom();
                if (!objects[object].age)
                    objects[object].work[5] = -(slRandom() & 0x3F00);
                else
                    objects[object].work[5] = (slRandom() - 0x8000 >> 2) - 0x1000;
            } else {
                objects[object].work[4] = objects[object].work[2];
                objects[object].work[5] = objects[object].work[3];
                objects[object].step++;
            }
            if (objects[object].argument <= 3)
                objects[object].work[6] = 3072;
            else
                objects[object].work[6] = 0x1000;
        }
        angles_to_vector(objects[object].work[4], objects[object].work[5], objects[object].work[6] * 256, &objects[object].speed);
        if (objects[object].work[6]) {
            if ((u32)(objects[object].age & 63) > 24)
                objects[object].work[6] -= 256;
            if (stop_at_walls(&objects[object].position, &objects[object].speed, 0x180000, 1))
                direction_to_angles(&objects[object].speed, &objects[object].work[4]);
        }
        if (!(objects[object].age & 3))
            get_angles_to_player(&objects[object].position, &objects[object].work[2]);
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 768);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 768);
        kind = (objects[object].argument < 3) ? (0x8018) : (0x8020);
        if ((objects[object].age & 63) == 56)
            new_shot(5, &objects[object].position, kind, objects[object].angle.y, objects[object].angle.z);
        objects[object].angle.x += 2048;
    } else if (check_map(&objects[object].position))
        objects[object].life = 0;
    add_to_vector(&objects[object].position, &objects[object].speed);
    if (!objects[object].life) {
        objects[object].argument = 0;
        scatter_object(object);
    }
}

s32 boss_7_2_turret_task(s32 object)
{
    u8 root;
    s32 aimed;
    Vector from;

    root = objects[object].root;
    object = boss_7_check_part(root, object);
    if (object >= 0) {
        if (objects[root].work[0]) {
            aimed = 0;
            if (!(objects[object].age & 3)) {
                get_angles_to_player(&objects[object].matrix.place, &objects[object].work[2]);
                if (objects[object].work[3] < -0x1800)
                    objects[object].work[3] = -0x1800;
                aimed++;
            }
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 768);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 768);
            if (aimed)
                if (!objects[object].work[0]) {
                    if (slRandom() <= 2047) {
                        objects[object].work[0] = 4;
                        if (strength <= 0x3FFF)
                            objects[object].work[0] = 2;
                    }
                } else {
                    slPushMatrix();
                    slLoadMatrix(&objects[object].matrix);
                    slCalcPoint(0x200000, 0, 0, &from);
                    new_shot(3, &from, 32780, objects[object].work[2], objects[object].work[3]);
                    slPopMatrix();
                    objects[object].work[0]--;
                }
        }
        objects[object].age++;
    }
    return object;
}

s32 boss_7_2_cannon_task(s32 object)
{
    u8 root;
    s32 aimed, turn;
    Vector from;

    root = objects[object].root;
    object = boss_7_check_part(root, object);
    if (object >= 0) {
        if (objects[root].work[0]) {
            aimed = 0;
            if (!(objects[object].age & 3)) {
                get_angles_to_player(&objects[object].matrix.place, &objects[object].work[2]);
                if (objects[object].work[2] > 0x2000)
                    objects[object].work[2] = 0x2000;
                if (objects[object].work[2] < -0x2000)
                    objects[object].work[2] = -0x2000;
                if (objects[object].work[3] > 0x2000)
                    objects[object].work[3] = 0x2000;
                if (objects[object].work[3] < -0x2000)
                    objects[object].work[3] = -0x2000;
                aimed++;
            }
            turn = ((strength & 0xFF00) >> 8) + 192;
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], turn);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], turn);
            if (aimed)
                if (!objects[object].work[0]) {
                    turn = (strength >> 5) + 512;
                    if (slRandom() < turn) {
                        objects[object].work[0] = 4;
                        if (strength <= 0x3FFF)
                            objects[object].work[0] = 2;
                    }
                } else {
                    slPushMatrix();
                    slLoadMatrix(&objects[object].matrix);
                    slCalcPoint(0x500000, -0x80000, 0, &from);
                    new_shot(5, &from, 0x8018, objects[object].work[2], objects[object].work[3]);
                    slCalcPoint(0x500000, 0x80000, 0, &from);
                    new_shot(5, &from, 0x8018, objects[object].work[2], objects[object].work[3]);
                    slPopMatrix();
                    objects[object].work[0]--;
                }
        }
        objects[object].age++;
    }
    return object;
}

s32 boss_7_2_launcher_task(s32 object)
{
    s16 heights[4] = {0, -18, 0, 18};
    u8 root;
    s32 chance;
    Vector from;

    root = objects[object].root;
    object = boss_7_check_part(root, object);
    if (object >= 0) {
        objects[object].angle.z = 0x2000;
        if (objects[root].work[0]) {
            if (!(objects[object].age & 7))
                if (!objects[object].work[0]) {
                    if (!objects[object].work[1] && player.form) {
                        chance = (strength >> 4) + 0x1000;
                        if (slRandom() < chance)
                            objects[object].work[0] = 3;
                    }
                } else {
                    slPushMatrix();
                    slLoadMatrix(&objects[object].matrix);
                    slCalcPoint(0x100000, heights[objects[object].work[0]] * 0x10000, 0, &from);
                    new_shot(1, &from, 0x100C, 0, objects[object].angle.z);
                    slPopMatrix();
                    objects[object].offset.x = -0x100000;
                    objects[object].work[1] = 256;
                    objects[object].work[0]--;
                }
            if (objects[object].work[1])
                objects[object].work[1]--;
            if (objects[object].offset.x < 0)
                objects[object].offset.x += 0x20000;
        }
        objects[object].age++;
    }
    return object;
}

s32 boss_7_2_flamer_task(s32 object)
{
    u8 root;
    Vector from;
    s32 angle;

    root = objects[object].root;
    object = boss_7_check_part(root, object);
    if (object >= 0) {
        if (objects[root].work[0] && !player.form)
            if ((objects[object].age & 127) >= 64 && !(objects[object].age & 1)) {
                angle = (objects[object].age & 31) - 16;
                if (angle < 0)
                    angle = -angle;
                angle <<= 9;
                if (objects[object].matrix.place.z > objects[root].position.z)
                    angle = -angle;
                from.x = objects[object].matrix.place.x + 0x200000;
                from.y = objects[object].matrix.place.y;
                from.z = objects[object].matrix.place.z;
                new_shot(16, &from, 0x8010, angle, 0);
            }
        objects[object].age++;
    }
    return object;
}
