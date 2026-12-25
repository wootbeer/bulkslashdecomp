/* by itself: its declarations differ from the others' */
#include "stage.h"
extern u8 radar_picture_top[];
extern s8 radar_picture[];
extern void slDMAWait();
extern void slDMACopy();
extern s16 radar_dot_counts[];
extern u16 *radar_dots[];
#define radar_picture_top ((u8 *)0x60B8060)
#define radar_picture ((u8 *)0x60B8080)
void draw_radar_dots(void)
{
    u8 dots[3][2][4] = {{{0x66, 0x00, 0x66, 0x00}, {0x06, 0x60, 0x06, 0x60}}, {{0x77, 0x00, 0x77, 0x00}, {0x07, 0x70, 0x07, 0x70}}, {{0xFF, 0x00, 0xFF, 0x00}, {0x0F, 0xF0, 0x0F, 0xF0}}};
    u8 crosses[2][2][12] = {{{0x08, 0x80, 0x00, 0x88, 0x88, 0x00, 0x88, 0x88, 0x00, 0x08, 0x80, 0x00}, {0x00, 0x88, 0x00, 0x08, 0x88, 0x80, 0x08, 0x88, 0x80, 0x00, 0x88, 0x00}}, {{0x09, 0x90, 0x00, 0x99, 0x99, 0x00, 0x99, 0x99, 0x00, 0x09, 0x90, 0x00}, {0x00, 0x99, 0x00, 0x09, 0x99, 0x90, 0x09, 0x99, 0x90, 0x00, 0x99, 0x00}}};
    u8 dot_masks[2][4] = {{0, 0xFF, 0, 0xFF}, {0xF0, 0x0F, 0xF0, 0x0F}};
    u8 cross_masks[2][12] = {{0xF0, 0x0F, 0xFF, 0x00, 0x00, 0xFF, 0x00, 0x00, 0xFF, 0xF0, 0x0F, 0xFF}, {0xFF, 0x00, 0xFF, 0xF0, 0x00, 0x0F, 0xF0, 0x00, 0x0F, 0xFF, 0x00, 0xFF}};
    s32 i;
    s32 j;
    s32 k;
    s32 at;
    u16 *dot;
    u8 *line;
    u8 *to;
    u8 *from;
    u8 *mask;
  slDMAWait();
  for (i = 0; i < 5; i++)
  {
    dot = radar_dots[i];
    while ((radar_dot_counts[i]--) > 0)
    {
      at = *(dot++);
      j = 0;
      if (i < 3)
      {
        if (at & 1)
        {
          j = 4;
        }
        line = radar_picture + (at >> 1);
        from = dots[i][0] + j;
        mask = dot_masks[0] + j;
        to = line;
        *to = ((*to) & (*(mask++))) | (*(from++));
        to = line + 1;
        *to = ((*to) & (*(mask++))) | (*(from++));
        to = line + 32;
        *to = ((*to) & (*(mask++))) | (*(from++));
        to = line + 33;
        *to = ((*to) & (*(mask++))) | (*(from++));
      }
      else
      {
        at--;
        if (at & 1)
        {
          j = 12;
        }
        line = radar_picture_top + (at >> 1);
        from = crosses[i - 3][0] + j;
        mask = cross_masks[0] + j;
        for (k = 0; k < 4; k++)
        {
          to = line;
          *to = ((*to) & (*(mask++))) | (*(from++));
          to++;
          *to = ((*to) & (*(mask++))) | (*(from++));
          to++;
          *to = ((*to) & (*(mask++))) | (*(from++));
          line += 32;
        }

      }
    }

  }

  slDMACopy(radar_picture, 0x25C6F800, 2048);
}



