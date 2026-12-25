/* Sparks */
#include "stage.h"

typedef struct { s32 unknown_00[3]; u32 count; s32 *attributes; } ModelAttributes;
extern Spark sparks[124];
extern s8 free_spark_list[], free_spark_count[];
extern u8 free_sparks[], spark_lives[];
extern s32 spark_routines[], sword_trail_attributes[];
extern Object objects[112];
extern u16 camera, pad_new;
extern PlayerShot player_shots[48];
extern ModelAttributes sword_trail_model;
extern Vector sword_trail_points[];
extern Player player;
extern Target targets[16];
extern s16 target_spark, target_direction, stage;
extern void run_spark(), slRotX(), slRotY(), slRotZ(), slScale(), slTranslate();
extern s32 slPutPolygonS(), slPopMatrix(), slPushMatrix(), angles_of_vector(), angles_between(), angles_to_vector(), slMulFX(), get_ground_type();
extern s16 slAtan();

void spark_task(void)
{
    s8 i, j;
    s32 free_spark2;

    i = 0;
    j = 0;
    free_spark_list[0] = j;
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
    free_spark_list[0] = i;
    free_spark_count[0] = 124;
    while (i <= 123) {
        free_sparks[i] = i;
        i++;
    }
}

s32 new_spark_from(u8 spark_live, Vector *place, s32 amount, u8 mode, u8 spark_live2, u8 *to, u8 *to2)
{
    u8 at, first, i, n;
    u16 flags;

    if (!spark_live2)
        spark_live2 = spark_lives[spark_live];
    if (spark_live2 > *to2)
        return -1;
    *to2 -= spark_live2;
    at = *to;
    if (!mode)
        *to += spark_live2;
    else
        at += *to2;
    first = free_sparks[at];
    flags = 3;
    for (i = 0; i < spark_live2; i++) {
        n = free_sparks[at++];
        sparks[n].flags = flags;
        sparks[n].kind = (s8)spark_live;
        sparks[n].position.x = place->x;
        sparks[n].position.y = place->y;
        sparks[n].position.z = place->z;
        sparks[n].next = free_sparks[at];
        sparks[n].age = 0;
        sparks[n].scale.x = (sparks[n].scale.y = (sparks[n].scale.z = 0x10000));
        sparks[n].angle.x = (sparks[n].angle.y = (sparks[n].angle.z = 0));
        sparks[n].unknown_23 = 0;
        sparks[n].unknown_24 = 0;
        sparks[n].argument = 0;
        flags &= 0xFFFD;
    }
    sparks[n].next = -1;
    return first;
}

s32 new_spark(u8 kind, Vector *position, u16 argument, u8 the_end)
{
    new_spark_from(kind, position, argument, the_end, 0, free_spark_list, free_spark_count);
}

s32 free_spark(number)
    s32 number;
{
    do {
        sparks[number].flags = 0;
        number = sparks[number].next;
    } while (number >= 0);
}

void free_sparks_all(void)
{
    u8 i;

    for (i = 0; i <= 123; i++)
        sparks[i].flags = 0;
}

void draw_model(s32 *model)
{
    slTranslate(model[1], -model[2], -model[3]);
    slRotZ((s16)(-(*((s16 *)(model + 5)))));
    slRotY((s16)(-(*((s16 *)((s32)model + 18)))));
    slRotX(*((s16 *)(model + 4)));
    slScale(model[6], model[7], model[8]);
    if (*model)
        slPutPolygonS(*model);
}

void draw_model_tree(model)
    s32 *model;
{
    slPushMatrix();
    draw_model(model);
    if (model[9])
        draw_model_tree(model[9]);
    slPopMatrix();
    if (model[10])
        draw_model_tree(model[10]);
}

void spark_missile_trail(u8 spark)
{
    s32 i, next, before;
    s16 argument;

    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= 0x8000;
        i = spark;
        do {
            sparks[i].flags |= 16;
            sparks[i].unknown_23 = 7;
            sparks[i].scale.y = (sparks[i].scale.z = 0x18000);
            sparks[i].argument = -1;
            i = sparks[i].next;
        } while (i >= 0);
    }
    if (sparks[spark].flags & 4 || sparks[spark].age & 1)
        sparks[spark].flags &= ~4;
    else if (sparks[spark].argument >= 0) {
        argument = sparks[spark].argument;
        before = -1;
        i = spark;
        do {
            next = sparks[i].next;
            sparks[i].argument = argument;
            if (++sparks[i].unknown_24 > 23) {
                if (before >= 0)
                    sparks[before].next = next;
                else if (next >= 0)
                    sparks[next].flags |= 0x8006;
                sparks[i].flags = 0;
                i = -1;
            }
            if (i >= 0)
                before = i;
            i = next;
        } while (i >= 0);
    }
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

