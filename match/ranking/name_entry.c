/* Name entry */
#include "menu.h"

typedef struct { s16 f0; } Of_navigator;
typedef struct { s16 place, at, letter; s8 name[4]; s16 turning, move; } NameEntry;
extern s16 navigator, data_060FFD50, data_060FFD52, data_060FFD54, data_060FFD56, ranking_result, ranking_time_left, new_ranking, menu_frames;
extern NameEntry data_06014F7C;
extern u8 VDP2_VRAM[], data_06026AF8[], rankings[];
extern s32 data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44, best_score;
extern void free(), new_part(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPerspective(), slPlaneNbg0(), slPriority();
extern void slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch(), slTVOff(), slVRAMMode(), name_entry_step();
extern void slTVOn();
extern s32 clear_screens(), color_fade_task(), send_palettes(), slDynamicFrame(), slScrAutoDisp(), start_color_fade(), voice_open(), voice_play();
extern s32 menu_frame(), voice_close(), voice_frames_left(), soft_reset_asked(), start_color_offset_fade();

void init_name_entry(void)
{
    u8 place[12];

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(16, 0);
    slPageNbg0(VDP2_VRAM, 512, 0xC000);
    slMapNbg0(0x25E12000, 0x25E12000, 0x25E12000, 0x25E12000);
    slPlaneNbg0(0);
    slScrTransparent(0);
    slPriority(1, 1);
    slPriority(-7, 2);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slPerspective(0x4000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    data_060FFD50 = (data_060FFD52 = (data_060FFD54 = (data_060FFD56 = 0)));
    data_06014F7C.at = 0;
    data_06014F7C.letter = 0;
    *((s16 *)(&data_06014F7C.name[0])) = 0;
    *((s16 *)(&data_06014F7C.name[2])) = 0;
    data_06014F7C.turning = 0;
    data_06014F7C.move = 0;
    new_part(8, place, 0, 0);
    new_part(10, place, 0, 0);
    new_part(9, place, 0, 0);
    ranking_result = 0;
    ranking_time_left = 3600;
    if (navigator >= 0) {
        voice_open(data_06026AF8);
        voice_play(navigator * 8 + 2, 0);
    }
    slScrAutoDisp(65);
}

s32 find_place(s32 score)
{
    s32 result, i;

    result = -1;
    for (i = 0; i <= 9; i++) {
        if ((u32)(*((s32 *)((u8 *)rankings + i * 3 * 4))) <= score)
            result = i;
        else
            continue;
        break;
    }
    return result;
}

void check_name(s8 *name)
{
    s8 bad[4][4] = {{0, 0, 0, 0}, {'A', 'A', 'A', 0}, {'S', 'E', 'X', 0}, {'A', 'H', 'O', 0}};
    s8 better[4][4] = {{'C', 'A', 'P', 0}, {'C', 'A', 'P', 0}, {'S', 'O', 'X', 0}, {'Y', 'O', 'U', 0}};
    s32 found, i, j, differs;

    found = -1;
    for (i = 0; i <= 3; i++) {
        differs = 0;
        for (j = 0; j <= 2; j++) {
            if (name[j] != bad[i][j])
                differs = 1;
        }
        if (!differs) {
            for (j = 0; j <= 2; j++)
                name[j] = better[i][j];
            found = i;
            break;
        }
    }
    if (navigator >= 0)
        if (found < 0)
            voice_play(navigator * 8 + 3, 0);
        else if (found > 1)
            voice_play(navigator * 8 + 4, 0);
        else
            voice_play(navigator * 8 + 5, 0);
}

void end_name_entry(void)
{
    s32 i;

    if ((*((Of_navigator *)(&navigator))).f0 >= 0) {
        for (;;) {
            if (!voice_frames_left())
                break;
            menu_frame();
        }
        voice_close();
    }
    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    best_score = 0;
    (*((Of_navigator *)(&navigator))).f0 = -1;
    new_ranking = *((s16 *)free);
}

void name_entry(void)
{
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-80, -80, -80};

    if ((data_06014F7C.place = find_place(best_score)) < 0)
        new_ranking = -1;
    else {
        init_name_entry();
        start_color_offset_fade(0, 65, 16, &black, &normal);
        slSynch();
        slTVOn();
        slSynch();
        while (!ranking_result) {
            if (menu_frames > 16)
                name_entry_step();
            menu_frame();
            if (soft_reset_asked())
                ranking_result = -1;
        }
        start_color_offset_fade(0, 65, 16, &normal, &black);
        end_name_entry();
    }
}
