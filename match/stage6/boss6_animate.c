/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[];
extern Pose boss6_poses[][21];
extern s32 slMulFX();
void boss6_animate(s8 object)
{
    s16 steps[9][2] = { { 5, 0 }, { 2, 5 }, { 1, 7 }, { 1, 8 }, { 1, 9 }, { 1, 10 }, { 1, 11 }, { 6, 12 }, { 1, 18 } };
    s8 boss;
    s16 pose;
    s32 i;
    FIXED ratio;

    if (!objects[object].work[18]) {
        boss = objects[object].after;
        while (boss >= 0) {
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
        i = 0;
        while (object >= 0) {
            objects[object].position.x = slMulFX(ratio, (boss6_poses[pose][i].x << 16) - objects[object].speed.x) + objects[object].speed.x;
            objects[object].position.y = slMulFX(ratio, (boss6_poses[pose][i].y << 16) - objects[object].speed.y) + objects[object].speed.y;
            objects[object].position.z = slMulFX(ratio, (boss6_poses[pose][i].z << 16) - objects[object].speed.z) + objects[object].speed.z;
            objects[object].angle.x = (slMulFX(ratio, (boss6_poses[pose][i].angle_x - objects[object].work[29]) << 16) >> 16) + objects[object].work[29];
            objects[object].angle.y = (slMulFX(ratio, (boss6_poses[pose][i].angle_y - objects[object].work[30]) << 16) >> 16) + objects[object].work[30];
            objects[object].angle.z = (slMulFX(ratio, (boss6_poses[pose][i].angle_z - objects[object].work[31]) << 16) >> 16) + objects[object].work[31];
            i++;
            object = objects[object].after;
        }
    } else {
        pose = (ratio >> 16) + steps[objects[boss].work[17]][1];
        ratio %= 0x10000;
        i = 0;
        while (object >= 0) {
            objects[object].position.x = (boss6_poses[pose - 1][i].x << 16) + slMulFX(ratio, (boss6_poses[pose][i].x - boss6_poses[pose - 1][i].x) << 16);
            objects[object].position.y = (boss6_poses[pose - 1][i].y << 16) + slMulFX(ratio, (boss6_poses[pose][i].y - boss6_poses[pose - 1][i].y) << 16);
            objects[object].position.z = (boss6_poses[pose - 1][i].z << 16) + slMulFX(ratio, (boss6_poses[pose][i].z - boss6_poses[pose - 1][i].z) << 16);
            objects[object].angle.x = (slMulFX(ratio, (boss6_poses[pose][i].angle_x - boss6_poses[pose - 1][i].angle_x) << 16) >> 16) + boss6_poses[pose - 1][i].angle_x;
            objects[object].angle.y = (slMulFX(ratio, (boss6_poses[pose][i].angle_y - boss6_poses[pose - 1][i].angle_y) << 16) >> 16) + boss6_poses[pose - 1][i].angle_y;
            objects[object].angle.z = (slMulFX(ratio, (boss6_poses[pose][i].angle_z - boss6_poses[pose - 1][i].angle_z) << 16) >> 16) + boss6_poses[pose - 1][i].angle_z;
            i++;
            object = objects[object].after;
        }
    }
}