void spark_sword_trail(u8 spark)
{
    ModelAttributes *model = &sword_trail_model;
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

void spark_target_arrow(u8 spark, s32 spark2)
{
    Vector place;

    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= -0x8000;
        sparks[spark].unknown_24 = 2;
        sparks[spark2].unknown_23 = 13;
        sparks[spark2].scale.z = 0x14000;
        sparks[spark2].scale.y = 0x14000;
        sparks[spark2].scale.x = 0x14000;
    }
    angles_between(&player.position, &targets[(s16)sparks[spark].argument].x, &sparks[spark].angle.y);
    sparks[spark].angle.z = sparks[spark].angle.z * 2 / 3;
    sparks[spark].angle.x += 2048;
    angles_to_vector(sparks[spark].angle.y, 0, 0x180000, &place);
    target_direction = sparks[spark].angle.y;
    sparks[spark].position.x = place.x + player.position.x;
    sparks[spark].position.y = place.y + player.position.y - 0x100000;
    sparks[spark].position.z = place.z + player.position.z;
    if (sparks[spark].age > 63) {
        target_spark = -1;
        free_spark(spark);
    }
}

void spark_wake_maker(u8 spark)
{
    Vector d;
    s16 n;
    s32 stop;

    if (sparks[spark].flags > 0)
        sparks[spark].flags |= 0x8010;
    if (sparks[spark].age & 1)
        return;
    stop = 0;
    if (!player.form || player.transforming)
        stop = 1;
    if (stage != 5)
        if ((u8)get_ground_type(&player.position) != 192)
            stop = 1;
        else if (player.position.y < -0x400000)
            stop = 1;
    if (stop)
        return;
    d.x = player.position.x - player.old_position.x;
    d.z = player.position.z - player.old_position.z;
    do {
        if (slMulFX(d.x, d.x) + slMulFX(d.z, d.z) <= 0xFFFFF)
            return;
    } while (0);
    sparks[spark].position.x = player.position.x;
    sparks[spark].position.z = player.position.z;
    n = new_spark(6, &sparks[spark].position, 0, 0);
    if (n >= 0)
        sparks[n].angle.y = slAtan(d.x, d.z);
}

void spark_wake(u8 spark)
{
    s16 pictures[8] = {37, 36, 36, 36, 36, 38, 36, 36};
    Vector step;
    s32 height;
    s16 next;

    next = sparks[spark].next;
    if (sparks[spark].flags > 0) {
        sparks[spark].flags |= 0x8000;
        sparks[spark].unknown_23 = (sparks[next].unknown_23 = 6);
        sparks[spark].angle.x = -0x4400;
        sparks[next].angle.x = -0x3C00;
        sparks[next].angle.y = sparks[spark].angle.y;
        sparks[spark].angle.y -= 0x2000;
        sparks[next].angle.y += 0x2000;
        sparks[spark].unknown_24 = (sparks[next].unknown_24 = pictures[stage]);
        sparks[spark].position.y = (sparks[next].position.y = 0);
        height = player.position.y + 0x400000;
        angles_to_vector(sparks[spark].angle.y + 0x4000, 0, height >> 1, &step);
        sparks[spark].position.x += step.x;
        sparks[spark].position.z += step.z;
        angles_to_vector(sparks[next].angle.y + 0x4000, 0, height >> 1, &step);
        sparks[next].position.x -= step.x;
        sparks[next].position.z -= step.z;
        height >>= 7;
        height += 0x4000;
        sparks[spark].scale.z = (sparks[next].scale.z = height);
    }
    angles_to_vector(sparks[spark].angle.y + 0x4000, 0, 0xC0000, &step);
    sparks[spark].position.x += step.x;
    sparks[spark].position.z += step.z;
    angles_to_vector(sparks[next].angle.y + 0x4000, 0, 0xC0000, &step);
    sparks[next].position.x -= step.x;
    sparks[next].position.z -= step.z;
    sparks[spark].angle.y += 0x400;
    sparks[next].angle.y -= 0x400;
    sparks[spark].angle.x += 0x400;
    sparks[next].angle.x -= 0x400;
    sparks[spark].scale.z += 0x4000;
    sparks[next].scale.z = sparks[spark].scale.z;
    if (sparks[spark].age > 7)
        free_spark(spark);
}
