/* Talk more */
#include "stage.h"

extern u16 navigator;
extern s16 navigator_level;
extern void load_faces(), start_navigator(), stop_navigator();

void next_navigator(void)
{
    stop_navigator();
    navigator++;
    if (navigator > 6)
        navigator = 0;
    navigator_level = 0;
    load_faces((s16)navigator);
    start_navigator();
}
