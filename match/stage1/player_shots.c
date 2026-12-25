/* Player shots */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; s16 f6; } Of_shot_blasts;
extern PlayerShot player_shots[48];
extern Player player;
extern u8 WORK_RAM_LOW[], free_player_shot_count[];
extern Of_shot_blasts shot_blasts[];
extern s16 shot_blast_count;
extern s8 data_0605EF44[], data_0605C9B8[], free_player_effect_count[];
extern s32 slCos(), slMulFX(), slSin(), slAtan(), slSquart(), check_map(), sound_play_at(), free_player_shot(), angles_to_vector();
extern s32 ask_player_shot_blast(), new_player_shot(), new_player_shot_from();

void move_player_shot(u8 shot)
{
    player_shots[shot].position.x += player_shots[shot].speed.x;
    player_shots[shot].position.y += player_shots[shot].speed.y;
    player_shots[shot].position.z += player_shots[shot].speed.z;
}

void move_player_shot_back(u8 shot)
{
    player_shots[shot].position.x -= player_shots[shot].speed.x;
    player_shots[shot].position.y -= player_shots[shot].speed.y;
    player_shots[shot].position.z -= player_shots[shot].speed.z;
}

void add_vectors(Vector *place, Vector *place2, Vector *place3)
{
    place3->x = place->x + place2->x;
    place3->y = place->y + place2->y;
    place3->z = place->z + place2->z;
}

void rotate_by_player(Vector *place, Vector *place2)
{
    s16 pitch2, yaw2;
    s32 x2, product, product2, product3, product4, product5, product6;

    pitch2 = -(player.pitch + player.tilt);
    x2 = place->x;
    product = slMulFX(place->y, slCos(pitch2));
    product2 = product + slMulFX(place->z, slSin(pitch2));
    product3 = slMulFX(-place->y, slSin(pitch2));
    product4 = product3 + slMulFX(place->z, slCos(pitch2));
    yaw2 = -player.yaw;
    product5 = slMulFX(x2, slCos(yaw2));
    place2->x = product5 - slMulFX(product4, slSin(yaw2));
    place2->y = product2;
    product6 = slMulFX(x2, slSin(yaw2));
    place2->z = product6 + slMulFX(product4, slCos(yaw2));
}

void pshot_angles_between(Vector *place, Vector *place2, s16 *to)
{
    s32 dy;

    *to = slAtan(place2->x - place->x, place2->z - place->z);
    dy = place2->y - place->y;
    to[1] = -slAtan(slSquart((s16)((u32)(place2->x - place->x) >> 16) * (s16)((u32)(place2->x - place->x) >> 16) + (s16)((u32)(place2->z - place->z) >> 16) * (s16)((u32)(place2->z - place->z) >> 16)) * 0x10000, dy);
}

s32 pshot_distance(Vector *place, Vector *place2)
{
    Point value;

    value.x = (u32)(place2->x - place->x) >> 16;
    value.y = (u32)(place2->y - place->y) >> 16;
    value.z = (u32)(place2->z - place->z) >> 16;
    return slSquart(value.x * value.x + value.y * value.y + value.z * value.z) * 0x10000;
}

void pshot_flame(u8 shot)
{
    s32 value;
    s16 frame2;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -32640;
        player_shots[shot].hits |= -0x7800;
        player_shots[shot].radius = 20;
        player_shots[shot].model = 521;
        player_shots[shot].color = 256;
        player_shots[shot].damage = 48;
        player_shots[shot].frame = 0;
        player_shots[shot].argument = 0x4800;
        player_shots[shot].position.y -= 0x100000;
        player_shots[shot].speed.z = 0x100000;
        rotate_by_player(&player_shots[shot].speed, &player_shots[shot].speed);
        player_shots[shot].hidden = 1;
        player_shots[shot].sprite_scale = 0x10000;
        player_shots[shot].sprite_angle = -0x4000;
        sound_play_at(6, &player_shots[shot].position);
    } else {
        player_shots[shot].hidden = 0;
        if (player_shots[shot].more_work[1])
            player_shots[shot].flags = 0;
        else {
            if (player_shots[shot].age > 96)
                player_shots[shot].flags = 0;
            if (player_shots[shot].hit < 0)
                value = -1;
            else {
                value = 0;
                if (check_map(&player_shots[shot].position))
                    value = 1;
            }
            if (value)
                player_shots[shot].flags = 0;
            else {
                move_player_shot(shot);
                if ((u16)player_shots[shot].radius <= 31)
                    player_shots[shot].radius = player_shots[shot].radius + 1;
                if (!(player_shots[shot].age & 3)) {
                    frame2 = player_shots[shot].frame;
                    player_shots[shot].frame = frame2 + 1;
                    if ((u16)frame2 > 6)
                        player_shots[shot].flags = 0;
                }
            }
            player_shots[shot].sprite_angle += 2048;
        }
    }
}

