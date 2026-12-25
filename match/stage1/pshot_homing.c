/* by itself: its declarations differ from the others' */
#include "stage.h"
#include "stage.h"

extern Object objects[112];
extern Player player;
extern PlayerShot player_shots[48];
extern Spark sparks[124];
extern u16 target;
extern s32 angles_to_vector();
extern s32 ask_player_shot_blast();
extern s32 check_map();
extern s32 direction_to_angles();
extern s32 free_player_shot();
extern s32 free_spark();
extern void move_player_shot();
extern s32 new_spark();
extern void pshot_angles_between();
extern s32 pshot_distance();
extern void rotate_by_player();
extern s32 slCos();
extern s32 slMulFX();
extern s32 slSin();
extern s32 slSquartFX();
extern s32 sound_play_at();
extern s32 turn_angle();
void pshot_homing(u8 n)
{
    Vector d;
    s16 sides[8] = {14, -14, 16, -16, 12, -12, 0, 0};
    s16 heights[8] = {-32, -32, -20, -20, -8, -8, 0, 0};
    s16 yaws[8] = {-3072, 3072, -0x1200, 0x1200, -3584, 3584, 0, 0};
    s16 pitches[8] = {0x1000, 0x1000, 1536, 1536, -1792, -1792, -0x1000, -0x1000};
    s8 sizes[24] = {5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 1, 0, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 1, 0};
    s32 i;
    s32 other;
    s32 done;
    s32 next;
    s32 spark;
    s32 size;
    s16 angle;
    u32 t0;
  if (player_shots[n].flags > 0)
  {
    player_shots[n].flags |= -0x8000;
    player_shots[n].hits = player_shots[n].hits;
    player_shots[n].radius = 24;
    player_shots[n].model = 8;
    player_shots[n].turn_order = 13;
    player_shots[n].offset.y = -0x20000;
    player_shots[n].scale.x = (player_shots[n].scale.y = (player_shots[n].scale.z = 0x20000));
    player_shots[n].target = 112;
    player_shots[n].damage = 1;
    player_shots[n].age = 1;
    player_shots[n].argument &= 7;
    player_shots[n].swing_frames = player_shots[n].argument;
    player_shots[n].more_work[5] = player_shots[n].argument * 2;
    player_shots[n].step = 0;
    player_shots[n].more_work[3] = 512;
    player_shots[n].work[4] = (player_shots[n].work[5] = 0);
    player_shots[n].work[1] = n;
    player_shots[n].more_work[0] = 11;
    player_shots[n].more_work[4] = -1;
    player_shots[n].more_work[6] = -1;
  }
  done = 0;
  switch (player_shots[n].step)
  {
    case 3:
      size = player_shots[n].scale.x;
      size -= 0x4000;
      player_shots[n].scale.x = (player_shots[n].scale.y = (player_shots[n].scale.z = size));
      if (player_shots[n].age > 7)
    {
      done = -2;
    }
      break;
    case 1:
      if ((--player_shots[n].more_work[5]) < 0)
    {
      player_shots[n].hits |= -0x7F80;
      player_shots[n].work[0] = 0x1000;
      player_shots[n].work[4] = player_shots[n].angle.y;
      player_shots[n].work[5] = player_shots[n].angle.z;
      player_shots[n].age = 0xFFFF;
      player_shots[n].step++;
      sound_play_at(9, &player_shots[n].position);
      spark = player_shots[n].more_work[4];
      if (spark >= 0)
      {
        sparks[spark].scale.z = -0x10000;
      }
      break;
    }
    case 0:
      if (player_shots[n].age <= 16)
    {
      angle = player_shots[n].age * 1024;
      player_shots[n].speed.y = slSin(angle) * 16;
      player_shots[n].speed.x = (0x10000 - slCos(angle)) * 16;
      if (player_shots[n].argument & 1)
      {
        player_shots[n].speed.x = -player_shots[n].speed.x;
      }
      player_shots[n].speed.z = 0;
      if (player_shots[n].age == 16)
      {
        player_shots[n].more_work[1] = ((u32) player_shots[n].speed.x) >> 16;
        player_shots[n].more_work[2] = ((u32) player_shots[n].speed.y) >> 16;
      }
    }
    else
    {
      if (player_shots[n].age <= 32)
      {
        size = (player_shots[n].age - 16) * 0x1000;
        player_shots[n].speed.x = (size * sides[player_shots[n].argument]) + (player_shots[n].more_work[1] * 0x10000);
        player_shots[n].speed.y = (size * heights[player_shots[n].argument]) + (player_shots[n].more_work[2] * 0x10000);
        player_shots[n].speed.z = 0;
        player_shots[n].work[4] = ((u32) (yaws[player_shots[n].argument] * size)) >> 16;
        player_shots[n].work[5] = ((u32) (pitches[player_shots[n].argument] * size)) >> 16;
      }
    }
      player_shots[n].angle.y = (player_shots[n].angle.z = 0);
      rotate_by_player(&player_shots[n].speed, &player_shots[n].position);
      player_shots[n].position.x += player.old_position.x;
      player_shots[n].position.y += player.old_position.y;
      player_shots[n].position.z += player.old_position.z;
      player_shots[n].angle.y = (player_shots[n].work[4] - player.yaw) + 0x4000;
      player_shots[n].angle.z = (player_shots[n].work[5] + player.pitch) + player.tilt;
      if (player_shots[n].swing_frames & 7)
    {
      spark = player_shots[n].more_work[4];
      other = player_shots[n].target;
      if (((u16) other) <= 111)
      {
        if (spark < 0)
        {
          spark = new_spark(1, &objects[other].position, 0, 0);
        }
        if (spark >= 0)
        {
          sparks[spark].argument = other;
        }
      }
      else
      {
        if (spark >= 0)
        {
          free_spark(spark);
        }
        spark = -1;
      }
      player_shots[n].more_work[4] = spark;
    }
    else
    {
      player_shots[n].target = -1;
    }
      if ((!player_shots[n].step) && player.charge_ended)
    {
      if (player.charge_ended > 0)
      {
        player_shots[n].step = 1;
      }
      else
      {
        player_shots[n].step = 3;
        player_shots[n].age = 0;
        if (player_shots[n].more_work[4] >= 0)
        {
          free_spark(player_shots[n].more_work[4]);
          player_shots[n].more_work[4] = -1;
        }
        player_shots[n].target = 112;
      }
    }
      break;
    case 2:
      if (player_shots[n].age <= 79)
    {
      if (!(player_shots[n].age & 3))
      {
        other = player_shots[n].target;
        if (((u16) other) <= 111)
        {
          spark = player_shots[n].more_work[4];
          if (spark < 0)
          {
            spark = new_spark(1, &objects[other].position, 0, 0);
          }
          if (spark >= 0)
          {
            sparks[spark].argument = other;
            sparks[spark].scale.z = -0x10000;
            player_shots[n].more_work[4] = spark;
          }
          if (objects[other].life > 0)
          {
            if ((player_shots[n].more_work[3] <= 2047) && (pshot_distance(&player_shots[n].position, &objects[other].matrix.place) <= 0xFFFFFF))
            {
              player_shots[n].more_work[3] += 128;
            }
            pshot_angles_between(&player_shots[n].position, &objects[other].matrix.place, &player_shots[n].work[4]);
            player_shots[n].work[4] += player_shots[n].more_work[1];
            player_shots[n].work[5] += player_shots[n].more_work[2];
          }
          else
          {
            player_shots[n].age = 256;
          }
        }
      }
      if (((u16) player_shots[n].target) > 111)
      {
        if (player_shots[n].target < 0)
        {
          player_shots[n].target = 112;
        }
        else
        {
          if (!((player_shots[n].age + n) & 3))
          {
            player_shots[n].target = -1;
          }
        }
      }
    }
    else
    {
      if (player_shots[n].work[0] <= 0x2FFF)
      {
        player_shots[n].work[0] += 512;
      }
      player_shots[n].target = 112;
    }
      size = abs((u16) (player_shots[n].work[4] - player_shots[n].angle.y));
      player_shots[n].angle.y = turn_angle(player_shots[n].angle.y, player_shots[n].work[4], player_shots[n].more_work[3]);
      size += abs((u16) (player_shots[n].work[5] - player_shots[n].angle.z));
      player_shots[n].angle.z = turn_angle(player_shots[n].angle.z, player_shots[n].work[5], player_shots[n].more_work[3]);
      if (player_shots[n].age <= 255)
    {
      if (size <= 0x1FFF)
      {
        if (player_shots[n].work[0] <= 0x1FFF)
        {
          player_shots[n].work[0] += 144;
        }
      }
      else
      {
        if ((player_shots[n].age <= 127) && (player_shots[n].work[0] > 2048))
        {
          player_shots[n].work[0] -= 128;
        }
      }
    }
      angles_to_vector(player_shots[n].angle.y, player_shots[n].angle.z, player_shots[n].work[0] * 256, &player_shots[n].speed);
      next = player_shots[n].more_work[6];
      if (next >= 0)
    {
      if (!(player_shots[n].age & 1))
      {
        spark = (t0 = -player_shots[n].more_work[0]);
        spark += 11;
        for (i = 0; i <= 11; i++)
        {
          if (i == player_shots[n].more_work[0])
          {
            sparks[next].position.x = player_shots[n].position.x;
            sparks[next].position.y = player_shots[n].position.y;
            sparks[next].position.z = player_shots[n].position.z;
            sparks[next].flags &= -17;
            other = player_shots[n].work[1];
            d.x = sparks[other].position.x - sparks[next].position.x;
            d.y = sparks[other].position.y - sparks[next].position.y;
            d.z = sparks[other].position.z - sparks[next].position.z;
            direction_to_angles(&d, &sparks[next].angle.y);
            size = slMulFX(d.x, d.x);
            size += slMulFX(d.y, d.y);
            sparks[next].scale.x = slSquartFX(slMulFX(d.z, d.z) + size);
            player_shots[n].work[1] = next;
          }
do {
do {
          sparks[next].unknown_24 = sizes[i + spark] + 18;
          next = sparks[next].next;
} while (0);
} while (0);
        }
        player_shots[n].more_work[0]++;
        if (player_shots[n].more_work[0] > 11)
        {
          player_shots[n].more_work[0] = 0;
        }
      }
      other = 0;
    }
    else
    {
      player_shots[n].more_work[6] = new_spark(0, &player_shots[n].position, 0, 0);
      player_shots[n].work[1] = player_shots[n].more_work[6];
      other = 1;
    }
      move_player_shot(n);
      if (check_map(&player_shots[n].position) || (player_shots[n].hit & 0x8080))
    {
      ask_player_shot_blast(&player_shots[n].position, 0x2F00);
      done = -2;
    }
      if ((player_shots[n].more_work[4] >= 0) && (((u16) player_shots[n].target) > 111))
    {
      free_spark(player_shots[n].more_work[4]);
      player_shots[n].more_work[4] = -1;
    }
      break;
  }
  player_shots[n].angle.x += 0x1000;
  if (((abs(player_shots[n].position.x - player.position.x) > 0x5000000) || (abs(player_shots[n].position.y - player.position.y) > 0x6000000)) || (abs(player_shots[n].position.z - player.position.z) > 0x5000000))
  {
    done = -2;
  }
  if (done < 0)
  {
    if (player_shots[n].more_work[6] >= 0)
    {
      if (other)
      {
        free_spark(player_shots[n].more_work[6]);
      }
      else
      {
        sparks[player_shots[n].more_work[6]].argument = 0;
      }
    }
    if (player_shots[n].more_work[4] >= 0)
    {
      free_spark(player_shots[n].more_work[4]);
    }
    free_player_shot(n);
  }
  player_shots[n].swing_frames++;
}




