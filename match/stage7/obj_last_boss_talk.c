/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 voice_play();
extern s32 voice_open();
extern s32 voice_close();
extern s32 stop_navigator();
extern s32 start_navigator();
extern s32 start_color_fade();
extern s32 slRandom();
extern s32 slLocate();
extern void slDMACopy();
extern s32 put_picture_256();
extern s32 load_file();
extern s32 load_faces();
extern s32 load_face();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern s32 dim_face();
extern s32 close_face_window();
extern s16 pad_new_copy;
extern Player player;
extern Object objects[112];
extern Camera cameras[4];
extern s16 last_boss_talk_step, camera_wanted, navigator;
extern u16 face_colors[];
extern s8 object_destroyed[];
void obj_last_boss_talk(s8 object)
{
    s16 boss;
    u16 faces_1[10] = { 1, 0, 1, 0, 1, 0, 2, 0, 3, 0 };
    s16 times_1[57] = {
        15, 14, 14, 2, 15, -1, 12, 8, 38, 2, -1, 23, 17, 90, 10, 100,
        -1, 20, 15, 89, -1, 40, 10, 52, -1, 12, 8, 10, 10, 70, 10, 45,
        -1, 12, 12, 96, -1, 12, 11, 47, 10, 77, 8, 30, -1, 1, 22, 11,
        16, 25, 33, 80, 18, 34, -1, 20, 0
    };
    u16 faces_2[6] = { 4, 0, 4, 0, 4, 0 };
    s16 times_2[23] = {
        15, 21, 90, -1, 6, 10, 28, 1, -1, 12, 26, 112, -1, 23, 15, 33,
        15, 72, -1, 90, -1, 15, 0
    };
    ANGLE angles[2];
    u8 columns[16];
    u16 *all_faces[2] = { faces_1, faces_2 };
    s16 *all_times[2] = { times_1, times_2 };
    u16 *faces;
    s16 *times;

    columns[0] = 72;
    columns[1] = 73;
    columns[2] = 74;
    columns[3] = 75;
    columns[4] = 88;
    columns[5] = 89;
    columns[6] = 90;
    columns[7] = 91;
    columns[8] = 104;
    columns[9] = 105;
    columns[10] = 106;
    columns[11] = 107;
    columns[12] = 120;
    columns[13] = 121;
    columns[14] = 122;
    columns[15] = 123;
    faces = all_faces[objects[object].argument];
    times = all_times[objects[object].argument];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x4000;
        objects[object].hidden = -1;
        objects[object].work[0] = 0;
        objects[object].work[1] = 0;
        objects[object].work[2] = 0;
        objects[object].work[3] = times[0];
        objects[object].work[7] = 32;
        stop_navigator();
        load_file("PW07.DAT", 0x20270000);
        voice_open("VCDM.DAT");
        camera_wanted = 1;
        boss = objects[object].work[31];
        cameras[1].position.x = objects[boss].position.x + (player.position.x - objects[boss].position.x) / 2;
        cameras[1].position.y = objects[boss].position.y + (player.position.y - objects[boss].position.y) / 2;
        cameras[1].position.z = objects[boss].position.z + (player.position.z - objects[boss].position.z) / 2;
        cameras[1].pitch = 0;
        get_angles_to_player(&objects[boss].position, angles);
        cameras[1].yaw = angles[0] + 0x4000;
        cameras[1].roll = 0;
        cameras[1].distance = 0x3000000;
        cameras[1].height = 0;
        object_destroyed[240] = -1;
        object_destroyed[241] = 0;
        return;
    }
    cameras[1].yaw += 64;
    switch (objects[object].step) {
    case 0:
        if (!--objects[object].work[7]) {
            objects[object].step++;
            put_picture_256(slLocate(2, 66), 11, 9, 0x5700);
            load_face(faces[objects[object].work[0]], objects[object].work[1]);
            slDMACopy(0x20270000, face_colors, 512);
            start_color_fade(1, 0x500, 0x1500, 256, 0, 0);
            if (!objects[object].argument)
                voice_play(56, 0);
            else
                voice_play(57, 0);
        }
        break;
    case 1:
        if (!(pad_new_copy & 0x800)) {
            objects[object].step++;
            objects[object].work[0] = 16;
            last_boss_talk_step = 6;
            if (objects[object].argument) {
                voice_close();
                object_destroyed[241] = -1;
            }
            break;
        }
        if (objects[object].work[16]) {
            if (!--objects[object].work[16])
                dim_face(0);
        }
        if (objects[object].age & 1)
            break;
        if (objects[object].argument && !(objects[object].work[0] & 1) && slRandom() < 0x6000) {
            dim_face(1);
            objects[object].work[16] = 1;
        }
        if (!objects[object].work[4]) {
            load_face(faces[objects[object].work[0]], objects[object].work[1]++);
            if (objects[object].work[1] == 12) {
                if (objects[object].work[3] < 5)
                    objects[object].work[1] = 9;
                else
                    objects[object].work[1] = 1;
            }
        }
        if (!--objects[object].work[3]) {
            objects[object].work[4] ^= 1;
            objects[object].work[2]++;
            objects[object].work[3] = times[objects[object].work[2]];
            if (!objects[object].work[3]) {
                objects[object].step++;
                objects[object].work[0] = 16;
                last_boss_talk_step = 6;
            } else if (objects[object].work[3] < 0) {
                objects[object].work[0]++;
                objects[object].work[1] = 0;
                objects[object].work[2]++;
                objects[object].work[3] = times[objects[object].work[2]];
                objects[object].work[4] = 0;
            }
        }
        break;
    case 2:
        if (!--objects[object].work[0]) {
            free_object_parts(object);
            object_destroyed[240] = 0;
            if (!objects[object].argument) {
                voice_close();
                load_faces(navigator);
                start_navigator();
                camera_wanted = 0;
            }
        } else
            close_face_window();
        break;
    }
}

