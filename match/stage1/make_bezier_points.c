/* by itself: its declarations differ from the others' */
#include "stage.h"
#include "stage.h"

extern Player player;
extern PlayerShot player_shots[48];
extern s32 angles_to_direction();
extern void slBezier();
extern s32 slDivFX();
extern s32 slMulFX();
extern u32 slSquart();
void make_bezier_points(s32 first, Vector *points)
{
    Vector path[16];
    Vector way;
    Vector unused;
    s32 i;
    s32 shot;
    s32 far;
    s32 t;
    s32 step;
    s8 after;
  i = 0;
  shot = first;
  do
  {
    path[i].x = player_shots[shot].position.x;
    path[i].y = player_shots[shot].position.y;
    path[i].z = player_shots[shot].position.z;
    i += 3;
    shot = player_shots[shot].after;
  }
  while (shot >= 0);
  path[i].x = (path[i - 3].x * 2) - path[i - 6].x;
  path[i].y = (path[i - 3].y * 2) - path[i - 6].y;
  path[i].z = (path[i - 3].z * 2) - path[i - 6].z;
  angles_to_direction(0x4000 - player.yaw, player.pitch + player.tilt, &way);
  i = 0;
  shot = first;
  for (;;)
  {
    far = ((path[i].x - path[i + 3].x) >> 16) * ((path[i].x - path[i + 3].x) >> 16);
    far += ((path[i].y - path[i + 3].y) >> 16) * ((path[i].y - path[i + 3].y) >> 16);
    far = slSquart(far += ((path[i].z - path[i + 3].z) >> 16) * ((path[i].z - path[i + 3].z) >> 16)) << 16;
    far >>= 1;
    after = player_shots[shot].after;
    if ((after >= 0) && (player_shots[after].work[0] < 0))
    {
      far >>= 1;
    }
    path[i + 1].x = slMulFX(way.x, far) + path[i].x;
    path[i + 1].y = slMulFX(way.y, far) + path[i].y;
    path[i + 1].z = slMulFX(way.z, far) + path[i].z;
    way.x = path[i + 6].x - path[i].x;
    t = (way.x >> 16) * (way.x >> 16);
    way.y = path[i + 6].y - path[i].y;
    t += (way.y >> 16) * (way.y >> 16);
    way.z = path[i + 6].z - path[i].z;
    t = slSquart(t += (way.z >> 16) * (way.z >> 16)) << 16;
    way.x = slDivFX(t, way.x);
    way.y = slDivFX(t, way.y);
    way.z = slDivFX(t, way.z);
    t = -far;
    path[i + 2].x = slMulFX(way.x, t) + path[i + 3].x;
    path[i + 2].y = slMulFX(way.y, t) + path[i + 3].y;
    path[i + 2].z = slMulFX(way.z, t) + path[i + 3].z;
    shot = player_shots[shot].after;
    i += 3;
    if (shot < 0)
    {
      break;
    }
  }
  step = 0x2000;
  for (shot = 0; shot <= 12; shot += 3)
  {
    far = step;
    for (i = 0; i < 8; i++)
    {
      slBezier(&path[shot], &path[shot + 1], &path[shot + 2], &path[shot + 3], far, points);
      far += step;
      points++;
    }
  }
}
