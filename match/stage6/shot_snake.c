/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle();
extern s32 get_angles_to_player();
extern s32 check_map();
extern s32 check_far_shot();
extern s32 angles_to_vector();
extern void add_to_vector();
typedef struct {
    s16 flags;
    s16 hit;
    s16 hits;                       /* 0x80 the player, 0x8000 can be shot down */
    u16 kind;
    u8 damage_type;
    u16 radius;
    Vector position;
    Vector speed;
    Vector offset;
    Vector scale;
    u16 turn_order;
    Angles angle;
    u16 model;
    u16 frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 step;
    s16 damage;
    s16 argument;
    u16 age;
    u16 hidden;
    s16 work[2];
    ANGLE turn_to[2];
    s16 more_work[5];
} SnakeShot;
extern u16 strength;
extern SnakeShot shots[];
void shot_snake(u8 shot)
{
    s32 hit;
    s16 part, next;
    ANGLE unused[2];

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 9;
        shots[shot].damage = 64;
        shots[shot].damage_type = 1;
        shots[shot].turn_order = 7;
        shots[shot].model = 81;
        shots[shot].age = 16;
    } else if (!shots[shot].argument) {
        hit = shots[shot].hit;
        part = shots[shot].more_work[1];
        next = shots[part].more_work[2];
        while (next >= 0) {
            shots[part].position.x = shots[next].position.x;
            shots[part].position.y = shots[next].position.y;
            shots[part].position.z = shots[next].position.z;
            shots[part].angle.y = shots[next].angle.y;
            shots[part].angle.z = shots[next].angle.z;
            hit |= shots[part].hit;
            part = next;
            next = shots[part].more_work[2];
        }
        if (check_far_shot(&shots[shot].position) < 0 || hit & 0xC080 || shots[shot].position.y > 0 || shots[shot].position.y < -0x8000000
            || check_map(&shots[shot].position)) {
            part = shot;
            do {
                shots[part].flags = 0;
                part = shots[part].more_work[3];
            } while (part >= 0);
        } else {
            if (!(shots[shot].age & 3) && shots[shot].age < 96)
                get_angles_to_player(&shots[shot].position, shots[shot].turn_to);
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, 0x100000, &shots[shot].speed);
            add_to_vector(&shots[shot].position, &shots[shot].speed);
            next = strength >> 4;
            shots[shot].angle.y = turn_angle(shots[shot].angle.y, shots[shot].turn_to[0], next);
            shots[shot].angle.z = turn_angle(shots[shot].angle.z, shots[shot].turn_to[1], next);
        }
    }
}


