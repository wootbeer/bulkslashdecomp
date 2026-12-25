/* by itself: its declarations differ from the others' */
#include "stage.h"

extern Player player;
extern PlayerShot player_shots[48];
extern u16 camera;
extern s32 angles_to_vector();

void pshot_jet_flame(u8 a0)
{
    if (player_shots[a0].flags > 0) {
        player_shots[a0].flags |= -32640;
        player_shots[a0].model = 697;
        player_shots[a0].color = 384;
        player_shots[a0].sprite_flags = -0x8000;
        player_shots[a0].offset.x = 0;
        player_shots[a0].offset.y = -0x40000;
        player_shots[a0].sprite_scale = 0x10000;
        player_shots[a0].hidden = 1;
        player_shots[a0].work[0] = 0;
        player_shots[a0].work[1] = 0x1000;
    } else {
        player_shots[a0].position.x = player.position.x;
        player_shots[a0].position.y = player.position.y;
        player_shots[a0].position.z = player.position.z;
        player_shots[a0].hidden = 1;
        if (camera <= 1 && player.form && !player.transforming) {
            player_shots[a0].hidden = 0;
            angles_to_vector(0, player.unknown_A4 * 384 + 0x4000, 0xC0000, &player_shots[a0].offset);
            player_shots[a0].offset.x = -(player_shots[a0].offset.x * 2);
            player_shots[a0].offset.z = -0x20000;
        }
        if (player_shots[a0].work[0]) {
            player_shots[a0].step = 1;
            player_shots[a0].age = 1;
            player_shots[a0].model = 683;
            player_shots[a0].frame = 0;
            player_shots[a0].sprite_scale = 0x10000;
            player_shots[a0].work[0] = 0;
        }
        if (!player_shots[a0].step)
            player_shots[a0].frame ^= 1;
        else {
            player_shots[a0].sprite_scale += 0x2000;
            player_shots[a0].sprite_angle += 2048;
            if (!(player_shots[a0].age & 1)) {
                player_shots[a0].frame++;
                if (player_shots[a0].frame > 3) {
                    player_shots[a0].step = 0;
                    player_shots[a0].model = 697;
                    player_shots[a0].frame = 0;
                    player_shots[a0].sprite_scale = 0x10000;
                    player_shots[a0].sprite_angle = 0;
                }
            }
        }
    }
}
