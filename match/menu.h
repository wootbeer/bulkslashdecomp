/* What the title, select, ranking and ending programs share */
#include "game.h"

typedef struct {
    s16 flags;                      /* 1 in use, 2 root, 4 child, 0x8000 drawn */
    s16 draw_flags;                 /* 0x300: how the sprite is drawn */
    s16 kind;
    s16 step;
    Vector position;
    Vector speed;
    Vector offset;
    Vector scale;
    Point middle;
    s16 turn_order;
    Angles angle;
    s8 parts, root, before, after, index, parent;
    s16 hidden;
    s16 model;
    s16 frame;
    s16 sprite_flags;
    s16 color;
    s16 sprite_angle;
    FIXED sprite_scale;
    s16 argument;
    s16 unknown_5E;
    Matrix matrix;
    s16 work[8];
} Part; /* parts[64] */
