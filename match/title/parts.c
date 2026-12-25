/* Parts */
#include "menu.h"

typedef struct { u16 picture, flags, color, gouraud, mode; } Sprite;
extern s16 data_06039020[], data_060366D0[], data_060FFC70;
extern Part parts[64];
extern u8 free_part_count;
extern s8 free_parts[], part_counts[];
extern s32 part_routines[];
extern void slUnitMatrix(), slUnitAngle(), slTranslate(), slMultiMatrix(), slLoadTranslate(), slLoadMatrix(), slGetTranslate(), slGetMatrix();
extern void slScale(), slDispSprite();
extern s32 slPushMatrix(), slPopMatrix(), rotate_matrix(), slPutSprite(), slPutPolygonS(), slConvert3Dto2D(), slWindow();

void set_window_1(s16 left, s16 top, s16 right, s16 bottom, s16 middle_x, s16 y)
{
    data_06039020[0] = left;
    data_06039020[1] = top;
    data_06039020[2] = right;
    data_06039020[3] = bottom;
    data_06039020[4] = middle_x;
    data_06039020[5] = y;
}

void set_window_2(s16 which, s16 value, s16 amount, s16 mode, s16 extra, s16 extra2)
{
    data_06039020[6] = which;
    data_06039020[7] = value;
    data_06039020[8] = amount;
    data_06039020[9] = mode;
    data_06039020[10] = extra;
    data_06039020[11] = extra2;
}

void init_parts(void)
{
    s32 i;

    for (i = 0; i <= 63; i++) {
        parts[i].flags = 0;
        parts[i].draw_flags = 0;
        parts[i].step = 0;
        parts[i].position.x = 0;
        parts[i].position.y = 0;
        parts[i].position.z = 0;
        parts[i].speed.x = 0;
        parts[i].speed.y = 0;
        parts[i].speed.z = 0;
        parts[i].middle.x = 0;
        parts[i].middle.y = 0;
        parts[i].middle.z = 0;
        parts[i].offset.x = 0;
        parts[i].offset.y = 0;
        parts[i].offset.z = 0;
        parts[i].angle.x = 0;
        parts[i].angle.y = 0;
        parts[i].angle.z = 0;
        parts[i].scale.x = 0;
        parts[i].scale.y = 0;
        parts[i].scale.z = 0;
        parts[i].turn_order = 0;
        parts[i].parts = 0;
        parts[i].root = 0;
        parts[i].before = 0;
        parts[i].after = 0;
        parts[i].index = 0;
        parts[i].parent = 0;
        parts[i].hidden = 0;
        parts[i].model = 0;
        parts[i].frame = 0;
        parts[i].sprite_flags = 0;
        parts[i].color = 0;
        parts[i].sprite_scale = 0;
        parts[i].sprite_angle = 0;
        parts[i].argument = 0;
        parts[i].work[0] = (parts[i].work[1] = (parts[i].work[2] = (parts[i].work[3] = 0)));
        parts[i].work[4] = (parts[i].work[5] = (parts[i].work[6] = (parts[i].work[7] = 0)));
    }
    free_part_count = 64;
    for (i = 0; i <= 63; i++)
        free_parts[i] = i;
}

void run_part(s32 routine, s32 number)
{
    (*((void (*)())routine))(number);
}

