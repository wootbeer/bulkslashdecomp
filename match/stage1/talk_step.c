/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 voice_play();
extern s32 sound_play();
extern s32 slSin();
extern void slScrMosSize();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern s32 slLocate();
extern s32 slDispSprite();
extern s32 slDispPolygon();
extern s32 random();
extern s32 put_picture_256();
extern void put_kanji();
extern void load_talk_picture();
extern s32 init_navigator_level();
extern s32 get_talk_frames();
extern s32 fill_text();
extern s16 data_0605A73C;
extern s16 data_0605A734;
extern s16 data_0605A732[];
extern u8 WORK_RAM_LOW[];
typedef struct { s16 f0; } Of_talk_request;
typedef struct { Vector place; FIXED scale; } SpritePlace;
extern s16 talk_request, data_0605A714, data_0605A716, data_0605A718, data_0605A71C, data_0605A730[8];
extern s16 navigator, navigator_level, stage;
extern u16 pad_new_copy;
extern s8 * data_060599E0[];
extern Vector data_060599FC[];
extern s32 data_06059B14[], data_06059B28[], data_0605A720[2];
void talk_step(void)
{
    Vector place;
    SpritePlace sprite;
    s16 name[6] = { 662, 128, 0x41A0, 0, 0xA02 };
    s16 yes[6] = { 663, 128, 0x41A0, 0, 0xA02 };
    s16 no[6] = { 664, 128, 0x41A0, 0, 0xA02 };
    s16 nobody[6] = { 650, 128, 0x41A0, 0, 0xA02 };
    s32 size;
    s16 turn;
    s8 *beats;

    switch (data_0605A718) {
    case 0:
        load_talk_picture(data_0605A716, data_0605A714++);
        data_0605A71C--;
        slScrMosSize(1, 1);
        if (data_0605A71C) {
            data_0605A718 = 3;
            data_0605A730[0] = data_0605A730[2] = data_0605A730[3] = data_0605A730[4] = 0;
            data_0605A730[5] = data_0605A730[6] = 0;
            beats = data_060599E0[stage];
            data_0605A730[7] = beats[0];
            fill_text(slLocate(2, 115), 8, 36, 0x3500);
            voice_play(75, 0);
        } else {
            data_0605A718++;
            data_0605A730[0] = 0;
            switch (random() & 3) {
            case 0:
                data_0605A720[0] = -0x480000;
                data_0605A720[1] = 0;
                break;
            case 1:
                data_0605A720[0] = 0x480000;
                data_0605A720[1] = 0;
                break;
            case 2:
                data_0605A720[0] = -0x480000;
                data_0605A720[1] = -0x400000;
                break;
            case 3:
                data_0605A720[0] = 0x480000;
                data_0605A720[1] = -0x400000;
                break;
            }
        }
        break;
    case 1:
        place.x = slMulFX(-data_0605A720[0], data_0605A730[0] << 12) + data_0605A720[0];
        place.y = slMulFX(-0x200000 - data_0605A720[1], data_0605A730[0] << 12) + data_0605A720[1];
        data_060599FC[4].x = place.x - 0x480000;
        data_060599FC[4].y = place.y - 0x200000;
        data_060599FC[5].x = place.x + 0x480000;
        data_060599FC[5].y = place.y - 0x200000;
        data_060599FC[6].x = place.x - 0x480000;
        data_060599FC[6].y = place.y + 0x200000;
        data_060599FC[7].x = place.x + 0x480000;
        data_060599FC[7].y = place.y + 0x200000;
        slPushUnitMatrix();
        slDispPolygon(data_06059B14, 0);
        slPopMatrix();
        if (++data_0605A730[0] > 16) {
            data_0605A718++;
            data_0605A730[0] = 0;
        }
        break;
    case 2:
        place.x = slMulFX(0x480000, data_0605A730[0] << 13) + 0x480000;
        place.y = slMulFX(0x200000, data_0605A730[0] << 13) + 0x200000;
        data_060599FC[4].x = -place.x;
        data_060599FC[4].y = -0x200000 - place.y;
        data_060599FC[5].x = place.x;
        data_060599FC[5].y = -0x200000 - place.y;
        data_060599FC[6].x = -place.x;
        data_060599FC[6].y = place.y - 0x200000;
        data_060599FC[7].x = place.x;
        data_060599FC[7].y = place.y - 0x200000;
        slPushUnitMatrix();
        if (data_0605A730[0] & 1)
            slDispPolygon(data_06059B14, 0);
        else
            slDispPolygon(data_06059B28, 0);
        slPopMatrix();
        size = data_0605A730[0] * 2 + 1;
        if (size > 16)
            size = 16;
        slScrMosSize((u16)size, 1);
        if (++data_0605A730[0] > 8) {
            data_0605A716++;
            data_0605A718 = 0;
            data_0605A714 = 0;
            data_0605A71C = get_talk_frames(data_0605A716);
        }
        break;
    case 3:
        if (data_0605A71C && data_0605A730[0] & 1) {
            load_talk_picture(data_0605A716, data_0605A714++);
            data_0605A71C--;
        }
        if (data_0605A730[6] >= 0 && !(data_0605A730[0] & 3)) {
            if (!data_0605A730[6]) {
                put_kanji((u16)data_0605A730[4]++, slLocate((u16)(data_0605A730[2] + 4), (u16)(data_0605A730[3] + 51)));
                data_0605A730[2] += 2;
                if (data_0605A730[2] == 32) {
                    data_0605A730[2] = 0;
                    data_0605A730[3] += 2;
                }
            }
            if (--data_0605A730[7] == 0) {
                data_0605A730[5]++;
                beats = data_060599E0[stage] + data_0605A730[5];
                if (*beats) {
                    data_0605A730[6] ^= 1;
                    data_0605A730[7] = *beats;
                } else
                    data_0605A730[6] = -1;
            }
        }
        if (!data_0605A71C && data_0605A730[6] < 0) {
            data_0605A718++;
            data_0605A730[0] = 0;
            data_0605A730[1] = 0;
            data_0605A730[2] = 16;
        } else
            data_0605A730[0]++;
        break;
    case 4:
        if (data_0605A730[2] == 0) {
            size = data_0605A730[0];
            if (!(pad_new_copy & 0x4000) && size > 0) {
                data_0605A730[0]--;
                sound_play(0);
            }
            if (!(pad_new_copy & 0x8000) && data_0605A730[0] <= 0) {
                data_0605A730[0]++;
                sound_play(0);
            }
            if (~pad_new_copy & 0x600) {
                talk_request = 0;
                if (data_0605A730[0] == 0) {
                    navigator = stage;
                    navigator_level = 0;
                    init_navigator_level();
                }
                sound_play(1);
                break;
            }
        } else
            data_0605A730[2]--;
        sprite.place.x = slMulFX(0x800000, slSin((s16)((16 - data_0605A730[2]) << 10))) - 0xD00000;
        sprite.place.y = -0x500000;
        sprite.place.z = 0x460000;
        sprite.scale = 0x10000;
        if (navigator >= 0)
            slDispSprite(&sprite, name, 0);
        else
            slDispSprite(&sprite, nobody, 0);
        sprite.place.x -= 0x180000;
        sprite.place.y += 0x180000;
        if (data_0605A730[0] == 0)
            yes[2] = 0x41A0;
        else
            yes[2] = 0x4160;
        slDispSprite(&sprite, yes, 0);
        sprite.place.x += 0x300000;
        if (data_0605A730[0])
            no[2] = 0x41A0;
        else
            no[2] = 0x4160;
        slDispSprite(&sprite, no, 0);
        break;
    case 6:
        data_0605A718++;
        data_0605A730[0] = 0;
        data_0605A730[1] = 5;
        load_talk_picture(0, data_0605A714++);
        break;
    case 7:
        put_picture_256(slLocate(8, (u16)(data_0605A730[1] + 100)), (6 - data_0605A730[1]) * 2, 24, 0x5700);
        if (--data_0605A730[1] < 0) {
            data_0605A718++;
            data_0605A71C = 9;
            data_0605A730[0] = -1;
            data_0605A730[1] = 64;
            data_0605A730[2] = data_0605A730[3] = data_0605A730[4] = 0;
            fill_text(slLocate(2, 115), 8, 36, 0x3500);
        }
        data_0605A730[0]++;
        break;
    case 8:
        if (data_0605A730[1])
            data_0605A730[1]--;
        else {
            if (!(data_0605A730[0] & 3)) {
                put_kanji((u16)data_0605A730[4]++, slLocate((u16)(data_0605A730[2] + 4), (u16)(data_0605A730[3] + 51)));
                data_0605A730[2] += 2;
                if (data_0605A730[2] == 32) {
                    data_0605A730[2] = 0;
                    data_0605A730[3] += 2;
                }
                if (--data_0605A730[7] == 0) {
                    data_0605A718++;
                    data_0605A730[1] = 64;
                }
            }
            data_0605A730[0]++;
        }
        break;
    case 9:
        if (data_0605A730[1])
            data_0605A730[1]--;
        else {
            if (!(data_0605A730[0] & 1)) {
                load_talk_picture(0, data_0605A714++);
                sound_play(0);
                if (--data_0605A71C == 0) {
                    data_0605A718++;
                    data_0605A730[1] = 32;
                }
            }
            data_0605A730[0]++;
        }
        break;
    case 10:
        if (data_0605A730[1]) {
            if (--data_0605A730[1])
                break;
            data_0605A730[0] = -1;
            data_0605A730[2] = 64;
            data_0605A71C = 9;
            sound_play(1);
        }
        if (!((u16)data_0605A730[0] & 3))
            load_talk_picture(0, (s16)(data_0605A714 + ((u16)data_0605A730[0] >> 2 & 1)));
        if (--data_0605A730[2] == 0) {
            data_0605A718++;
            data_0605A730[1] = 16;
        }
        data_0605A730[0]++;
        break;
    case 11:
        if (--data_0605A730[1] == 0)
            talk_request = 0;
        break;
    }
}
