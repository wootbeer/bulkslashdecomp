/* Boss 2 */
#include "stage.h"

typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; ANGLE angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; Matrix matrix; s16 work[8]; u16 wait[24]; } AxesObject;
extern struct { s16 unknown_00[4]; FIXED position[3]; } player;
extern AxesObject objects[];
extern ArmBossPart boss_7_2_parts[];
extern PartPlace boss_7_2_part_places[];
extern s8 object_destroyed[];
extern s32 new_object(), slRandom(), remove_object_parts(), scatter_object(), kill_all_objects(), kill_objects_from_kind(), free_object_parts();
extern s32 clear_shots(), boss_7_check_part(), boss_7_2_flamer_task(), boss_7_2_launcher_task(), boss_7_2_cannon_task(), boss_7_2_turret_task();
extern void set_parts_argument(), add_to_vector(), draw_boss_gauge();

void obj_boss_7_2(u8 object)
{
    FIXED place[3];
    ANGLE angles[2];
    s16 *target;
    s16 i, part;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7F00;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            objects[part].flags |= 64;
            objects[part].parent = boss_7_2_parts[i].parent;
            objects[part].matrix_flags |= boss_7_2_parts[i].matrix_flags & ~1;
            objects[part].life = boss_7_2_parts[i].life;
            objects[part].turn_order = boss_7_2_parts[i].turn_order;
            objects[part].shape = boss_7_2_parts[i].shape;
            objects[part].radius = boss_7_2_parts[i].radius;
            objects[part].height = boss_7_2_parts[i].height;
            objects[part].model = boss_7_2_parts[i].model;
            objects[part].points = boss_7_2_parts[i].points;
            if (objects[part].life)
                objects[part].hit_by |= -0x7F80;
            if (boss_7_2_parts[i].matrix_flags & 1)
                objects[part].hit_by |= 0x800;
            if (i)
                (objects[object].work + i)[7] = part;
            if (i) {
                objects[part].position[0] = boss_7_2_part_places[i].x << 16;
                objects[part].position[1] = boss_7_2_part_places[i].y << 16;
                objects[part].position[2] = boss_7_2_part_places[i].z << 16;
                objects[part].work[16] = boss_7_2_part_places[i].x;
                objects[part].work[17] = boss_7_2_part_places[i].y;
                objects[part].work[18] = boss_7_2_part_places[i].z;
            }
            part = objects[part].after;
        }
        objects[object].offset[1] = -0x200000;
        objects[objects[object].work[9]].offset[1] = -0x200000;
        objects[objects[object].work[9]].offset[2] = 0x640000;
        objects[objects[object].work[10]].offset[1] = -0x200000;
        objects[objects[object].work[10]].offset[2] = -0x640000;
        objects[objects[object].after].flags |= 96;
        objects[object].position[0] = 0x2A000000;
        objects[object].position[1] = -0x200000;
        objects[object].position[2] = 0x13000000;
        objects[object].work[0] = 0;
        objects[object].work[1] = 0;
        objects[object].work[2] = 0;
        objects[object].work[3] = 0;
        objects[object].work[4] = 0;
        objects[object].work[5] = 0;
        objects[object].work[31] = 0;
        objects[object].number = 0;
    }
    switch (objects[object].step) {
    case 0:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[object].work[24] = -384;
            objects[object].work[25] = 512;
        }
        objects[object].work[26] = ((u32)player.position[0] >> 16) + objects[object].work[24];
        objects[object].work[27] = ((u32)player.position[1] >> 16) + objects[object].work[25];
        if (objects[object].age > 48) {
            objects[object].step++;
            objects[object].unknown_7A = 0;
        }
        break;
    case 1:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].work[0] = 1;
            objects[object].work[25] = 128;
        }
        objects[object].work[28] = (((player.position[0] >> 16) - 0x1000) * 3 >> 5) + 128;
        if (!(objects[object].age & 63))
            if (objects[object].age & 511)
                objects[object].work[24] = -((slRandom() & 480) + objects[object].work[28]);
            else
                objects[object].work[24] = 256;
        objects[object].work[26] = ((u32)player.position[0] >> 16) + objects[object].work[24];
        if ((objects[object].work[15] | objects[object].work[16]) >= 0)
            objects[object].work[27] = ((u32)player.position[1] >> 16) + objects[object].work[25];
        else
            objects[object].work[27] = 256;
        if (!(objects[object].age & 127) && (objects[object].work[13] & objects[object].work[14] & objects[object].work[19] & objects[object].work[20] & objects[object].work[22]) < 0) {
            place[0] = objects[object].position[0] + 0x640000;
            place[1] = objects[object].position[1] + 0x100000;
            place[2] = objects[object].position[2];
            for (i = 0; i < 4; i++)
                new_object(34, place, 0, 0);
        }
        break;
    case 2:
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[object].work[24] = 1;
            objects[object].speed[0] = (objects[object].speed[2] = 0);
            objects[object].speed[1] = 0x40000;
            part = remove_object_parts(object, 1, objects[object].parts - 1);
            set_parts_argument(part, 0);
            scatter_object(part);
            objects[object].work[27] = 256;
            kill_all_objects();
        }
        if (!(objects[object].age & 7))
            for (i = 0; i < 2; i++) {
                place[0] = objects[object].position[0] + (slRandom() - 0x8000) * 128;
                place[1] = objects[object].position[1] + (slRandom() - 0x8000) * 32;
                place[2] = objects[object].position[2] + (slRandom() - 0x8000) * 96;
                part = new_object(15, place, objects[object].work[24], 0);
                if (part >= 0) {
                    objects[part].work[0] = slRandom();
                    objects[part].work[1] = slRandom() & 0x1FFF;
                    objects[part].work[2] = 24;
                }
                objects[object].work[24] = (objects[object].work[24] + 0x1000) & 0x3FFF;
            }
        if (objects[object].age > 128) {
            object_destroyed[0] = 0;
            objects[object].position[1] = -0x100000;
            new_object(24, objects[object].position, 3, 0);
            free_object_parts(object);
            return;
        }
        break;
    }
    target = objects[0].work + 26 + object * 120;
    for (i = 0; i < 2; i++) {
        place[i] = (*target << 16) - objects[object].position[i] >> 4;
        place[i] = place[i] - objects[object].speed[i] >> 3;
        if (!i)
            place[0] >>= 1;
        objects[object].speed[i] += place[i];
        if (objects[object].speed[i] >= 0) {
            if (objects[object].speed[i] > 0x180000)
                objects[object].speed[i] = 0x180000;
        } else if (objects[object].speed[i] < -0x180000)
            objects[object].speed[i] = -0x180000;
        target++;
    }
    add_to_vector(objects[object].position, objects[object].speed);
    if (objects[object].position[0] > 0x2D600000) {
        objects[object].position[0] = 0x2D600000;
        objects[object].speed[0] = 0;
    }
    if (objects[object].position[0] < 0x12800000) {
        objects[object].position[0] = 0x12800000;
        objects[object].speed[0] = 0;
    }
    if (objects[object].position[1] > -0x200000) {
        objects[object].position[1] = -0x200000;
        objects[object].speed[1] = 0;
    }
    if (objects[object].position[1] < -0x1800000) {
        objects[object].position[1] = -0x1800000;
        objects[object].speed[1] = 0;
    }
    if (!objects[object].work[31]) {
        part = objects[object].work[8];
        if (!objects[part].life) {
            objects[object].work[31] = 1;
            objects[object].hit_by &= 0x7F7F;
            objects[object].step = 2;
            objects[object].unknown_7A = 0;
            part = object;
            while (part >= 0) {
                objects[part].life = 0;
                part = objects[part].after;
            }
            kill_objects_from_kind(32);
            clear_shots();
            draw_boss_gauge(part, -1);
        } else
            draw_boss_gauge(part, 3072);
    }
    objects[object].work[9] = boss_7_check_part(object, objects[object].work[9]);
    objects[object].work[10] = boss_7_check_part(object, objects[object].work[10]);
    objects[object].work[11] = boss_7_check_part(object, objects[object].work[11]);
    objects[object].work[12] = boss_7_check_part(object, objects[object].work[12]);
    if (objects[object].work[9] < 0 && objects[object].work[13] >= 0)
        objects[objects[object].work[13]].life = 0;
    objects[object].work[13] = boss_7_2_flamer_task(objects[object].work[13]);
    if (objects[object].work[10] < 0 && objects[object].work[14] >= 0)
        objects[objects[object].work[14]].life = 0;
    objects[object].work[14] = boss_7_2_flamer_task(objects[object].work[14]);
    objects[object].work[15] = boss_7_check_part(object, objects[object].work[15]);
    objects[object].work[16] = boss_7_check_part(object, objects[object].work[16]);
    objects[object].work[17] = boss_7_2_launcher_task(objects[object].work[17]);
    objects[object].work[18] = boss_7_2_launcher_task(objects[object].work[18]);
    objects[object].work[19] = boss_7_2_cannon_task(objects[object].work[19]);
    objects[object].work[20] = boss_7_2_cannon_task(objects[object].work[20]);
    objects[object].work[22] = boss_7_2_turret_task(objects[object].work[22]);
}
