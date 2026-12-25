/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 new_object();
extern void giant_snap_to_start();
extern s32 flat_distance_to_player();
extern s32 angles_to_vector();
extern Target targets[16];
extern Object objects[112];
typedef union {
    FIXED fixed;
    struct { s16 whole, part; } half;
} Coordinate;
typedef struct {
    s16 place, step, count;
    ANGLE angle;
    Coordinate x, z;
} GiantPath;
extern GiantStart giant_starts[];
extern u8 giant_routes[][32];
extern s8 giant_states[];
extern s8 object_destroyed[];
void obj_giant_manager(u8 object)
{
    Vector place;
    GiantPath *path;
    s16 i, value;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].hidden = 1;
        path = (GiantPath *)objects[object].work;
        for (value = 0; value < 4; value++) {
            path->place = 0;
            path->step = -1;
            path->count = 0;
            path->angle = giant_starts[value].angle;
            path->x.half.whole = giant_starts[value].x;
            path->x.half.part = 0;
            path->z.half.whole = giant_starts[value].z;
            path->z.half.part = 0;
            path++;
        }
        objects[object].age = 0;
        for (i = 0; i < 16; i++)
            targets[i].on = 0;
        for (i = 0; i < 16; i++)
            object_destroyed[i] = 0;
    }
    if (!(objects[object].age & 31)) {
        path = (GiantPath *)objects[object].work;
        for (i = 0; i < 4; i++) {
            if (giant_states[i] >= 0 && giant_states[i] != 2) {
                switch (path->step) {
                case 0:
                    angles_to_vector(path->angle, 0, 0x800000, &place);
                    path->x.fixed += place.x;
                    path->z.fixed += place.z;
                    path->count--;
                    break;
                case 1:
                    value = path->count;
                    if (value < 8) {
                        path->angle += 0x2000;
                        value--;
                    } else {
                        path->angle -= 0x2000;
                        value++;
                    }
                    path->count = value & 15;
                    break;
                }
                if (!path->count) {
                    value = giant_routes[i][path->place];
                    if (!value) {
                        path->place = 0;
                        value = giant_routes[i][path->place];
                        place.x = path->x.fixed;
                        place.z = path->z.fixed;
                        giant_snap_to_start(i, &place);
                        path->x.fixed = place.x;
                        path->z.fixed = place.z;
                    }
                    path->place++;
                    path->step = value >> 4 & 15;
                    path->count = value & 15;
                }
                if (!giant_states[i]) {
                    targets[i].on = 1;
                    targets[i].number = i;
                    targets[i].x = path->x.half.whole << 16;
                    targets[i].z = path->z.half.whole << 16;
                }
            }
            path++;
        }
    }
    if (!((objects[object].age - 1) & 3)) {
        path = (GiantPath *)objects[object].work;
        for (i = 0; i < 4; i++) {
            if (!giant_states[i]) {
                place.x = path->x.fixed;
                place.z = path->z.fixed;
                place.y = -0xC80000;
                if (flat_distance_to_player(&place) < 0x5000000) {
                    value = new_object(8, &place, i, -1);
                    if (value < 0)
                        value = new_object(8, &place, i, 0);
                    if (value >= 0) {
                        giant_states[i] = 1;
                        objects[value].work[0] = path->place;
                        objects[value].step = path->step;
                        objects[value].work[2] = path->count;
                        objects[value].angle.y = path->angle;
                    }
                }
            }
            path++;
        }
    }
    for (value = 0; value < 4; value++)
        ;
}


