/* Hits */
#include "stage.h"

extern void hit_objects_shots(), hit_player_objects(), hit_player_shots(), hit_player_shots_objects(), hit_shots_shots();

void hit_task(void)
{
    hit_player_shots();
    hit_player_objects();
    hit_player_shots_objects();
    hit_shots_shots();
    hit_objects_shots();
}
