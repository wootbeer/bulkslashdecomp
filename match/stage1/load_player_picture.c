/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s32 f0; u16 f4; s16 f6; s16 f8; u8 pad0[2]; } Of_data_06059170;
extern Of_data_06059170 data_06059170[];
extern Player player;
extern u8 VDP1_VRAM[];
extern s32 data_06059144;
void load_player_picture(void){
    s32 at;
    s32 zero = 0;
    u16 kind;
    u16 n;
    u16 count;
    u16 word;
    u16 m;
    u16 *shown;
    u16 *to;
    u16 *from;
  if (player.model != player.unknown_BC)
  {
    player.unknown_BC = player.model;
    kind = (player.model >= 0) ? (player.model) : (-player.model);
    shown = data_06059144;
    player.unknown_A6 = (player.unknown_A6 + 1) & 1;
    if (player.unknown_A6)
      at = 0xF600;
    else
      at = 0xEE00;
    if (player.unknown_A6)
    {
      shown += 4;
    }
    shown[2] = at;
    *shown = data_06059170[kind].f6;
    shown[1] = (u16) data_06059170[kind].f8;
    shown[1] *= 2;
    shown[3] = *(s16 *)shown << 5 | shown[1];
    to = ((u8 *) VDP1_VRAM) + (at * 8);
    from = data_06059170[kind].f0 | 0x20000000;
    count = data_06059170[kind].f4;
    do
    {
      word = *(from++);
      for (m = word >> 8; m; m--)
      {
        *to = zero;
        to++;
      }

      n = word & 255;
      while (n)
      {
        *(to++) = *(from++);
        n--;
      }

      count--;
    }
    while (count);
  }
}

