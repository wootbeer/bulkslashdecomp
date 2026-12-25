/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; ANGLE angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; Matrix matrix; s16 work[8]; u16 wait[24]; } AxesObject;
extern AxesObject objects[];
extern struct { s16 unknown_00[4]; FIXED position[3]; s32 unknown_14[24]; ANGLE pitch, yaw, roll, tilt; } player;
extern ArmBossPart boss_7_1_parts[];
extern PartPlace boss_7_1_part_places[];
extern u16 strength;
extern s8 object_destroyed[];
extern s32 new_object();
extern s32 slRandom();
extern s32 angles_to_vector();
extern s32 get_angles_to_player();
extern s32 turn_angle();
extern s32 slPushMatrix();
extern void slLoadMatrix();
extern s32 slCalcPoint();
extern s32 slPopMatrix();
extern s32 kill_objects_from_kind();
extern s32 free_object_parts();
extern s32 stop_at_walls();
extern void add_to_vector();
extern s32 clear_shots();
extern void draw_boss_gauge();
extern s32 boss_7_1_arm_task();
extern s32 boss_7_1_launcher_task();
extern s32 boss_7_check_part();
void obj_boss_7_1(u8 object)
{
    FIXED place[3];
    ANGLE angles[2];
    s16 i, part;
    s16 *work;
    s32 count;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].position[1] = -0x1000000;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            objects[part].flags |= 64;
            objects[part].parent = boss_7_1_parts[i].parent;
            objects[part].matrix_flags |= boss_7_1_parts[i].matrix_flags;
            objects[part].life = boss_7_1_parts[i].life;
            objects[part].turn_order = boss_7_1_parts[i].turn_order;
            objects[part].shape = boss_7_1_parts[i].shape;
            objects[part].radius = boss_7_1_parts[i].radius;
            objects[part].height = boss_7_1_parts[i].height;
            objects[part].model = boss_7_1_parts[i].model;
            objects[part].points = boss_7_1_parts[i].points;
            if (objects[part].life)
                objects[part].hit_by |= -0x7780;
            if (i)
                (objects[object].work + i)[7] = part;
            if (i) {
                objects[part].position[0] = boss_7_1_part_places[i].x << 16;
                objects[part].position[1] = boss_7_1_part_places[i].y << 16;
                objects[part].position[2] = boss_7_1_part_places[i].z << 16;
                objects[part].work[16] = boss_7_1_part_places[i].x;
                objects[part].work[17] = boss_7_1_part_places[i].y;
                objects[part].work[18] = boss_7_1_part_places[i].z;
            }
            part = objects[part].after;
        }
        objects[objects[object].work[10]].angle[2] = 0x1000;
        objects[objects[object].work[11]].angle[2] = 0x1000;
        objects[object].work[28] = 0;
        objects[object].work[29] = 0;
        objects[object].work[30] = 0;
        part = objects[object].work[8];
        objects[part].work[0] = new_object(33, objects[object].position, 0, 0);
        part = objects[object].work[9];
        objects[part].work[0] = new_object(33, objects[object].position, 1, 0);
    }
    switch (objects[object].step) {
    case 0:
        objects[object].step++;
        break;
    case 1:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
        }
        if (!(objects[object].age & 63))
            objects[object].work[24] = (slRandom() & 511) + 256;
        if (!(objects[object].age & 31)) {
            objects[object].work[25] = (slRandom() - 0x8000) >> 6;
            objects[object].work[26] = (slRandom() - 0x8000) >> 7;
            objects[object].work[27] = (slRandom() - 0x8000) >> 6;
        }
        angles[0] = 0x4000 - player.yaw;
        angles[1] = player.pitch + player.tilt;
        angles_to_vector(angles[0], angles[1], objects[object].work[24] << 16, place);
        work = objects[object].work + 25;
        for (i = 0; i < 3; i++) {
            place[i] = (place[i] + player.position[i] + (*work++ << 16) - objects[object].position[i]) >> 6;
            place[i] = (place[i] - objects[object].speed[i]) >> 5;
            objects[object].speed[i] += place[i];
        }
        get_angles_to_player(objects[object].position, &objects[object].work[2]);
        objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], 256);
        objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], 256);
        if (!(objects[object].age & 15) && objects[object].age < 512) {
            i = (objects[object].age & 255) - 32;
            if (i >= 0 && i <= 32)
                objects[object].work[28] = (i >> 4) + 1;
        }
        if (objects[object].age == 192)
            objects[object].work[30] = 2;
        if (objects[object].age == 384)
            objects[object].work[30] = 1;
        if (objects[object].age > 416) {
            objects[object].step = 2;
            objects[object].unknown_7A = 0;
        }
        break;
    case 2:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[object].work[29]++;
        }
        for (i = 0; i < 3; i++) {
            place[i] = -objects[object].speed[i] >> 5;
            objects[object].speed[i] += place[i];
        }
        if (objects[object].age < 96 && !(objects[object].age & 31)) {
            slPushMatrix();
            slLoadMatrix(&objects[object].matrix);
            slCalcPoint(0, 0x300000, 0, place);
            count = strength < 0x4000 ? 4 : 8;
            for (i = 0; i < count; i++)
                new_object(34, place, objects[object].work[29], 0);
            slPopMatrix();
        }
        if (objects[object].age > 256) {
            objects[object].step = 1;
            objects[object].unknown_7A = 0;
        }
        break;
    case 3:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[object].work[24] = 1;
            objects[object].speed[0] = objects[object].speed[2] = 0;
            objects[object].speed[1] = 0x40000;
        }
        if (objects[object].age & 7) {
            for (i = 0; i < 2; i++) {
                place[0] = objects[object].position[0] + (slRandom() - 0x8000) * 96;
                place[1] = objects[object].position[1] + (slRandom() - 0x8000) * 64;
                place[2] = objects[object].position[2] + (slRandom() - 0x8000) * 96;
                part = new_object(15, place, objects[object].work[24], 0);
                if (part >= 0) {
                    objects[part].work[0] = slRandom();
                    objects[part].work[1] = slRandom() & 0x1FFF;
                    objects[part].work[2] = 24;
                }
                objects[object].work[24] = (objects[object].work[24] + 0x1000) & 0x3FFF;
            }
        }
        if (objects[object].age > 128) {
            object_destroyed[0] = 0;
            kill_objects_from_kind(32);
            objects[object].position[1] = -0x100000;
            new_object(24, objects[object].position, 3, 0);
            objects[object].number = 0;
            free_object_parts(object);
        }
        break;
    }
    stop_at_walls(objects[object].position, objects[object].speed, 0x700000, 0);
    stop_at_walls(objects[object].position, objects[object].speed, 0x800000, 0);
    add_to_vector(objects[object].position, objects[object].speed);
    part = objects[object].work[14];
    for (i = 0; i < 2; i++) {
        objects[part].scale[0] ^= 0x8000;
        objects[part].angle[0] += 0x1100;
        part = objects[part].after;
    }
    i = 0;
    slPushMatrix();
    slLoadMatrix(&objects[object].matrix);
    work = object * 120 + objects[0].work + 8;
    for (; i < 2; i++, work++) {
        part = *work;
        if (part >= 0) {
            part = objects[part].work[0];
            if (part >= 0) {
                slCalcPoint(0, 0x200000, i ? 0x800000 : -0x800000, place);
                objects[part].work[16] = (u32)place[0] >> 16;
                objects[part].work[17] = (u32)place[1] >> 16;
                objects[part].work[18] = (u32)place[2] >> 16;
                objects[part].work[8] = objects[object].angle[1];
                objects[part].work[9] = objects[object].angle[2] - 0x2000;
            }
        }
    }
    slPopMatrix();
    if (!objects[object].work[31]) {
        if (!objects[object].life) {
            objects[object].work[31] = 1;
            objects[object].step = 3;
            objects[object].unknown_7A = 0;
            part = object;
            while (part >= 0) {
                objects[part].life = 0;
                part = objects[part].after;
            }
            clear_shots();
            draw_boss_gauge(object, -1);
        } else
            draw_boss_gauge(object, 1536);
    }
    objects[object].work[8] = boss_7_1_arm_task(object, objects[object].work[8]);
    objects[object].work[9] = boss_7_1_arm_task(object, objects[object].work[9]);
    objects[object].work[30] = 0;
    objects[object].work[10] = boss_7_1_launcher_task(object, objects[object].work[10]);
    objects[object].work[11] = boss_7_1_launcher_task(object, objects[object].work[11]);
    objects[object].work[28] = 0;
    objects[object].work[12] = boss_7_check_part(object, objects[object].work[12]);
    objects[object].work[13] = boss_7_check_part(object, objects[object].work[13]);
}


