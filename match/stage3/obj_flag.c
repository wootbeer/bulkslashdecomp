/* by itself: its declarations differ from the others' */
#include "stage.h"

#define MODELS ((Model **)0x06094000)
typedef struct { FIXED (*points)[3]; s32 point_count; } Model;
extern Object objects[112];
extern s32 check_far(), free_object_parts(), slMulFX(), slSin();
extern s32 put_on_ground();

void obj_flag(s8 object)
{
    FIXED (*points)[3];
    s32 x, y;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 128;
        objects[object].turn_order = 6;
        objects[object].model = 54;
        if (objects[object].argument < 0)
            objects[object].model = 55;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        points = MODELS[objects[object].model]->points;
        for (y = 0; y <= 3; y++) {
            for (x = 0; x <= 4; x++)
                points[x + y * 5 + 13][2] = slMulFX(slSin((s16)(objects[object].work[0] + x * 0x3333 + y * 0x3333)), 0xC0000);
        }
        objects[object].work[0] -= 2048;
    }
}



