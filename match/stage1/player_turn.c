/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
void player_turn(s16 a0, s16 a1){

  if (a0)
  {
    if ((player.unknown_D8[7] * a0) < 0)
    {
      player.unknown_D8[7] = ((u32) player.unknown_D8[7]) >> 2;
    }
    if (a0 > player.unknown_D8[7])
    {
      player.unknown_D8[7] += 144;
      if (a0 < player.unknown_D8[7])
      {
        player.unknown_D8[7] = a0;
      }
    }
    else
    {
      player.unknown_D8[7] -= 144;
      if (a0 > player.unknown_D8[7])
      {
        player.unknown_D8[7] = a0;
      }
    }
  }
  else
  {
    if (player.unknown_D8[7] > 0)
    {
      player.unknown_D8[7] = ((player.unknown_D8[7] - 144) < 0) ? (0) : (player.unknown_D8[7] - 144);
    }
    else
    {
      player.unknown_D8[7] = ((player.unknown_D8[7] + 144) > 0) ? (0) : (player.unknown_D8[7] + 144);
    }
  }
  player.yaw -= player.unknown_D8[7];
  if (a1)
  {
    if (player.camera_height < 0x2000)
    {
      player.camera_height += a1 << 8;
      if (player.camera_height > 0x2000)
      {
        player.camera_height = 0x2000;
      }
    }
    else
    {
      if (player.camera_height > 0x2000)
      {
        player.camera_height -= a1 << 8;
      }
      if (player.camera_height < 0x2000)
      {
        player.camera_height = 0x2000;
      }
    }
    player.unknown_D8[8] = 0;
    player.tilt = (-((0x2000 - player.camera_height) * 0x2AAA)) >> 13;
  }
}

