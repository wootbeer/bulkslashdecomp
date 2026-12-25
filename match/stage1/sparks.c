/* Sparks */
#include "stage.h"

extern Spark sparks[124];
extern s8 data_0605EFA2[], free_spark_count[];
extern u8 free_sparks[];
extern s32 spark_routines[];
extern Object objects[112];
extern u16 camera, pad_new;
extern void run_spark(), slRotX(), slRotY(), slRotZ(), slScale(), slTranslate();
extern s32 new_spark_from(), slPutPolygonS(), slPopMatrix(), slPushMatrix();

void spark_task(void)
{
    s8 i, j;
    s32 free_spark2;

    i = 0;
    j = 0;
    data_0605EFA2[0] = j;
    for (; i <= 123; i++) {
        if (!sparks[i].flags) {
            free_spark2 = j;
            j++;
            free_sparks[free_spark2] = i;
        }
    }
    free_spark_count[0] = j;
    for (j = 0; j <= 123; j++) {
        if ((sparks[j].flags & 3) == 3) {
            run_spark(spark_routines[sparks[j].kind], j);
            sparks[j].age++;
        }
    }
}

void init_sparks(void)
{
    s32 i;

    for (i = 0; i <= 123; i++) {
        sparks[i].flags = 0;
        sparks[i].age = 0;
        sparks[i].position.z = 0;
        sparks[i].position.y = 0;
        sparks[i].position.x = 0;
        sparks[(u32)i].scale.z = 0x10000;
        sparks[i].scale.y = 0x10000;
        sparks[i].scale.x = 0x10000;
        sparks[i].angle.x = (sparks[i].angle.y = (sparks[i].angle.z = 0));
        sparks[i].kind = 0;
        sparks[i].unknown_23 = 0;
        sparks[i].unknown_24 = 0;
        sparks[i].next = 0;
        sparks[i].argument = 0;
    }
    i = 0;
    data_0605EFA2[0] = i;
    free_spark_count[0] = 124;
    while (i <= 123) {
        free_sparks[i] = i;
        i++;
    }
}

void new_spark(u8 which, Vector *place, u16 amount, u8 mode)
{
    new_spark_from(which, place, amount, mode, 0, data_0605EFA2, free_spark_count);
}

void free_spark(s32 spark)
{
    do {
        sparks[spark].flags = 0;
        spark = sparks[spark].next;
    } while (spark >= 0);
}

void free_sparks_all(void)
{
    u8 i;

    for (i = 0; i <= 123; i++)
        sparks[i].flags = 0;
}

void cut_spark_parts(s8 spark2, s8 value)
{
    s8 i;
    s32 spark;

    if (sparks[spark2].next >= 0) {
        if (value == 1)
            sparks[spark2].flags &= -5;
        for (i = 0; i < value; i++) {
            spark = spark2;
            spark2 = sparks[spark2].next;
        }
        sparks[spark].next = -1;
        free_spark(spark2);
    }
}

void draw_model(s32 *to)
{
    slTranslate(to[1], -to[2], -to[3]);
    slRotZ((s16)(-(*((s16 *)(to + 5)))));
    slRotY((s16)(-(*((s16 *)((s32)to + 18)))));
    slRotX(*((s16 *)(to + 4)));
    slScale(to[6], to[7], to[8]);
    if (*to)
        slPutPolygonS(*to);
}

void draw_model_tree(s32 *to)
{
    slPushMatrix();
    draw_model(to);
    if (to[9])
        draw_model_tree(to[9]);
    slPopMatrix();
    if (to[10])
        draw_model_tree(to[10]);
}

void spark_lock_on(u8 spark)
{
    s32 x2, object;

    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= -0x7FC0;
        sparks[spark].unknown_24 = 40;
        sparks[spark].scale.x = 0x100000;
    }
    if (sparks[spark].scale.z < 0) {
        sparks[spark].scale.z = 0x10000;
        sparks[spark].unknown_24 = 10;
    }
    x2 = sparks[spark].scale.x;
    if (x2 > 0x80000)
        sparks[spark].scale.x = x2 - 0x10000;
    if ((u8)sparks[spark].unknown_24 <= 39) {
        sparks[spark].angle.z += 2048;
        sparks[spark].unknown_24 ^= 1;
    } else
        sparks[spark].angle.z += 1024;
    object = (s16)sparks[spark].argument;
    if ((u16)object <= 111) {
        sparks[spark].position.x = objects[object].matrix.place.x;
        sparks[spark].position.y = objects[object].matrix.place.y;
        sparks[spark].position.z = objects[object].matrix.place.z;
    }
    sparks[spark].flags &= -17;
    if (camera)
        sparks[spark].flags |= 16;
}

void spark_blink(u8 spark)
{
    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= -0x7F00;
        sparks[spark].unknown_24 = 32;
        sparks[spark].scale.z = 0x1000;
        sparks[spark].scale.y = 0x1000;
        sparks[spark].scale.x = 0x1000;
    }
    if (!(pad_new & 16))
        sparks[spark].unknown_24 = ((sparks[spark].unknown_24 + 1) & 1) + 32;
}