void make_part_matrices(void)
{
    Matrix matrices[64];
    Vector place;
    s8 i, number;

    slPushMatrix();
    for (i = 0; i <= 63; i++) {
        if (parts[i].flags & 1 && parts[i].flags & 2 && parts[i].flags < 0) {
            slUnitMatrix(0);
            number = i;
            do {
                if (parts[number].index)
                    slLoadMatrix(&matrices[parts[number].parent]);
                else if (parts[number].draw_flags & 1)
                    slLoadMatrix(&parts[parts[number].parent].matrix);
                if (parts[number].draw_flags < 0)
                    slLoadTranslate((parts[number].middle.x << 16) + parts[number].position.x, (parts[number].middle.y << 16) + parts[number].position.y, (parts[number].middle.z << 16) + parts[number].position.z);
                else
                    slTranslate((parts[number].middle.x << 16) + parts[number].position.x, (parts[number].middle.y << 16) + parts[number].position.y, (parts[number].middle.z << 16) + parts[number].position.z);
                if ((s8)parts[number].draw_flags < 0)
                    slUnitAngle(0);
                rotate_matrix(parts[number].turn_order, &parts[number].angle);
                slTranslate(-(parts[number].middle.x << 16), -(parts[number].middle.y << 16), -(parts[number].middle.z << 16));
                if (parts[number].parent == 255) {
                    slGetTranslate(&place);
                    slMultiMatrix(&parts[number].matrix);
                    slLoadTranslate(place.x, place.y, place.z);
                }
                slGetMatrix(&parts[number].matrix);
                slGetMatrix(&matrices[parts[number].index]);
                number = parts[number].after;
            } while (number >= 0);
        }
    }
    slPopMatrix();
}

void part_task(void)
{
    s32 i, j;

    i = 0;
    for (j = 0; j <= 63; j++) {
        if (!(parts[j].flags & 1)) {
            free_parts[i] = j;
            i++;
        }
    }
    free_part_count = i;
    for (i = 0; i <= 63; i++) {
        if (parts[i].flags & 1 && parts[i].flags & 2)
            run_part(part_routines[(u16)parts[i].kind], i);
    }
    make_part_matrices();
}

s32 fill_parts(u16 kind, Vector *place, s16 argument, s8 *numbers, u8 at, s8 count)
{
    s32 flags;
    s8 first, number, before, i;

    flags = (count > 1) ? (7) : (3);
    first = numbers[at];
    before = -1;
    for (i = 0; i < count;) {
        number = numbers[at++];
        parts[number].flags = flags;
        parts[number].draw_flags = 0;
        parts[number].kind = kind;
        parts[number].step = 0;
        parts[number].position.x = place->x;
        parts[number].position.y = place->y;
        parts[number].position.z = place->z;
        parts[number].speed.x = (parts[number].speed.y = (parts[number].speed.z = 0));
        parts[number].middle.x = (parts[number].middle.y = (parts[number].middle.z = 0));
        parts[number].offset.x = (parts[number].offset.y = (parts[number].offset.z = 0));
        parts[number].scale.x = (parts[number].scale.y = (parts[number].scale.z = 0x10000));
        parts[number].angle.x = (parts[number].angle.y = (parts[number].angle.z = 0));
        parts[number].turn_order = 0;
        parts[number].parts = part_counts[kind];
        parts[number].root = first;
        parts[number].before = before;
        parts[number].after = numbers[at];
        parts[number].index = i++;
        parts[number].parent = 0;
        parts[number].hidden = 0;
        parts[number].frame = 0;
        parts[number].sprite_flags = 0;
        parts[number].color = 0;
        parts[number].sprite_scale = 0xFFFF;
        parts[number].sprite_angle = 0;
        parts[number].argument = argument;
        parts[number].work[0] = (parts[number].work[1] = (parts[number].work[2] = (parts[number].work[3] = 0)));
        parts[number].work[4] = (parts[number].work[5] = (parts[number].work[6] = (parts[number].work[7] = 0)));
        flags &= 0xFFFD;
        before = number;
    }
    parts[number].after = -1;
}

s32 new_part_from(u8 part_count, s32 value2, u16 amount, u8 mode)
{
    s8 free_part2, i, free_part3, value;
    s32 free_part4, result;

    if (((u8 *)part_counts)[part_count] > free_part_count)
        return -1;
    free_part3 = free_part3;
    if (!mode)
        free_part3 = 0;
    else
        free_part3 = free_part_count - ((u8 *)part_counts)[part_count];
    free_part2 = free_parts[free_part3];
    fill_parts(part_count, value2, (s16)amount, free_parts, (u8)free_part3, (s8)((u8 *)part_counts)[part_count]);
    free_part_count -= ((u8 *)part_counts)[part_count];
    if (!mode)
        if (free_part_count) {
            free_part3 = (s32)((u8 *)part_counts)[part_count];
            for (i = 0; i < free_part_count; i++) {
                free_part4 = free_part3;
                free_part3++;
                free_parts[i] = free_parts[free_part4];
            }
        }
    value = free_part2;
    result = value;
    return result;
}

