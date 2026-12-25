/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 sound_play_at_2();
extern s32 new_shots_fan();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern s32 check_off_boss_room();
extern s32 angles_to_vector();
extern Object objects[112];
extern u16 strength;
void obj_boss_7_3_ball(s8 object)
{
    u32 shots;
    Vector next;
    ANGLE angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].matrix_flags |= 1;
        objects[object].position.z = 0;
        objects[object].position.x = 0;
        objects[object].position.y = 0x400000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].model = 105;
        objects[object].turn_order = 2;
        objects[object].parent = (u8)objects[object].argument;
        objects[object].life = -1;
        objects[object].damage = 128;
        objects[object].damage_type = 0;
        objects[object].scale.x = objects[object].scale.y = objects[object].scale.z = 0x20000;
        sound_play_at_2(30, &objects[object].position);
    } else {
        switch (objects[object].step) {
        case 0:
            objects[object].hit |= 1;
            objects[object].scale.x -= 0x2000;
            objects[object].scale.y = objects[object].scale.z = objects[object].scale.x;
            if (objects[object].scale.x == 0x10000) {
                objects[object].hit_by |= -0x7F80;
                objects[object].step++;
                objects[object].matrix_flags &= ~1;
                objects[object].parent = 0;
                objects[object].position.x = objects[object].matrix.place.x;
                objects[object].position.y = objects[object].matrix.place.y;
                objects[object].position.z = objects[object].matrix.place.z;
                get_angles_to_player(&objects[object].position, angles);
                angles_to_vector(objects[object].work[31], angles[1], 0x200000, &objects[object].speed);
            }
            break;
        case 1:
            next.x = objects[object].position.x + objects[object].speed.x;
            next.y = objects[object].position.y + objects[object].speed.y;
            next.z = objects[object].position.z + objects[object].speed.z;
            if (check_off_boss_room(&next) < 0) {
                free_object_parts(object);
                get_angles_to_player(&objects[object].position, angles);
                shots = strength;
                if (shots < 0x8000) {
                    shots = shots < 0x4000 ? 3 : 5;
                    new_shots_fan(0, &objects[object].position, 0x8018, angles[0], angles[1], shots);
                } else
                    new_shots_fan(1, &objects[object].position, 0x8018, angles[0], angles[1], 3);
            }
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            break;
        }
        objects[object].angle.y += 3072;
    }
}


