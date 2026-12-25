/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
extern s8 line_priorities[]; extern struct { s16 f0,f2,f4; s16 pad[7]; s16 f20; s16 pad2[8]; s16 f38,f40,f42,f44; } navigator_on; extern s16 data_0605A6C4;
void start_line(s16 a0, s16 a1)
{
    navigator_on.f38 = navigator_on.f40;
    navigator_on.f40 = a0;
    navigator_on.f44 = a1;
    navigator_on.f42 = line_priorities[a0] >= 0 ? line_priorities[a0] : -line_priorities[a0];
    navigator_on.f2 = navigator_on.f4 = 0;
    if (a0)
        navigator_on.f20 = 1;
    else
        data_0605A6C4 = -1;
}
