/* by itself: its declarations differ from the others' */
#include "menu.h"
extern u16 stages_cleared;
extern s8 data_06022513;
typedef struct { s16 f0; } Of_navigator;
extern Of_data_06021FD5 data_06021FD5[];
typedef struct { u8 f0; u8 pad0[11]; } Of_data_06021FD5;
extern Of_data_06021FD4 data_06021FD4[];
typedef struct { u8 f0; u8 pad0[11]; } Of_data_06021FD4;
typedef struct { s8 x[2]; } Block2b;
typedef struct { s32 score; s8 stage, navigator, name[4]; } Ranking;
extern Ranking rankings[];
extern s16 navigator;

void add_to_ranking(u16 place, s32 score, s8 *name)
{
    s32 i;

    for (i = 9; i > place; i--) {
        rankings[i].score = rankings[i - 1].score;
        rankings[i].stage = rankings[i - 1].stage;
        rankings[i].navigator = rankings[i - 1].navigator;
        rankings[i].name[0] = rankings[i - 1].name[0];
        rankings[i].name[1] = rankings[i - 1].name[1];
        rankings[i].name[2] = rankings[i - 1].name[2];
        rankings[i].name[3] = rankings[i - 1].name[3];
    }
    rankings[i].score = score;
    if (stages_cleared <= 6)
        rankings[i].stage = data_06022513;
    else
        rankings[i].stage = 7;
    if (navigator >= 0)
        rankings[i].navigator = navigator;
    else
        rankings[i].navigator = 7;
    rankings[i].name[0] = name[0];
    rankings[i].name[1] = name[1];
    rankings[i].name[2] = name[2];
    rankings[i].name[3] = 0;
}
