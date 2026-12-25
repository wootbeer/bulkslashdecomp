/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[];
extern Pose boss_7_3_poses[][7];
extern s32 slMulFX();
void boss_7_3_animate(s8 object)
{
    s16 steps[8][2] = { { 2, 1 }, { 1, 3 }, { 2, 4 }, { 0, 0 }, { 1, 6 }, { 1, 7 }, { 1, 8 }, { 1, 9 } };
    s8 boss;
    s16 pose;
    s32 i;
    FIXED ratio;

    if (!objects[object].work[18]) {
        boss = objects[object].after;
        for (i = 1; i < 7; i++) {
            objects[boss].speed.x = objects[boss].position.x;
            objects[boss].speed.y = objects[boss].position.y;
            objects[boss].speed.z = objects[boss].position.z;
            objects[boss].work[29] = objects[boss].angle.x;
            objects[boss].work[30] = objects[boss].angle.y;
            objects[boss].work[31] = objects[boss].angle.z;
            boss = objects[boss].after;
        }
    }
    boss = object;
    object = objects[object].after;
    ratio = objects[boss].work[18] << 11;
    ratio = slMulFX(ratio, steps[objects[boss].work[17]][0] << 16);
    if (ratio <= 0xFFFF) {
        pose = steps[objects[boss].work[17]][1];
        for (i = 1; i < 7; i++) {
            objects[object].position.x = slMulFX(ratio, (boss_7_3_poses[pose][i].x << 16) - objects[object].speed.x) + objects[object].speed.x;
            objects[object].position.y = slMulFX(ratio, (boss_7_3_poses[pose][i].y << 16) - objects[object].speed.y) + objects[object].speed.y;
            objects[object].position.z = slMulFX(ratio, (boss_7_3_poses[pose][i].z << 16) - objects[object].speed.z) + objects[object].speed.z;
            objects[object].angle.x = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_x - objects[object].work[29]) << 16) >> 16) + objects[object].work[29];
            objects[object].angle.y = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_y - objects[object].work[30]) << 16) >> 16) + objects[object].work[30];
            objects[object].angle.z = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_z - objects[object].work[31]) << 16) >> 16) + objects[object].work[31];
            object = objects[object].after;
        }
    } else {
        pose = (ratio >> 16) + steps[objects[boss].work[17]][1];
        ratio %= 0x10000;
        for (i = 1; i < 7; i++) {
            objects[object].position.x = (boss_7_3_poses[pose - 1][i].x << 16) + slMulFX(ratio, (boss_7_3_poses[pose][i].x - boss_7_3_poses[pose - 1][i].x) << 16);
            objects[object].position.y = (boss_7_3_poses[pose - 1][i].y << 16) + slMulFX(ratio, (boss_7_3_poses[pose][i].y - boss_7_3_poses[pose - 1][i].y) << 16);
            objects[object].position.z = (boss_7_3_poses[pose - 1][i].z << 16) + slMulFX(ratio, (boss_7_3_poses[pose][i].z - boss_7_3_poses[pose - 1][i].z) << 16);
            objects[object].angle.x = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_x - boss_7_3_poses[pose - 1][i].angle_x) << 16) >> 16) + boss_7_3_poses[pose - 1][i].angle_x;
            objects[object].angle.y = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_y - boss_7_3_poses[pose - 1][i].angle_y) << 16) >> 16) + boss_7_3_poses[pose - 1][i].angle_y;
            objects[object].angle.z = (slMulFX(ratio, (boss_7_3_poses[pose][i].angle_z - boss_7_3_poses[pose - 1][i].angle_z) << 16) >> 16) + boss_7_3_poses[pose - 1][i].angle_z;
            object = objects[object].after;
        }
    }
}


