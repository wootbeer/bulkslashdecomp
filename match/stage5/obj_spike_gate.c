/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 scatter_object();
extern void put_on_ground_if_low();
extern void memcpy();
extern s32 free_object_parts();
extern void forget_object();
extern s32 check_far_in_room();
extern s32 angles_to_vector();
extern u8 spike_gate_parts[];
extern u8 WORK_RAM_LOW[];
extern Player player;
extern Object objects[112];
typedef struct {
    s16 parent, shape;
    s16 radius, height;
    s16 life;
    s16 turn_order;
    s16 model;
    s16 x, y, z;
} GatePart;
void obj_spike_gate(u8 object)
{
    GatePart parts[3] = {
        { 0, 1, 16, 24, 128, 2, 62, 0, 0, 0 },
        { 0, 1, 16, 24, 128, 2, 62, 120, 0, 0 },
        { 0, 2, 36, 32, 128, 1, 63, 60, 20, -32 }
    };
    Vector offset;
    s16 part, i;
    s32 x, z;

    if (objects[object].flags >= 0) {
        objects[object].work[16] = (u32)objects[object].position.x >> 16;
        objects[object].work[17] = (u32)objects[object].position.z >> 16;
        angles_to_vector(objects[object].angle.y, 0, -0x3C0000, &offset);
        objects[object].position.x += offset.x;
        objects[object].position.z += offset.z;
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        put_on_ground_if_low((s8)object);
        objects[object].position.y -= 0x180000;
        part = objects[object].after;
        objects[part].flags |= 0x160;
        objects[part].hit_by |= -0x7F80;
        objects[part].angle.y = -0x8000;
        part = objects[part].after;
        objects[part].flags |= 64;
        objects[part].offset.z = 0x200000;
        objects[part].middle.z = 32;
        objects[part].scale.x = objects[part].scale.z = 0x18000;
        objects[object].work[8] = part;
        part = object;
        for (i = 0; i < 3; i++) {
            objects[part].parent = parts[i].parent;
            objects[part].shape = parts[i].shape;
            objects[part].radius = parts[i].radius;
            objects[part].height = parts[i].height;
            objects[part].life = parts[i].life;
            objects[part].points = 30;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].model = parts[i].model;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
            }
            part = objects[part].after;
        }
    }
    if (!objects[object].step) {
        x = (player.position.x >> 16) - objects[object].work[16];
        if (x < 0)
            x = -x;
        if (x < 128) {
            z = (player.position.z >> 16) - objects[object].work[17];
            if (z < 0)
                z = -z;
            if (z < 128) {
                part = objects[object].work[8];
                objects[object].step = 1;
                objects[object].age = 0;
                objects[part].hit_by |= 128;
                objects[part].damage = 256;
            }
        }
    } else {
        part = objects[object].work[8];
        if (objects[object].age < 16) {
            if (objects[part].angle.x < 0x4000)
                objects[part].angle.x += 0x1000;
        } else if (objects[object].age > 63) {
            objects[part].damage = 16;
            if (objects[part].angle.x > 0)
                objects[part].angle.x -= 512;
            if (!objects[part].angle.x) {
                objects[object].step = 0;
                objects[part].hit_by &= ~128;
            }
        }
        if (objects[part].hit & 128)
            objects[part].damage = 16;
    }
    part = objects[object].after;
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life || !objects[part].life) {
        forget_object(object, 0);
        scatter_object(object);
    }
}
