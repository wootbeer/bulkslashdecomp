/* by itself: its declarations differ from the others' */
#include "stage.h"
void run_player_shot(void (*routine)(), s32 number)
{
    routine(number);
}
