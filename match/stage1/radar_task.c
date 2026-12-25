/* by itself: its declarations differ from the others' */
#include "stage.h"
#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define INT(x) ((s16)((x) >> 16))
extern s16 stage, highest_y;
extern u32 slSquart();
extern s32 say_line();
extern s32 new_spark();
extern s32 nearest_target();
extern s32 free_spark();
extern s32 check_target();
extern s32 angles_between();
extern Target targets[16];
extern Spark sparks[124];
extern Player player;
extern u16 camera, camera_wanted, camera_asked;
extern s16 navigator, frame_count, second_battle, target, target_direction, target_asked, target_direction_before, target_spark;
extern s32 target_turn_wait, target_distance, target_distance_before;
extern Vector target_asked_from;
void radar_task(void)
{
    s16 turn[2];
    s32 distance;
    s32 found, quiet, x, z, reach;
    s16 spark, near;

    if (camera || camera_wanted || camera_asked || navigator < 0 || frame_count & 3)
        return;
    found = 0;
    quiet = 0;
    spark = target_spark;
    if (spark >= 0) {
        if (sparks[spark].argument != target || !check_target(sparks[spark].argument)) {
            free_spark(spark);
            target_spark = spark = -1;
        } else {
            near = target;
            reach = INT(targets[near].x - player.position.x);
            z = INT(targets[near].z - player.position.z);
            distance = slSquart(reach * reach + z * z);
        }
    }
    if (spark < 0)
        near = nearest_target(&distance);
    if (near >= 0) {
        angles_between(&player.position, &targets[near].x, turn);
        target_direction = turn[0];
        turn[0] = -player.yaw - (s16)(turn[0] - 0x4000);
        if (near != target) {
            target = near;
            target_distance = target_distance_before = 0x40000000;
            target_turn_wait = 0x1000;
            found = quiet = 1;
        }
        if (targets[near].on == 2)
            quiet = 1;
        if (second_battle)
            quiet = 1;
        if (distance > 0x600)
            target_distance_before = 0x800;
        if (distance < 0x400 && target_distance_before > 0x600) {
            found = -1;
            target_distance_before = 0;
        }
        if (!found) {
            if (player.form)
                reach = 0x4000000;
            else {
                reach = distance << 16;
                if (reach > 0x3000000)
                    reach = 0x3000000;
                if (reach <= 0x3000000)
                    reach = 0x1800000;
            }
            if (abs(target_asked_from.x - player.position.x) > reach || abs(target_asked_from.z - player.position.z) > reach)
                if (abs(target_direction_before - turn[0]) > 0x5000)
                    target_asked = 1;
        }
        if (target_asked) {
            if (found)
                target_asked = 0;
            else
                found = 1;
        }
        if (found) {
            target_distance = distance;
            target_direction_before = turn[0];
            target_asked_from.x = player.position.x;
            target_asked_from.y = player.position.y;
            target_asked_from.z = player.position.z;
            spark = target_spark;
            if (spark < 0)
                spark = new_spark(3, &player.position, 0, 0);
            if (spark >= 0) {
                target_spark = spark;
                sparks[spark].argument = target;
                sparks[spark].age = 0;
            }
            spark = 0;
            if (found < 0 && !quiet)
                spark = 1;
            say_line(9, spark);
        }
    } else
        target = -1;
    target_asked = 0;
}



