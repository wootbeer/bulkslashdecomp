/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern s32 __addsf3();
extern s32 __divsf3();
extern s32 __fixsfsi();
extern s32 __fixunssfsi();
extern s32 __floatsisf();
extern s32 __mulsf3();
extern u32 slSquart();
void direction_to_player(Vector *a0, Vector *a1){
    float v[3];
    u32 far;

    v[0] = player.position.x - a0->x >> 16;
    v[1] = player.position.y - a0->y >> 16;
    v[2] = player.position.z - a0->z >> 16;
    far = slSquart((u32)(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
    a1->x = v[0] / far * 65536.0f;
    a1->y = v[1] / far * 65536.0f;
    a1->z = v[2] / far * 65536.0f;
}

