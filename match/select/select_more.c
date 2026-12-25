/* Select more */
#include "menu.h"

typedef struct { s16 step, move, choice, part, silent, time, frame, wait, typing, type_frames, type_at, type_column, type_row, type_color, briefing_frame, briefing_wait; } SelectMenu;
extern s16 stage, menu_frames;
extern s32 slCos(), slSin(), slMulFX();
extern s16 data_06014F7E;
extern Part parts[64];
extern s8 data_06022513;
extern u8 stage_cleared[];
extern SelectMenu data_06014F7C;
extern void free();

void part_stage_globe(s16 number)
{
    s16 angles[2][3] = {{0x1000, 0x2000, -512}, {1024, 0, -384}};
    s16 speeds[2] = {256, -384};
    s16 places[6] = {0, 0x5555, -0x5556, 0x38E3, 0x78E3, -0x31C8};
    s16 turns[6] = {224, 192, -160, -192, 224, -160};
    s32 part, i, globe;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        part = number;
        globe = 0;
        for (i = 0; i <= 1; i++) {
            parts[part].draw_flags |= -32640;
            parts[part].model = 7;
            if (data_06014F7C.step == i)
                parts[part].frame = 0;
            else
                parts[part].frame = 1;
            parts[part].turn_order = 15;
            parts[part].angle.x = angles[globe][0];
            parts[part].angle.y = angles[globe][1];
            parts[part].angle.z = angles[globe][2];
            parts[part].scale.x = (parts[part].scale.z = 0);
            parts[part].work[1] = globe;
            globe++;
            part = parts[part].after;
        }
        if (data_06014F7C.step <= 1)
            for (i = 0; i <= 5; i++) {
                parts[part].turn_order = 2;
                parts[part].model = i;
                parts[part].work[0] = i;
                if (i <= 2) {
                    parts[part].parent = 0;
                    parts[part].work[7] = number;
                } else {
                    parts[part].parent = 1;
                    parts[part].work[7] = parts[number].after;
                }
                if (stage_cleared[i])
                    parts[part].hidden = -1;
                part = parts[part].after;
            }
        else {
            parts[part].draw_flags |= -32640;
            parts[part].position.x = (parts[part].position.y = 0);
            parts[part].position.z = 0x1000000;
            parts[part].scale.x = (parts[part].scale.y = (parts[part].scale.z = 0));
            parts[part].turn_order = 2;
            parts[part].model = 6;
            parts[part].work[0] = 0;
            part = parts[part].after;
            for (i = 0; i <= 4; i++) {
                parts[part].hidden = -1;
                part = parts[part].after;
            }
        }
        parts[part].flags |= 192;
        parts[part].draw_flags |= 384;
        parts[part].position.x = (parts[part].position.y = (parts[part].position.z = 0));
        parts[part].offset.x = 0x400000;
        parts[part].hidden = -1;
        if (data_06014F7C.step <= 1)
            parts[part].parent = data_06022513 + 2;
        else
            parts[part].parent = 2;
        parts[part].color = 192;
        parts[number].step = 0;
        parts[number].work[0] = 0;
        parts[number].work[3] = 8;
    }
    switch (parts[number].step) {
    case 0:
        if (data_06014F7C.step <= 1) {
            part = number;
            for (i = 0; i <= 1; i++) {
                parts[part].angle.y += speeds[parts[part].work[1]];
                parts[part].scale.x = (parts[part].scale.z = slMulFX(parts[number].work[0] * 1024, parts[part].work[1] * 0x8000 + 0x10000));
                part = parts[part].after;
            }
            for (i = 0; i <= 5; i++) {
                parts[part].position.x = slMulFX(slCos(places[parts[part].work[0]]), slMulFX(0x800000, parts[parts[part].work[7]].scale.x));
                parts[part].position.y = 0;
                parts[part].position.z = slMulFX(slSin(places[parts[part].work[0]]), slMulFX(0x800000, parts[parts[part].work[7]].scale.x));
                part = parts[part].after;
            }
        } else {
            part = number;
            for (i = 0; i <= 1; i++)
                part = parts[part].after;
            parts[part].scale.x = (parts[part].scale.y = (parts[part].scale.z = slMulFX(parts[number].work[0] * 1024, 0x20000)));
        }
        if (++parts[number].work[0] == 64)
            if (data_06014F7C.step <= 1) {
                parts[number].step++;
                parts[number].work[0] = 0;
                if (!data_06014F7C.step) {
                    parts[number].work[1] = parts[number].angle.y;
                    data_06014F7C.move = -1;
                } else {
                    parts[number].work[1] = parts[parts[number].after].angle.y;
                    data_06014F7C.move = 1;
                }
            } else
                parts[number].step = 2;
        break;
    case 1:
        if (data_06014F7C.step)
            i = parts[number].after;
        else
            i = number;
        if (data_06014F7C.move > 0) {
            part = (u16)(places[stage] + parts[number].work[1] + 0x4000);
            parts[i].angle.y = parts[number].work[1] - slMulFX(parts[number].work[0] << 12, part);
        } else {
            part = (u16)(-places[stage] - parts[number].work[1] - 0x4000);
            parts[i].angle.y = parts[number].work[1] + slMulFX(parts[number].work[0] << 12, part);
        }
        if (++parts[number].work[0] > 16) {
            parts[number].work[1] = parts[i].angle.y;
            parts[number].step++;
            data_06014F7C.move = 0;
        }
        break;
    case 2:
        if (data_06014F7C.move) {
            parts[number].step = 1;
            parts[number].work[0] = 0;
            parts[number].work[2] = 1;
        }
        part = number;
        for (i = 0; i <= 7; i++)
            part = parts[part].after;
        parts[part].offset.y = slMulFX(slSin((s16)(menu_frames * 512)), 0x80000) + 0x380000;
        if (parts[number].work[3] && !(--parts[number].work[3])) {
            parts[part].hidden = 0;
            parts[part].model = stage + 9;
        }
        if (parts[number].step != 2) {
            parts[part].hidden = -1;
            if (data_06014F7C.step <= 1)
                parts[part].parent = data_06022513 + 2;
            else
                parts[part].parent = 2;
            parts[number].work[3] = 8;
        }
        break;
    }
    part = parts[number].after;
    part = parts[part].after;
    for (i = 0; i <= 5; i++) {
        parts[part].angle.y += turns[parts[part].work[0]];
        part = parts[part].after;
    }
}
