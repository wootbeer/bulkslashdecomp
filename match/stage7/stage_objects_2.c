/* Stage objects 2 */
#include "stage.h"

extern Shot shots[64];
extern Object objects[112];
extern Player player;
extern u16 navigators_cleared_count;
extern s16 room;
extern s32 aim_at_player(), angles_to_vector(), check_map(), stop_at_walls(), put_on_ground(), free_object_parts(), check_far_inside();
extern s32 free_later_parts(), fill_map_heights(), check_far();
extern void add_to_vector();

void shot_flame(u8 shot)
{
    s32 argument2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].hits |= 128;
        shots[shot].model = 554;
        shots[shot].color = 0x3900;
        shots[shot].sprite_flags = 0;
        shots[shot].radius = 12;
        shots[shot].damage = 128;
        shots[shot].damage_type = 5;
        shots[shot].sprite_scale = 0x10000;
        argument2 = (shots[shot].argument & 255) * 0x10000;
        if (!argument2)
            argument2 = 0x40000;
        if (shots[shot].argument >= 0)
            aim_at_player(&shots[shot].position, argument2, &shots[shot].speed);
        else
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, argument2, &shots[shot].speed);
    } else {
        if (shots[shot].age > 16 || shots[shot].hit & 0xC000 || shots[shot].position.y > 0 || check_map(&shots[shot].position))
            shots[shot].flags = 0;
        shots[shot].position.x += shots[shot].speed.x;
        shots[shot].position.y += shots[shot].speed.y;
        shots[shot].position.z += shots[shot].speed.z;
        shots[shot].frame = (shots[shot].frame + 1) & 3;
    }
}

void obj_roller(u8 object)
{
    Vector unused;
    s32 size;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7F00;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 2;
        objects[object].radius = 32;
        objects[object].height = 30;
        objects[object].life = -1;
        objects[object].turn_order = 6;
        objects[object].model = 80;
        put_on_ground(object);
        objects[object].position.y -= 0x1E0000;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x8000));
        size = objects[object].argument & 3;
        objects[object].radius <<= size;
        objects[object].scale.x <<= size;
        angles_to_vector(objects[object].angle.y + 0x4000, 0, 0x80000, &objects[object].speed);
        objects[object].work[0] = 0x1000;
    }
    size = (s16)stop_at_walls(&objects[object].position, &objects[object].speed, 0x200000, 1);
    size &= (objects[object].angle.y & 0x4000) ? (1) : (4);
    if (size)
        objects[object].work[0] = -objects[object].work[0];
    add_to_vector(&objects[object].position, &objects[object].speed);
    objects[object].angle.x += objects[object].work[0];
    if (check_far_inside(&objects[object].position) < 0 || !objects[object].life)
        free_object_parts(object);
}

s32 check_far_inside(position2)
    Vector *position2;
{
    s32 dx, dz, result;

    dx = position2->x - player.position.x;
    if (dx < 0)
        dx = -dx;
    if (dx <= 0x5800000) {
        dz = position2->z - player.position.z;
        if (dz < 0)
            dz = -dz;
        if (dz <= 0x5800000)
            result = 0;
        else
            result = -1;
    } else
        result = -1;
    return result;
}

void obj_last_navigator_door(u8 object)
{
    s16 part;

    if (objects[object].flags > 0) {
        part = objects[object].after;
        if (navigators_cleared_count > 6) {
            free_object_parts(object);
            return;
        }
        if (navigators_cleared_count == 6) {
            objects[object].position.x = 0x15000000;
            objects[object].position.y = 0;
            objects[object].position.z = 0x2D800000;
            objects[object].kind = (objects[part].kind = 11);
            return;
        }
        objects[object].flags |= -0x8000;
        free_later_parts(object, 1);
        objects[object].position.x = 0x14100000;
        objects[object].position.y = 0;
        objects[object].position.z = 0x2D800000;
        objects[object].turn_order = 2;
        objects[object].radius = 256;
        objects[object].model = 85;
        objects[object].work[0] = 1;
    }
    if (!room)
        if (!((s16)check_far_inside(&objects[object].position)) && objects[object].work[0]) {
            part = 127;
            fill_map_heights(objects[object].position.x - 0x80000, objects[object].position.z - 0x500000, 4, 16, part);
            objects[object].work[0] = 0;
        } else if (check_far(&objects[object].position))
            objects[object].work[0] = 1;
}
