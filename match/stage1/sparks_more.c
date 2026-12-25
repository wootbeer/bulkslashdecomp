/* Sparks more */
#include "stage.h"

typedef struct { s32 unknown_00[3]; u32 count; s32 *attributes; } Model;
extern PlayerShot player_shots[48];
extern Spark sparks[124];
extern Model sword_trail_model;
extern Vector sword_trail_points[];
extern s32 sword_trail_attributes[];
extern s32 angles_of_vector();
extern void free_spark();

void spark_sword_trail(u8 spark)
{
    Model *model = &sword_trail_model;
    s32 i, other;
    Vector d;

    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= 0x8030;
        sparks[spark].unknown_24 = 3;
        model->attributes = sword_trail_attributes;
        model->count = 0;
        sparks[spark].angle.x = 0;
        sparks[spark].age = 0;
        other = sparks[spark].next;
        sparks[other].unknown_23 = 7;
        sparks[other].unknown_24 = 23;
        sparks[other].scale.x = 0x600000;
        return;
    }
    if (!sparks[spark].angle.x) {
        other = sparks[spark].argument;
        d.x = sparks[spark].position.x - player_shots[other].position.x;
        sparks[spark].position.x = player_shots[other].position.x;
        d.y = sparks[spark].position.y - player_shots[other].position.y;
        sparks[spark].position.y = player_shots[other].position.y;
        d.z = sparks[spark].position.z - player_shots[other].position.z;
        sparks[spark].position.z = player_shots[other].position.z;
        for (i = 31; i >= 0; i--) {
            sword_trail_points[i + 2].x = sword_trail_points[i].x + d.x;
            sword_trail_points[i + 2].y = sword_trail_points[i].y + d.y;
            sword_trail_points[i + 2].z = sword_trail_points[i].z + d.z;
        }
        i = player_shots[other].after;
        i = player_shots[i].after;
        sword_trail_points[1].x = player_shots[i].matrix.place.x - sparks[spark].position.x;
        sword_trail_points[1].y = player_shots[i].matrix.place.y - sparks[spark].position.y;
        sword_trail_points[1].z = player_shots[i].matrix.place.z - sparks[spark].position.z;
        other = sparks[spark].next;
        sparks[other].position.x = player_shots[i].matrix.place.x;
        sparks[other].position.y = player_shots[i].matrix.place.y;
        sparks[other].position.z = player_shots[i].matrix.place.z;
        i = player_shots[i].after;
        i = player_shots[i].after;
        sword_trail_points[0].x = player_shots[i].matrix.place.x - sparks[spark].position.x;
        sword_trail_points[0].y = player_shots[i].matrix.place.y - sparks[spark].position.y;
        sword_trail_points[0].z = player_shots[i].matrix.place.z - sparks[spark].position.z;
        if (sparks[spark].age > 1) {
            sparks[spark].flags &= ~16;
            if (model->count < 32)
                model->count += 2;
            angles_of_vector(&player_shots[i].matrix, &sparks[other].angle.y);
        }
    } else {
        model->attributes += 6;
        if (!(model->count -= 2))
            sparks[spark].flags |= 16;
    }
}

void cut_spark_parts(s8 number, s8 value)
{
    s8 i;
    s32 spark;

    if (sparks[number].next >= 0) {
        if (value == 1)
            sparks[number].flags &= -5;
        for (i = 0; i < value; i++) {
            spark = number;
            number = sparks[number].next;
        }
        sparks[spark].next = -1;
        free_spark(number);
    }
}
