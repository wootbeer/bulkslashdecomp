/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern Target targets[16];
extern s16 pad_new;
extern s16 second_battle;
extern s16 stage_result;
extern s16 target;
extern s32 angles_between();
void player_face_boss(void){
    s16 angles[2];
    Vector unused;
    s32 flying;
    s16 n;
    s32 t0;
  if (!stage_result)
  {
    if (((((!player.boss_turn_frames) && (!player.transforming)) && ((pad_new & 112) != 112)) && ((n = target) >= 0)) && second_battle)
    {
      player.boss_turn_frames = 24;
    }
    if (player.boss_turn_frames)
    {
      player.boss_turn_frames--;
      n = target;
      if (n >= 0)
      {
        angles_between(&player.position, &targets[n].x, angles);
        angles[0] = 0x4000 - angles[0];
        player.yaw += ((s16) (angles[0] - player.yaw)) >> 3;
        if (player.form)
        {
          t0 = ((s16) (angles[1] - player.pitch)) >> 3;
          player.pitch = player.pitch + t0;
        }
      }
      else
      {
        player.boss_turn_frames = 0;
      }
    }
    else
    {
      flying = 0;
      if (player.form || player.transforming)
      {
        flying = 1;
      }
      if ((flying && (player.position.y >= (-0x240000))) && ((player.pitch + player.tilt) < 0))
      {
        player.pitch += (-player.pitch) >> 3;
      }
    }
  }
}

