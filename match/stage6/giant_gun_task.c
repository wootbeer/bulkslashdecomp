/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern s32 direction_to_angles(), new_shot(), rotate_matrix(), slCalcPoint(), slPopMatrix(), slPushMatrix(), slRandom();
extern void slInversMatrix(), slUnitTranslate();
extern u16 strength;
#define ABS(x) ((x) >= 0 ? (x) : -(x))
void giant_gun_task(s32 object)
{
    Vector position, way;
    Angles turn;
    s16 step, angle, turn_y, turn_z;
    s32 chance;

    if (object < 0)
        return;
    objects[object].age++;
    slPushMatrix();
    slCalcPoint(objects[object].work[16] << 16, objects[object].work[17] << 16, objects[object].work[18] << 16, &position);
    if (!(objects[object].age & 1)) {
        turn.x = objects[object].angle.x;
        turn.y = objects[object].work[6];
        turn.z = objects[object].work[7];
        rotate_matrix(objects[object].turn_order, &turn);
        slUnitTranslate(0);
        slInversMatrix();
        way.x = player.position.x - position.x;
        way.y = player.position.y - position.y;
        way.z = player.position.z - position.z;
        slCalcPoint(way.x, way.y, way.z, &way);
        direction_to_angles(&way, &turn);
        objects[object].work[2] = turn.x;
        objects[object].work[3] = turn.y;
    }
    slPopMatrix();
    step = 128;
    if (player.form)
        step = 768;
    angle = objects[object].work[4];
    turn_y = objects[object].work[2] - angle;
    if (turn_y >= 0) {
        ANGLE old = angle;

        angle = turn_y <= step ? angle + turn_y : old + step;
        if (angle > 0x4000)
            angle = 0x4000;
    } else {
        ANGLE old = angle;

        angle = turn_y >= -step ? angle + turn_y : old - step;
        if (angle < -0x4000)
            angle = -0x4000;
    }
    objects[object].work[4] = angle;
    objects[object].angle.y = angle + objects[object].work[6];
    angle = objects[object].work[5];
    turn_z = objects[object].work[3] - angle;
    if (turn_z >= 0) {
        ANGLE old = angle;

        angle = turn_z <= step ? angle + turn_z : old + step;
        if (angle > 0x4000)
            angle = 0x4000;
    } else {
        ANGLE old = angle;

        angle = turn_z >= -step ? angle + turn_z : old - step;
        if (angle < -0x4000)
            angle = -0x4000;
    }
    objects[object].work[5] = angle;
    objects[object].angle.z = angle + objects[object].work[7];
    if (!objects[object].work[15]) {
        chance = 0x1000;
        if (player.form)
            chance = 0x5000;
        if (!(objects[object].age & 15) && slRandom() < chance && ABS(turn_y) < 0x2000 && ABS(turn_z) < 0x2000) {
            objects[object].work[15] = strength >> 12;
            turn_z = 0x8118;
            if (player.form)
                turn_z = 0x8028;
            objects[object].work[14] = turn_z;
        }
    } else if (!(objects[object].age & 1)) {
        if (!(objects[object].hit & 256)) {
            slPushMatrix();
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slUnitTranslate(0);
            slCalcPoint(0x500000, 0, 0, &way);
            direction_to_angles(&way, &turn);
            position.x += way.x;
            position.y += way.y;
            position.z += way.z;
            new_shot(0, &position, objects[object].work[14], turn.x, turn.y);
            slPopMatrix();
        }
        objects[object].work[15]--;
    }
}


