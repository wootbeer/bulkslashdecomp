/* Ground objects */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern Object objects[112];
extern Player player;
extern Of_strength strength;
extern s32 new_shot(), angles_to_vector(), check_far(), check_map(), explode_object(), free_object_parts(), get_angles_to_player(), slRandom();
extern s32 turn_angle();

s32 check_road(Vector *place)
{
    s8 *types = (s8 *) 0x26C000;
    s8 *p;
    s32 x, z;

    x = (u32)place->x >> 22;
    x &= 0xFF;
    z = ((u32)(-place->z) >> 15) & 0x7F80;
    x -= 64;
    if (x < 0 || x > 128)
        return 0;
    z -= 0x2000;
    if (z < 0 || z > 0x4000)
        return 0;
    x |= z;
    if (*(types + x) | *(types + x + 1) | *(types + x + 128) | *(types + x + 129))
        return 0;
    return 1;
}

void check_road_ahead(Vector *position, s32 direction)
{
    s16 values[4][3];
    Vector place;

    values[0][0] = 128;
    values[0][1] = 0;
    values[0][2] = 0;
    values[1][0] = 0;
    values[1][1] = 0;
    values[1][2] = 128;
    values[2][0] = -128;
    values[2][1] = 0;
    values[2][2] = 0;
    values[3][0] = 0;
    values[3][1] = 0;
    values[3][2] = -128;
    place.x = values[direction][0] * 0x10000 + position->x;
    place.z = values[direction][2] * 0x10000 + position->z;
    check_road(&place);
}

void shoot_if_seen(s8 number, u8 kind, Vector *position, s16 argument, s16 yaw, s16 pitch)
{
    if (!(objects[number].hit & 256))
        new_shot(kind, position, argument, yaw, pitch);
}

void obj_diver(s8 object)
{
    s16 values[2];
    s32 dx, dz;
    s16 value;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CBE;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 13;
        objects[object].model = 37;
        objects[object].points = 1;
        objects[object].life = 16;
        get_angles_to_player(&objects[object].position, values);
        objects[object].angle.y = values[0];
    } else if (check_far(&objects[object].position) < 0 && objects[object].age > 32)
        free_object_parts(object);
    else {
        switch (objects[object].step) {
        case 0:
            dx = objects[object].position.x - player.position.x;
            if (dx < 0)
                dx = -dx;
            if (dx <= 0x1FFFFFF) {
                dz = objects[object].position.z - player.position.z;
                if (dz < 0)
                    dz = -dz;
                if (dz <= 0x1FFFFFF) {
                    objects[object].step++;
                    if (slRandom() <= 0x7FFF) {
                        objects[object].work[1] = 2048;
                        objects[object].work[2] = objects[object].angle.y + 0x2000;
                    } else {
                        objects[object].work[1] = -2048;
                        objects[object].work[2] = objects[object].angle.y - 0x2000;
                    }
                    if (slRandom() < (strength.f0 >> 2) + 0x4000)
                        if (player.form || objects[object].position.y > player.position.y) {
                            objects[object].work[8] = 0;
                            if (strength.f0 <= 0x7FFF)
                                objects[object].work[9] = 1;
                            else
                                objects[object].work[9] = 3;
                        } else {
                            objects[object].work[8] = 1;
                            if (strength.f0 <= 0x7FFF)
                                objects[object].work[9] = 1;
                            else
                                objects[object].work[9] = 2;
                        }
                }
            }
            break;
        case 1:
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 2048);
            objects[object].angle.x += objects[object].work[1];
            break;
        }
        if (objects[object].work[9] && !(objects[object].age & 3)) {
            value = objects[object].work[8];
            if (!value)
                shoot_if_seen(object, 0, &objects[object].position, 0, value, value);
            else
                new_shot(2, &objects[object].position, 4, 0, 0);
            objects[object].work[9]--;
        }
        angles_to_vector(objects[object].angle.y, 0, 0x140000, &objects[object].speed);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life || check_map(&objects[object].position)) {
            objects[object].argument = 0x1001;
            objects[object].work[0] = objects[object].angle.y;
            objects[object].work[1] = -0x1000;
            objects[object].work[2] = 32;
            explode_object(object);
        }
    }
}
