/* by itself: its declarations differ from the others' */
#include "stage.h"
void run_spark(void (*routine)(), s32 number)
{
    routine(number);
}
