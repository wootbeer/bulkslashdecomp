/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void __ashiftrt_r4_8();
extern void slGetTranslate(), slLoadMatrix(), slTranslate();
extern s32 abs(), slPushMatrix(), slPopMatrix(), new_object();
extern Object objects[112];
extern Player player;
extern Matrix boss4_matrices[];
extern u8 data_0606A640[];
void boss4_place_guns(s8 object)
{
    s8 parts[16];
    s16 guns[19][8] = {
        { 0, 2, 51, 64, 0, 0, 0, 0 },
        { 0, 2, -90, 64, 0, 0, 0, 0 },
        { 0, 2, 51, -64, 0, 180, 0, 0 },
        { 0, 2, -90, -64, 0, 180, 0, 0 },
        { 0, 0, -57, 10, 124, 0, 0, 0 },
        { 0, 0, -57, 10, -124, 0, 0, 0 },
        { 1, 6, -115, 0, 40, 90, 0, 0 },
        { 1, 6, -185, 0, 40, 90, 0, 0 },
        { 1, 7, -115, 0, -40, -90, 0, 0 },
        { 1, 7, -185, 0, -40, -90, 0, 0 },
        { 1, 1, 29, 79, 0, 0, 0, 0 },
        { 1, 1, -57, 79, 0, 0, 0, 0 },
        { 0, 1, -28, 0, 142, 90, 0, 0 },
        { 0, 1, -28, 0, -141, -90, 0, 0 },
        { 2, 0, -126, -76, -124, 180, 0, 0 },
        { 2, 0, -126, -76, 124, 180, 0, 0 },
        { 3, 4, -16, 31, 121, 5, 0, 0 },
        { 3, 5, -16, 30, -121, -5, 0, 0 },
        { 3, 0, 29, 95, 0, 0, 0, 0 },
    };
    Vector place;
    s32 i, part;

    part = 0;
    i = object;
    while (i >= 0) {
        parts[part++] = i;
        i = objects[i].after;
    }
    slPushMatrix();
    for (i = 0; i <= 18; i++) {
        if (!data_0606A640[i]) {
            slLoadMatrix(&boss4_matrices[guns[i][1]]);
            slTranslate(guns[i][2] << 16, -guns[i][3] << 16, -guns[i][4] << 16);
            slGetTranslate(&place);
            if (abs(place.x - player.position.x) < 0x4000000 && abs(place.y - player.position.y) < 0x4000000 && abs(place.z - player.position.z) < 0x4000000) {
                part = new_object(guns[i][0] + 72, &place, object, 1);
                if (part >= 0) {
                    data_0606A640[i] = 1;
                    objects[part].number = i + 1;
                    objects[part].parent = parts[guns[i][1]];
                    objects[part].position.x = guns[i][2] << 16;
                    objects[part].position.y = -guns[i][3] << 16;
                    objects[part].position.z = -guns[i][4] << 16;
                    objects[part].angle.x = (-guns[i][5] << 16) / 360;
                    objects[part].angle.y = (guns[i][6] << 16) / 360;
                    objects[part].angle.z = (guns[i][7] << 16) / 360;
                    objects[part].work[31] = guns[i][1];
                }
            }
        }
    }
    slPopMatrix();
}
