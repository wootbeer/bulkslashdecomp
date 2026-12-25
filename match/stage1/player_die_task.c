/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Camera cameras[4];
extern Player player;
extern u16 data_06069E4E;
extern s16 data_06069E60[];
extern s16 stage_end_asked;
extern s16 stage_result;
extern s32 new_player_shot();
extern s32 random();
s32 player_die_task(void){
    s32 shown;
    Vector place;

    shown = 7;
    if (!player.sword_frames) {
        player.sword_frames++;
        if (stage_result <= 0) {
            data_06069E4E = shown;
            stage_end_asked = -2;
        }
        cameras[shown].position.x = cameras[0].position.x;
        cameras[shown].position.y = cameras[0].position.y;
        cameras[shown].position.z = cameras[0].position.z;
        cameras[shown].pitch = cameras[0].pitch;
        cameras[shown].yaw = cameras[0].yaw;
        cameras[shown].roll = cameras[0].roll;
        cameras[shown].distance = cameras[0].distance;
        cameras[shown].height = cameras[0].height;
        player.unknown_D8[1] = -64;
        if (cameras[shown].roll < -0x1800)
            player.unknown_D8[1] = 32;
        if (cameras[shown].roll > 0)
            cameras[shown].roll = 0;
        player.unknown_D8[0] = 512;
    }
    if (!(player.unknown_9C & 1)) {
        place.x = (random() - 0x8000) * 64 + player.position.x;
        place.y = (random() - 0x8000) * 64 + player.position.y;
        place.z = (random() - 0x8000) * 64 + player.position.z;
        new_player_shot(11, &place, (u16)((random() & 0x2000) | (player.unknown_9C & 3)), 0);
    }
    if (cameras[shown].height > 0) {
        cameras[shown].height -= 0x20000;
        if (cameras[shown].height < 0)
            cameras[shown].height = 0;
    } else {
        cameras[shown].height += 0x20000;
        if (cameras[shown].height > 0)
            cameras[shown].height = 0;
    }
    cameras[shown].distance += 0x80000;
    if (cameras[shown].roll < -0x3800 && player.unknown_D8[1] < 0)
        player.unknown_D8[1] = 0;
    if (cameras[shown].roll > 0x3800 && player.unknown_D8[1] > 0)
        player.unknown_D8[1] = 0;
    cameras[shown].roll += player.unknown_D8[1];
    cameras[shown].yaw += player.unknown_D8[0];
    if (player.unknown_D8[0] > 64)
        player.unknown_D8[0] -= 3;
    return 0;
}

