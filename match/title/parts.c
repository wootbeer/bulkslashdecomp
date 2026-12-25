/* Parts */
#include "menu.h"

extern s16 data_06039020[], data_060FFC70;
extern Part parts[64];
extern u8 free_part_count, part_counts[];
extern s8 free_parts[];
extern s32 part_routines[];
extern void make_part_matrices(), draw_part();
extern s32 fill_parts(), slPopMatrix(), slPushMatrix(), slWindow();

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

void run_part(s32 routine, s32 number)
{
    (*((void (*)())routine))(number);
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

s32 new_part_from(u8 part_count, s32 value2, u16 amount, u8 mode)
{
    s8 free_part2, i, free_part3, value;
    s32 free_part4, result;

    if (part_counts[part_count] > free_part_count)
        return -1;
    free_part3 = free_part3;
    if (!mode)
        free_part3 = 0;
    else
        free_part3 = free_part_count - part_counts[part_count];
    free_part2 = free_parts[free_part3];
    fill_parts(part_count, value2, (s16)amount, free_parts, (u8)free_part3, (s8)part_counts[part_count]);
    free_part_count -= part_counts[part_count];
    if (!mode)
        if (free_part_count) {
            free_part3 = (s32)part_counts[part_count];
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
