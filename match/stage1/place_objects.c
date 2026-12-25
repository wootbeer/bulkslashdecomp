/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 new_object();
typedef struct { u16 kind, strength; s16 x, y, z; u16 argument, number; } Placed;
typedef struct { u16 first[257]; Placed places[1]; } Placing;
extern Object objects[112];
extern u8 object_placed[];
extern s16 room;
extern u16 strength;
extern Placing placed_objects;
void place_objects(u16 x, u16 z)
{
    Placing *placing = &placed_objects;
    Vector place;
    s32 i, number;
    u16 at;

    if ((u16)(x - 8) < 16 && (u16)(z - 8) < 16) {
at = (z - 8 << 4) + (x - 8);
        i = 0;
if (at)
i = placing->first[at];
for (; i < placing->first[at + 1]; i++) {
            if ((placing->places[i].number & 0xF000) == room << 12 && !object_placed[placing->places[i].number & 4095] && strength >= placing->places[i].strength) {
                place.x = (placing->places[i].x << 16) + 0x10000000;
                place.y = -(placing->places[i].y << 16);
                place.z = (placing->places[i].z << 16) + 0x10000000;
                number = new_object((u8)placing->places[i].kind, &place, placing->places[i].argument, 0);
                if (number >= 0) {
                    objects[number].number = placing->places[i].number & 4095;
                    objects[number].angle.y = placing->places[i].kind & 0xC000;
                    object_placed[placing->places[i].number & 4095] = -1;
                }
            }
        }
    }
}



