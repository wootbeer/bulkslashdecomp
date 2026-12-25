/* Ground objects */
#include "stage.h"

extern Object objects[112];
extern s32 check_road(), new_shot();

void check_road_ahead(Vector *position, s32 direction)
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
    place.x = values[direction][0] * 0x10000 + position->x;
    place.z = values[direction][2] * 0x10000 + position->z;
    check_road(&place);
}

void shoot_if_seen(s8 number, u8 kind, Vector *position, s16 argument, s16 yaw, s16 pitch)
{
    if (!(objects[number].hit & 256))
        new_shot(kind, position, argument, yaw, pitch);
}
