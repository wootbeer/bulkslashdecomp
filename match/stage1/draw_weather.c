/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, age; Vector position; FIXED size; ANGLE angle; u16 color, picture, unknown_1A; } Flake;
extern Matrix view_matrix;
extern s32 slPushMatrix(), slPopMatrix(), slCheckOnScreen(), slPutPolygonS(), slPutSprite();
extern void slTranslate();
extern void slScale();
extern void slLoadMatrix();
extern Flake weather[146];
void draw_weather(void)
{
    s16 attributes[5];
    s16 i;
    s32 size;
    s32 *model;

    slPushMatrix();
    for (i = 0; i < 146; i++)
        if ((weather[i].flags & 0x8010) == 0x8000) {
            slLoadMatrix(&view_matrix);
            if ((s8)weather[i].flags < 0) {
                size = slCheckOnScreen(&weather[i].position, 0x400000);
                if (size > 0 && size < 0x6000000) {
                    attributes[0] = weather[i].picture;
                    attributes[1] = 128;
                    attributes[2] = weather[i].color;
                    attributes[3] = 0;
                    attributes[4] = (u16)weather[i].flags >> 4 & 48 | 2;
                    size = weather[i].size;
                    weather[i].size = 0x10000;
                    slPutSprite(&weather[i].position, attributes, weather[i].angle);
                    weather[i].size = size;
                }
            } else {
                size = slCheckOnScreen(&weather[i].position, 0x400000);
                if (size > 0 && size < 0x6000000) {
                    slTranslate(weather[i].position.x, weather[i].position.y, weather[i].position.z);
                    if (!(weather[i].flags & 32))
                        slScale(weather[i].size, weather[i].size, weather[i].size);
                    model = &((s32 *)0x250000)[weather[i].picture];
                    slPutPolygonS(*model);
                }
            }
        }
    slPopMatrix();
}



