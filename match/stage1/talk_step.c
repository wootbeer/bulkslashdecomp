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
typedef struct { Vector place; FIXED scale; } TalkPlace;
extern s16 talk_request, talk_picture_part, talk_picture, talk_state, talk_wait, talk_work[8];
extern s16 navigator, navigator_level, stage;
extern u16 pad_new_copy;
extern s8 * talk_beats[];
extern Vector talk_window_points[];
extern s32 talk_window[], talk_window_edge[], talk_from[2];
void talk_step(void)
{
    Vector place;
    TalkPlace sprite;
    s16 name[6] = { 662, 128, 0x41A0, 0, 0xA02 };
    s16 yes[6] = { 663, 128, 0x41A0, 0, 0xA02 };
    s16 no[6] = { 664, 128, 0x41A0, 0, 0xA02 };
    s16 nobody[6] = { 650, 128, 0x41A0, 0, 0xA02 };
    s32 size;
    s16 turn;
    s8 *beats;

    switch (talk_state) {
    case 0:
        load_talk_picture(talk_picture, talk_picture_part++);
        talk_wait--;
        slScrMosSize(1, 1);
        if (talk_wait) {
            talk_state = 3;
            talk_work[0] = talk_work[2] = talk_work[3] = talk_work[4] = 0;
            talk_work[5] = talk_work[6] = 0;
            beats = talk_beats[stage];
            talk_work[7] = beats[0];
            fill_text(slLocate(2, 115), 8, 36, 0x3500);
            voice_play(75, 0);
        } else {
            talk_state++;
            talk_work[0] = 0;
            switch (random() & 3) {
            case 0:
                talk_from[0] = -0x480000;
                talk_from[1] = 0;
                break;
            case 1:
                talk_from[0] = 0x480000;
                talk_from[1] = 0;
                break;
            case 2:
                talk_from[0] = -0x480000;
                talk_from[1] = -0x400000;
                break;
            case 3:
                talk_from[0] = 0x480000;
                talk_from[1] = -0x400000;
                break;
            }
        }
        break;
    case 1:
        place.x = slMulFX(-talk_from[0], talk_work[0] << 12) + talk_from[0];
        place.y = slMulFX(-0x200000 - talk_from[1], talk_work[0] << 12) + talk_from[1];
        talk_window_points[4].x = place.x - 0x480000;
        talk_window_points[4].y = place.y - 0x200000;
        talk_window_points[5].x = place.x + 0x480000;
        talk_window_points[5].y = place.y - 0x200000;
        talk_window_points[6].x = place.x - 0x480000;
        talk_window_points[6].y = place.y + 0x200000;
        talk_window_points[7].x = place.x + 0x480000;
        talk_window_points[7].y = place.y + 0x200000;
        slPushUnitMatrix();
        slDispPolygon(talk_window, 0);
        slPopMatrix();
        if (++talk_work[0] > 16) {
            talk_state++;
            talk_work[0] = 0;
        }
        break;
    case 2:
        place.x = slMulFX(0x480000, talk_work[0] << 13) + 0x480000;
        place.y = slMulFX(0x200000, talk_work[0] << 13) + 0x200000;
        talk_window_points[4].x = -place.x;
        talk_window_points[4].y = -0x200000 - place.y;
        talk_window_points[5].x = place.x;
        talk_window_points[5].y = -0x200000 - place.y;
        talk_window_points[6].x = -place.x;
        talk_window_points[6].y = place.y - 0x200000;
        talk_window_points[7].x = place.x;
        talk_window_points[7].y = place.y - 0x200000;
        slPushUnitMatrix();
        if (talk_work[0] & 1)
            slDispPolygon(talk_window, 0);
        else
            slDispPolygon(talk_window_edge, 0);
        slPopMatrix();
        size = talk_work[0] * 2 + 1;
        if (size > 16)
            size = 16;
        slScrMosSize((u16)size, 1);
        if (++talk_work[0] > 8) {
            talk_picture++;
            talk_state = 0;
            talk_picture_part = 0;
            talk_wait = get_talk_frames(talk_picture);
        }
        break;
    case 3:
        if (talk_wait && talk_work[0] & 1) {
            load_talk_picture(talk_picture, talk_picture_part++);
            talk_wait--;
        }
        if (talk_work[6] >= 0 && !(talk_work[0] & 3)) {
            if (!talk_work[6]) {
                put_kanji((u16)talk_work[4]++, slLocate((u16)(talk_work[2] + 4), (u16)(talk_work[3] + 51)));
                talk_work[2] += 2;
                if (talk_work[2] == 32) {
                    talk_work[2] = 0;
                    talk_work[3] += 2;
                }
            }
            if (--talk_work[7] == 0) {
                talk_work[5]++;
                beats = talk_beats[stage] + talk_work[5];
                if (*beats) {
                    talk_work[6] ^= 1;
                    talk_work[7] = *beats;
                } else
                    talk_work[6] = -1;
            }
        }
        if (!talk_wait && talk_work[6] < 0) {
            talk_state++;
            talk_work[0] = 0;
            talk_work[1] = 0;
            talk_work[2] = 16;
        } else
            talk_work[0]++;
        break;
    case 4:
        if (talk_work[2] == 0) {
            size = talk_work[0];
            if (!(pad_new_copy & 0x4000) && size > 0) {
                talk_work[0]--;
                sound_play(0);
            }
            if (!(pad_new_copy & 0x8000) && talk_work[0] <= 0) {
                talk_work[0]++;
                sound_play(0);
            }
            if (~pad_new_copy & 0x600) {
                talk_request = 0;
                if (talk_work[0] == 0) {
                    navigator = stage;
                    navigator_level = 0;
                    init_navigator_level();
                }
                sound_play(1);
                break;
            }
        } else
            talk_work[2]--;
        sprite.place.x = slMulFX(0x800000, slSin((s16)((16 - talk_work[2]) << 10))) - 0xD00000;
        sprite.place.y = -0x500000;
        sprite.place.z = 0x460000;
        sprite.scale = 0x10000;
        if (navigator >= 0)
            slDispSprite(&sprite, name, 0);
        else
            slDispSprite(&sprite, nobody, 0);
        sprite.place.x -= 0x180000;
        sprite.place.y += 0x180000;
        if (talk_work[0] == 0)
            yes[2] = 0x41A0;
        else
            yes[2] = 0x4160;
        slDispSprite(&sprite, yes, 0);
        sprite.place.x += 0x300000;
        if (talk_work[0])
            no[2] = 0x41A0;
        else
            no[2] = 0x4160;
        slDispSprite(&sprite, no, 0);
        break;
    case 6:
        talk_state++;
        talk_work[0] = 0;
        talk_work[1] = 5;
        load_talk_picture(0, talk_picture_part++);
        break;
    case 7:
        put_picture_256(slLocate(8, (u16)(talk_work[1] + 100)), (6 - talk_work[1]) * 2, 24, 0x5700);
        if (--talk_work[1] < 0) {
            talk_state++;
            talk_wait = 9;
            talk_work[0] = -1;
            talk_work[1] = 64;
            talk_work[2] = talk_work[3] = talk_work[4] = 0;
            fill_text(slLocate(2, 115), 8, 36, 0x3500);
        }
        talk_work[0]++;
        break;
    case 8:
        if (talk_work[1])
            talk_work[1]--;
        else {
            if (!(talk_work[0] & 3)) {
                put_kanji((u16)talk_work[4]++, slLocate((u16)(talk_work[2] + 4), (u16)(talk_work[3] + 51)));
                talk_work[2] += 2;
                if (talk_work[2] == 32) {
                    talk_work[2] = 0;
                    talk_work[3] += 2;
                }
                if (--talk_work[7] == 0) {
                    talk_state++;
                    talk_work[1] = 64;
                }
            }
            talk_work[0]++;
        }
        break;
    case 9:
        if (talk_work[1])
            talk_work[1]--;
        else {
            if (!(talk_work[0] & 1)) {
                load_talk_picture(0, talk_picture_part++);
                sound_play(0);
                if (--talk_wait == 0) {
                    talk_state++;
                    talk_work[1] = 32;
                }
            }
            talk_work[0]++;
        }
        break;
    case 10:
        if (talk_work[1]) {
            if (--talk_work[1])
                break;
            talk_work[0] = -1;
            talk_work[2] = 64;
            talk_wait = 9;
            sound_play(1);
        }
        if (!((u16)talk_work[0] & 3))
            load_talk_picture(0, (s16)(talk_picture_part + ((u16)talk_work[0] >> 2 & 1)));
        if (--talk_work[2] == 0) {
            talk_state++;
            talk_work[1] = 16;
        }
        talk_work[0]++;
        break;
    case 11:
        if (--talk_work[1] == 0)
            talk_request = 0;
        break;
    }
}


