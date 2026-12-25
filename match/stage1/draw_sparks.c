/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s32 points, count, polygons, polygon_count, attributes, unknown_14[3]; } Model;
extern Matrix view_matrix;
extern s32 slPushMatrix(), slPopMatrix(), slCheckOnScreen(), slConvert3Dto2D(), slPutPolygonS(), slPutSprite();
extern Spark sparks[124];
extern void draw_model_tree();
extern void slLoadMatrix();
extern void slRotZ();
extern void slScale();
extern void slTranslate();
extern void slUnitMatrix();
extern s32 rotate_matrix(), slDispPolygon(), slDivFX(), slMulFX();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
void draw_sparks(void)
{
    s32 sprite[4];
    Vector edge;
    s32 near[2], far[2];
    s8 i, n;
    Model **entry;

    slPushMatrix();
    for (i = 0; i < 124; i++) {
        if ((sparks[i].flags & 0x8013) == 0x8003)
            for (n = i; n >= 0; n = sparks[n].next) {
                if (sparks[n].flags & 16)
                    goto next;
                slLoadMatrix(&view_matrix);
                if ((s8)sparks[n].flags < 0)
                    entry = 0;
                else {
                    if (!(sparks[n].flags & 64)) {
                        sprite[3] = slCheckOnScreen(&sparks[n].position, 0x400000);
                        if (sprite[3] > 0 && sprite[3] < 0x6000000) {
                            slTranslate(sparks[n].position.x, sparks[n].position.y, sparks[n].position.z);
                            rotate_matrix(sparks[n].unknown_23, &sparks[n].angle);
                            if (!(sparks[n].flags & 32))
                                slScale(sparks[n].scale.x, sparks[n].scale.y, sparks[n].scale.z);
                            entry = &((Model **)0x250000)[sparks[n].unknown_24];
                            if (!(sparks[n].flags & 256))
                                slPutPolygonS(*entry);
                            else
                                draw_model_tree(*entry);
                        }
                    } else {
                        sprite[2] = slConvert3Dto2D(&sparks[n].position, sprite);
                        if (ABS(sprite[0]) < 192 && ABS(sprite[1]) < 160 && sprite[2] > 0x460000) {
                            slUnitMatrix(0);
                            edge.x = 0x400000;
                            edge.y = 0;
                            edge.z = 0x460000;
                            slConvert3Dto2D(&edge, near);
                            edge.z = sprite[2];
                            slConvert3Dto2D(&edge, far);
                            sprite[3] = slMulFX(sparks[n].scale.x, slDivFX(near[0] << 16, far[0] << 16));
                            sprite[2] = 0x460000;
                            slTranslate(sprite[0] << 16, sprite[1] << 16, sprite[2]);
                            slScale(sprite[3], sprite[3], 0);
                            slRotZ(sparks[n].angle.z);
                            entry = &((Model **)0x250000)[sparks[n].unknown_24];
                            slDispPolygon(*entry, 1);
                        }
                    }
                }
            }
        next:;
        }
    slPopMatrix();
}
