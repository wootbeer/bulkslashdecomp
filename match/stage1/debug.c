/* Debug */
#include "stage.h"

extern u8 data_06043D7C[], debug_text_n[], debug_text_p[], debug_text_u[], debug_text_y[], debug_text_z[];
extern Camera cameras[4];
extern Player player;
extern u16 camera, data_06069E4E;
extern s16 camera_wanted;
extern s32 data_06069E40[];
extern void slPrint(), debug_text_x(), slLoadTranslate(), slRotY(), slRotZ();
extern s32 text_locate(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix();

void debug_clear(u16 x, u16 y)
{
    u8 i;

    for (i = 0; i <= 7; i++)
        slPrint(data_06043D7C, text_locate((u8)x, (u8)(i + y)));
}

void debug_draw_box(u16 x, u16 y)
{
    s8 values[16];
    s8 values2[16];
    s8 values3[16];
    u8 i, value, value2;

    values[0] = 23;
    values[1] = 21;
    values[2] = 21;
    values[3] = 21;
    values[4] = 21;
    values[5] = 21;
    values[6] = 21;
    values[7] = 21;
    values[8] = 21;
    values[9] = 21;
    values[10] = 21;
    values[11] = 24;
    values[12] = 0;
    values2[0] = 22;
    values2[1] = 32;
    values2[2] = 32;
    values2[3] = 32;
    values2[4] = 32;
    values2[5] = 32;
    values2[6] = 32;
    values2[7] = 32;
    values2[8] = 32;
    values2[9] = 32;
    values2[10] = 32;
    values2[11] = 22;
    values2[12] = 0;
    values3[0] = 25;
    values3[1] = 21;
    values3[2] = 21;
    values3[3] = 21;
    values3[4] = 21;
    values3[5] = 21;
    values3[6] = 21;
    values3[7] = 21;
    values3[8] = 21;
    values3[9] = 21;
    values3[10] = 21;
    values3[11] = 26;
    values3[12] = 0;
    slPrint(values, text_locate((u8)x, (u8)y));
    for (i = 1; i < 7; i++)
        slPrint(values2, text_locate((u8)x, (u8)(i + y)));
    value = i + y;
    slPrint(values3, text_locate((u8)x, value));
    slPrint(debug_text_x, text_locate(value2 = x + 1, (u8)(y + 1)));
    slPrint(debug_text_y, text_locate(value2, (u8)(y + 2)));
    slPrint(debug_text_z, text_locate(value2, (u8)(y + 3)));
    slPrint(debug_text_n, text_locate(value2, (u8)(y + 4)));
    slPrint(debug_text_p, text_locate(value2, (u8)(y + 5)));
    slPrint(debug_text_u, text_locate(value2, (u8)(y + 6)));
}

void camera_task(void)
{
    camera = camera_wanted;
    if (data_06069E4E)
        camera = data_06069E4E;
    cameras[0].position.x = player.position.x;
    cameras[0].position.y = player.position.y;
    cameras[0].position.z = player.position.z;
    cameras[0].pitch = 0;
    cameras[0].yaw = 0x4000 - player.yaw;
    cameras[0].roll = player.pitch + player.tilt - 1536;
    cameras[0].distance = 0x8C0000;
    cameras[0].height = (player.camera_height * 30 << 2) * 2;
    slPushUnitMatrix();
    slLoadTranslate(cameras[camera].position.x, cameras[camera].position.y, cameras[camera].position.z);
    slRotY((s16)(-cameras[camera].yaw));
    slRotZ((s16)(-0x8000 - cameras[camera].roll));
    slCalcPoint(cameras[camera].distance - 0xC80000, cameras[camera].height, 0, data_06069E40);
    slPopMatrix();
}
