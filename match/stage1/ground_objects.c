/* Ground objects */
#include "stage.h"

extern Object objects[112];
extern s32 check_road(), new_shot();

void check_road_ahead(Vector *place2, s32 index)
{
    s16 values[4][3];
    Vector place;

    values[0][0] = 128;
    values[0][1] = 0;
    values[0][2] = 0;
    values[1][0] = 0;
    values[1][1] = 0;
    values[1][2] = 128;
    values[2][0] = -128;
    values[2][1] = 0;
    values[2][2] = 0;
    values[3][0] = 0;
    values[3][1] = 0;
    values[3][2] = -128;
    place.x = values[index][0] * 0x10000 + place2->x;
    place.z = values[index][2] * 0x10000 + place2->z;
    check_road(&place);
}

void shoot_if_seen(s8 object, u8 value, Vector *place, s16 mode, s16 extra, s16 extra2)
{
    if (!(objects[object].hit & 256))
        new_shot(value, place, mode, extra, extra2);
}