void new_part(u8 kind, s32 position, u16 argument, u8 the_end)
{
    new_part_from(kind, position, argument, the_end);
}

s32 new_part_of(u8 kind, Vector *place, u16 argument, u8 from_end, u8 count)
{
    s8 at, first, i;

    if (count > free_part_count)
        return -1;
    at = 0;
    if (from_end)
        at = free_part_count - count;
    first = free_parts[at];
    fill_parts(kind, place, (s16)argument, free_parts, (u8)at, (s8)count);
    free_part_count -= count;
    if (!from_end && free_part_count) {
        at = count;
        for (i = 0; i < free_part_count; i++)
            free_parts[i] = free_parts[at++];
    }
    return first;
}

void draw_part(s8 number)
{
    FIXED place[12];
    s32 on_screen[2];
    s32 *models;
    s32 *p;
    Sprite sprite;
    s32 model, shape;

    while (number >= 0) {
        if (parts[number].hidden >= 0) {
            slUnitMatrix(0);
            if ((s8)parts[number].flags < 0) {
                place[0] = parts[number].matrix.place.x + parts[number].offset.x;
                place[1] = parts[number].matrix.place.y + parts[number].offset.y;
                place[2] = parts[number].matrix.place.z + parts[number].offset.z;
                place[3] = parts[number].sprite_scale;
                sprite.picture = parts[number].model + parts[number].frame;
                sprite.flags = ((parts[number].sprite_flags & 4) << 6) | 0x1080;
                sprite.color = parts[number].color;
                sprite.gouraud = 0;
                sprite.mode = data_060366D0[((u16)parts[number].sprite_flags >> 8) & 15] | ((parts[number].sprite_flags & 3) << 4) | 2;
                switch (parts[number].draw_flags & 0x300) {
                case 0:
                    slPutSprite(place, &sprite, parts[number].sprite_angle);
                    break;
                case 0x100:
                    place[2] = slConvert3Dto2D(place, on_screen);
                    place[0] = on_screen[0] << 16;
                    place[1] = on_screen[1] << 16;
                    slDispSprite(place, &sprite, parts[number].sprite_angle);
                    break;
                case 0x200:
                    place[3] = -place[3];
                    slDispSprite(place, &sprite, parts[number].sprite_angle);
                    break;
                case 0x300:
                    slDispSprite(place, &sprite, parts[number].sprite_angle);
                    break;
                }
            } else {
                slMultiMatrix(&parts[number].matrix);
                slTranslate(parts[number].offset.x, parts[number].offset.y, parts[number].offset.z);
                slScale(parts[number].scale.x, parts[number].scale.y, parts[number].scale.z);
                model = parts[number].model + parts[number].frame;
                p = &((s32 *)0x06056000)[model];
                if (parts[number].flags & 0x800)
                    shape = ((s32 *)0x06056000)[model];
                else
                    shape = *p;
                slPutPolygonS(shape);
            }
        }
        number = parts[number].after;
    }
}

void draw_parts(void)
{
    s8 i;

    slPushMatrix();
    slWindow(data_06039020[0], data_06039020[1], data_06039020[2], data_06039020[3], data_060FFC70, data_06039020[4], data_06039020[5]);
    for (i = 0; i <= 63; i++) {
        if (parts[i].flags & 1 && parts[i].flags & 2 && parts[i].flags < 0 && !(parts[i].flags & 2048))
            draw_part(i);
    }
    slWindow(data_06039020[6], data_06039020[7], data_06039020[8], data_06039020[9], data_060FFC70, data_06039020[10], data_06039020[11]);
    for (i = 0; i <= 63; i++) {
        if (parts[i].flags & 1 && parts[i].flags & 2 && parts[i].flags < 0 && parts[i].flags & 2048)
            draw_part(i);
    }
    slPopMatrix();
}