void init_bezier_part(u8 shot)
{
    s32 hits2;

    player_shots[shot].matrix_flags |= -32640;
    hits2 = (s16)player_shots[shot].hits | -30720;
    player_shots[shot].hits = hits2;
    player_shots[shot].more_work[1] = hits2;
    player_shots[shot].radius = 16;
    player_shots[shot].damage = 6;
    player_shots[shot].sprite_flags = -0x8000;
    player_shots[shot].argument = 0x3000;
    player_shots[shot].model = 4;
    player_shots[shot].turn_order = 7;
    player_shots[shot].scale.x = 0x10000;
}

s32 interpolate(s16 which, s16 value, s32 amount)
{
    return (s16)(which + ((u32)((value - which) * amount) >> 16));
}

void pshot_hit_flash(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].model = 24;
        player_shots[shot].turn_order = 6;
        player_shots[shot].offset.x = WORK_RAM_LOW;
        player_shots[shot].scale.z = 0x14000;
        player_shots[shot].scale.y = 0x14000;
        player_shots[shot].scale.x = 0x14000;
    }
    player_shots[shot].position.x = player.position.x;
    player_shots[shot].position.y = player.position.y;
    player_shots[shot].position.z = player.position.z;
    player.hit_flash = -1;
    if (player_shots[shot].age) {
        player_shots[shot].frame++;
        if (player_shots[shot].frame > 7)
            free_player_shot(shot);
    }
}

void pshot_bomb(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].hits |= -0x8000;
        player_shots[shot].radius = 16;
        player_shots[shot].model = 9;
        player_shots[shot].damage = 2;
        player_shots[shot].turn_order = 7;
        player_shots[shot].scale.z = 0x8000;
        player_shots[shot].scale.y = 0x8000;
        player_shots[shot].scale.x = 0x8000;
        angles_to_vector(0x4000 - player.yaw, player.pitch + player.tilt + 3328, 0x190000, &player_shots[shot].speed);
        sound_play_at(9, &player_shots[shot].position);
    } else {
        move_player_shot(shot);
        player_shots[shot].speed.y += 0x10000;
        player_shots[shot].angle.y += 2048;
        player_shots[shot].angle.z += 0x1000;
        if (check_map(&player_shots[shot].position) || player_shots[shot].hit & 0x8080 || player_shots[shot].age > 256) {
            ask_player_shot_blast(&player_shots[shot].position, (s16)player_shots[shot].argument);
            player_shots[shot].flags = 0;
        }
    }
}

s32 ask_player_shot_blast(place, value)
    Vector *place;
    s16 value;
{
    if (shot_blast_count <= 31) {
        shot_blasts[shot_blast_count].f0 = (u32)place->x >> 16;
        shot_blasts[shot_blast_count].f2 = (u32)place->y >> 16;
        shot_blasts[shot_blast_count].f4 = (u32)place->z >> 16;
        shot_blasts[shot_blast_count].f6 = value;
        shot_blast_count++;
    }
}

void make_player_shot_blasts(void)
{
    s16 i;
    Vector place;

    if (shot_blast_count) {
        for (i = 0; i < shot_blast_count; i++) {
            place.x = shot_blasts[i].f0 * 0x10000;
            place.y = shot_blasts[i].f2 * 0x10000;
            place.z = shot_blasts[i].f4 * 0x10000;
            new_player_shot(5, &place, shot_blasts[i].f6, 0);
        }
        shot_blast_count = 0;
    }
}

s32 new_player_shot(which, place, amount, mode)
    u8 which;
    Vector *place;
    u16 amount;
    u8 mode;
{
    new_player_shot_from(which, place, amount, mode, 0, data_0605EF44, free_player_shot_count);
}

void new_player_effect(u8 which, Vector *place, u16 amount, u8 mode)
{
    new_player_shot_from(which, place, amount, mode, 0, data_0605C9B8, free_player_effect_count);
}

s32 free_player_shot(shot)
    s32 shot;
{
    do {
        player_shots[shot].flags = 0;
        shot = player_shots[shot].after;
    } while (shot >= 0);
}

void new_player_shot_parts(u8 which, Vector *place, u16 amount, u8 mode)
{
    new_player_shot_from(which, place, amount, 0, mode, data_0605EF44, free_player_shot_count);
}
