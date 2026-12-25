/* by itself: its declarations differ from the others' */
#include "menu.h"
typedef struct { s16 f0; } Of_saved_words;
typedef struct { s32 f0; s8 f4; s8 f5; s8 f6; s8 f7; s8 f8; s8 f9; u8 pad0[2]; } Of_rankings;
typedef struct { s32 score; s8 stage, navigator, name[4]; s16 unknown_A; } Ranking;
typedef struct {
    s8 rankings[120], navigators_cleared[8];
    s16 navigator_levels[8];
    s8 words[24];
    u8 navigators_cleared_count, difficulty, stereo, pad_type;
    s32 type;
} Save;
extern Ranking rankings[];
extern s8 navigators_cleared[];
extern s16 navigator_levels[], saved_words[];
extern s16 navigators_cleared_count, difficulty;
extern u16 stereo, pad_type;

void save_unpack(Save *save)
{
    s8 *from, *to;
    s32 i;

    from = (s8 *)save;
    to = (s8 *)rankings;
    for (i = 0; (u32)i <= 119; i++)
        *to++ = *from++;
    for (i = 0; i <= 7; i++)
        navigators_cleared[i] = save->navigators_cleared[i];
    for (i = 0; i <= 7; i++)
        navigator_levels[i] = save->navigator_levels[i];
    for (i = 0; i <= 21; i++)
        saved_words[i] = save->words[i];
    navigators_cleared_count = save->navigators_cleared_count;
    difficulty = save->difficulty;
    stereo = save->stereo;
    pad_type = save->pad_type;
}
