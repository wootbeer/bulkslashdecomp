/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 slTranslate();
extern s32 slSquartFX();
extern s32 slPushUnitMatrix();
extern s32 slPushMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern void slInversMatrix();
extern void slGetTranslate();
extern s32 slDivFX();
extern s32 slCalcPoint();
extern s32 rotate_matrix();
extern void boss5_ribbon_colors();
extern Object objects[112];
typedef struct { Vector *points; s32 unknown_04[4]; } ModelPoints;
extern ModelPoints *models[];
extern ModelPoints *ribbon_model;
extern ModelPoints boss5_ribbon_models[8];
extern Vector boss5_ribbon_points[8][25];
void obj_boss5_ribbon(s8 object)
{
    Vector pull, next;
    Vector line[18];
    s32 i, length, ratio;
    ModelPoints *model;
    Vector *from;
    s8 owner;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 128;
        objects[object].turn_order = 2;
        objects[object].argument &= 7;
        objects[object].model = objects[object].argument + 112;
        objects[object].angle.y = objects[object].argument << 13;
        objects[object].scale.x = 0;
        models[objects[object].model] = &boss5_ribbon_models[objects[object].argument];
        from = (Vector *)&ribbon_model;
        model = *(ModelPoints **)from;
        boss5_ribbon_models[objects[object].argument].points = boss5_ribbon_points[objects[object].argument];
        boss5_ribbon_models[objects[object].argument].unknown_04[0] = model->unknown_04[0];
        boss5_ribbon_models[objects[object].argument].unknown_04[1] = model->unknown_04[1];
        boss5_ribbon_models[objects[object].argument].unknown_04[2] = model->unknown_04[2];
        boss5_ribbon_models[objects[object].argument].unknown_04[3] = model->unknown_04[3];
        from = model->points;
        for (i = 0; i < 18; i++) {
            boss5_ribbon_points[objects[object].argument][i].x = from[i].x;
            boss5_ribbon_points[objects[object].argument][i].y = from[i].y;
            boss5_ribbon_points[objects[object].argument][i].z = from[i].z;
        }
        objects[object].speed.x = objects[object].position.x;
        objects[object].speed.y = objects[object].position.y;
        objects[object].speed.z = objects[object].position.z;
    } else {
        owner = objects[object].work[31];
        objects[object].angle.y = objects[owner].angle.y + (objects[object].argument << 13);
        if (objects[object].scale.x < 0x10000)
            objects[object].scale.x += 256;
        slPushUnitMatrix();
        slTranslate(objects[owner].position.x, objects[owner].position.y, objects[owner].position.z);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        slTranslate(0x600000, 0x280000, 0);
        slGetTranslate(&objects[object].position);
        slPopMatrix();
        pull.x = (objects[object].speed.x - objects[object].position.x) * 2;
        pull.y = (objects[object].speed.y - objects[object].position.y) * 2 + 0x40000;
        pull.z = (objects[object].speed.z - objects[object].position.z) * 2;
        slPushUnitMatrix();
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        for (i = 0; i < 18; i++) {
            slCalcPoint(boss5_ribbon_points[objects[object].argument][i].x, boss5_ribbon_points[objects[object].argument][i].y,
                        boss5_ribbon_points[objects[object].argument][i].z, &line[i]);
            if (i > 1) {
                line[i].x += pull.x;
                line[i].y += pull.y;
                line[i].z += pull.z;
                length = slSquartFX(slMulFX(line[i].x - line[i - 2].x, line[i].x - line[i - 2].x)
                                    + slMulFX(line[i].y - line[i - 2].y, line[i].y - line[i - 2].y)
                                    + slMulFX(line[i].z - line[i - 2].z, line[i].z - line[i - 2].z));
                if (length) {
                    next.x = slDivFX(length, (line[i].x - line[i - 2].x) << 5) + line[i - 2].x;
                    next.y = slDivFX(length, (line[i].y - line[i - 2].y) << 5) + line[i - 2].y;
                    next.z = slDivFX(length, (line[i].z - line[i - 2].z) << 5) + line[i - 2].z;
                } else {
                    next.x = line[i - 2].x;
                    next.y = line[i - 2].y;
                    next.z = line[i - 2].z;
                }
                if (objects[object].position.y + next.y > 0) {
                    ratio = slDivFX(next.y - line[i - 2].y, -(objects[object].position.y + line[i - 2].y));
                    next.x = slMulFX(ratio, next.x - line[i - 2].x) + line[i - 2].x;
                    next.y = slMulFX(ratio, next.y - line[i - 2].y) + line[i - 2].y;
                    next.z = slMulFX(ratio, next.z - line[i - 2].z) + line[i - 2].z;
                }
                line[i].x = next.x;
                line[i].y = next.y;
                line[i].z = next.z;
                slPushMatrix();
                slInversMatrix();
                slCalcPoint(next.x, next.y, next.z, &boss5_ribbon_points[objects[object].argument][i]);
                slPopMatrix();
            }
        }
        slPopMatrix();
        objects[object].speed.x = objects[object].position.x;
        objects[object].speed.y = objects[object].position.y;
        objects[object].speed.z = objects[object].position.z;
        if (!objects[object].argument)
            boss5_ribbon_colors(++objects[object].work[8] & 7);
    }
}


