/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern s16 no_new_objects;
extern void flyby_task(), place_objects();
#define LAST_X (*(u16 *)0x06067CF0)
#define LAST_Z (*(u16 *)0x06069E20)
void place_objects_task(void)
{
    s32 x, z, i;
    u16 dx, dz;
    

    if (no_new_objects)
        return;
    flyby_task();
    x = (s16)(((player.position.x >> 16) & 0xFE00) / 512) & 31;
    z = (s16)(((player.position.z >> 16) & 0xFE00) / 512) & 31;
    if (x != LAST_X || z != LAST_Z) {
        dx = (x - LAST_X) & 31;
        dz = (z - LAST_Z) & 31;
        LAST_X = x;
        LAST_Z = z;
            if (dz == 1) {
                for (i = -2; i <= 2; i++)
                    place_objects((x + i) & 31, (u16)((z + 2) & 31));
            }
            if (dz == 31) {
                for (i = -2; i <= 2; i++)
                    place_objects((x + i) & 31, (u16)((z - 2) & 31));
            }
            if (dx == 31) {
                for (i = -2; i <= 2; i++)
                    place_objects((u16)((x - 2) & 31), (z + i) & 31);
            }
            if (dx == 1) {
                for (i = -2; i <= 2; i++)
                    place_objects((u16)((x + 2) & 31), (z + i) & 31);
            }
    }
}



