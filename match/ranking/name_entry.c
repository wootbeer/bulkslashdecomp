/* Name entry */
#include "menu.h"

typedef struct { s16 f0; } Of_navigator;
extern u8 rankings[];
extern Of_navigator navigator;
extern s32 best_score;
extern s16 new_ranking;
extern void free();
extern s32 menu_frame(), voice_close(), voice_frames_left();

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

void end_name_entry(void)
{
    s32 i;

    if (navigator.f0 >= 0) {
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
    navigator.f0 = -1;
    new_ranking = *((s16 *)free);
}
