/* Name entry */
#include "menu.h"

extern u8 rankings[];
extern s16 navigator, new_ranking;
extern s32 best_score;
extern s32 voice_play(), menu_frame(), voice_close(), voice_frames_left();
extern void menu_state();

s32 find_place(score)
    s32 score;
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

void check_name(name)
    s8 *name;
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

    if (navigator >= 0) {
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
    navigator = -1;
    new_ranking = *((s16 *)menu_state);
}
