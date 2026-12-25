/* The things in a stage. The comment after a struct's name says which variables are of it: tools/draft.py reads it. */
#include "game.h"

typedef struct {
    s16 flags;                      /* 1 in use, 2 root, 4 child, 0x8000 drawn, 0x80 sprite, 0x10 parts share damage */
    s16 hit;                        /* 0x80 by the player, 0x8000 by a shot of the player's, 0x4000 by an enemy's, 0x100 off screen */
    s16 matrix_flags;
    s16 hit_by;                     /* what can hit it */
    u16 kind;
    s16 number;                     /* in the stage's map; 0x8000 keeps it */
    u8 damage_type;
    u8 shape;                       /* 0 ball, 1 and 2 cylinder */
    u16 radius;
    u16 height;
    s16 step;                       /* its own state */
    Vector position;
    Vector speed;
    Vector offset;
    Vector hit_from;
    Vector scale;
    Point middle;
    u16 turn_order;
    Angles angle;
    u8 parts;
    u8 root;
    s8 before, after;         /* -1 none */
    u8 index;                       /* its own number in the chain */
    u8 parent;
    s16 hidden;
    u16 model;                      /* or picture */
    u16 frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 life;
    u16 points;
    u16 age;
    u16 unknown_7A;
    s16 argument;
    u16 damage;                     /* that it does */
    Matrix matrix;
    s16 work[32];
} Object; /* objects[112] */

/* The same with the axes as arrays, for the few routines that go by the number of an axis */
typedef struct {
    s16 flags;
    s16 hit;
    s16 matrix_flags;
    s16 hit_by;
    u16 kind;
    s16 number;
    u8 damage_type;
    u8 shape;
    u16 radius;
    u16 height;
    s16 step;
    FIXED position[3];
    FIXED speed[3];
    FIXED offset[3];
    FIXED hit_from[3];
    FIXED scale[3];
    s16 middle[3];
    u16 turn_order;
    ANGLE angle[3];
    u8 parts;
    u8 root;
    s8 before, after;
    u8 index;
    u8 parent;
    s16 hidden;
    u16 model;
    u16 frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 life;
    u16 points;
    u16 age;
    u16 unknown_7A;
    s16 argument;
    u16 damage;
    Matrix matrix;
    s16 work[32];
} ObjectAxes;

typedef struct {
    s16 flags;
    s16 hit;
    s16 hits;                       /* 0x80 the player, 0x8000 can be shot down */
    u16 kind;
    u8 damage_type;
    u16 radius;
    Vector position;
    Vector speed;
    Vector offset;
    Vector scale;
    u16 turn_order;
    Angles angle;
    u16 model;
    u16 frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 step;
    s16 damage;
    s16 argument;
    u16 age;
    u16 hidden;
    s16 work[9];
} Shot; /* shots[64] */

typedef struct {
    s16 flags;
    s16 hit;
    s16 matrix_flags;
    s16 hits;                       /* what it can hit */
    u16 kind;
    u16 radius;
    Vector position;
    Vector speed;
    Vector offset;
    u16 turn_order;
    Angles angle;
    Vector scale;
    FIXED sprite_scale;
    u8 parts;
    u8 root;
    s8 before, after;
    u8 index;
    u8 parent;
    u16 model;
    u16 frame;
    u16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    s16 step;
    s16 damage;
    s16 argument;
    u16 age;
    u16 swing_frames;
    u16 hidden;
    Matrix matrix;
    s16 work[6];
    s16 target;                     /* the object a homing shot follows */
    s16 more_work[7];
} PlayerShot; /* player_shots[48] */

typedef struct {
    s16 flags;
    s16 hit;
    s16 matrix_flags;
    s16 hits;
    u16 kind;
    u16 radius;
    FIXED position[3];
    FIXED speed[3];
    FIXED offset[3];
    u16 turn_order;
    ANGLE angle[3];
    FIXED scale[3];
    FIXED sprite_scale;
    u8 parts;
    u8 root;
    s8 before, after;
    u8 index;
    u8 parent;
    u16 model;
    u16 frame;
    u16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    s16 step;
    s16 damage;
    s16 argument;
    u16 age;
    u16 swing_frames;
    u16 hidden;
    Matrix matrix;
    s16 work[6];
    s16 target;
    s16 more_work[7];
} PlayerShotAxes;

typedef struct {
    s16 flags;
    u16 age;
    Vector position;
    Vector scale;
    Angles angle;
    u8 kind;
    u8 unknown_23;
    u8 unknown_24;
    s8 next;
    s16 argument;
} Spark; /* sparks[124] */

typedef struct {
    u16 column, row, length;
    u16 unknown_06;
    u16 color;
    s32 amount;                     /* 0x10000 is all of it */
} Gauge; /* given to draw_gauge as it is */

typedef struct {
    s16 flags;
    s16 age;
    Vector position;
    FIXED speed;
    ANGLE angle;
    u16 color;
    u16 picture;
    s16 unknown_1A;
} WeatherPart; /* weather[146] */

typedef struct {
    s16 flags, age;
    FIXED position[3];
    s16 unknown_10[6];
} WeatherAxes;

typedef struct {
    s16 flags;
    s16 hit;
    s16 unknown_04, unknown_06;
    Vector position;
    Vector old_position;
    Vector speed;
    Vector wanted_speed;
    Vector unknown_38;
    Vector push;                    /* out of walls */
    s32 unknown_50, unknown_54;
    s32 kick_back;
    s32 acceleration;
    s32 unknown_60;
    s32 speed_shown;                /* at most 999 */
    s32 throttle;                   /* to 0x100000 */
    s32 unknown_6C;
    s32 points;                     /* to add */
    ANGLE pitch, yaw, roll, tilt, flight_lag;
    s16 camera_height;              /* to 0x4000 */
    u16 on_ground;
    u16 in_air;
    u16 jump;
    s16 state;                      /* 0 normal, 1 and 2 sword, 4 destroyed */
    u16 radius;
    u16 form;                       /* 0 robot, 1 plane */
    u16 charge;
    s16 charge_ended;
    s16 transforming;
    s16 unknown_92;
    s16 energy_change;
    u16 unknown_96;
    s16 weapon_wanted;               /* and 1 */
    s16 weapon;                     /* 0 to 3 */
    s16 unknown_9C;
    s16 sword_frames;
    s16 weapon_energy;              /* at most 780 */
    s16 pitch_turn, yaw_turn;
    u16 unknown_A6;
    u16 animation;
    s16 unknown_AA;
    u16 frames;
    s16 unknown_AE;
    s16 frame;
    s16 unknown_B2, unknown_B4;
    s16 model;
    s16 held_picture, held_frames;
    s16 unknown_BC, unknown_BE;
    u8 hidden;
    s8 hit_flash;
    u8 taps, tap_frames;
    s8 blink;                       /* after a hit */
    u8 homing_shots;                /* on their way */
    s16 sword_shot, jet_flame_shot; /* their numbers */
    s16 damage_type;                /* of the last hit */
    s16 unknown_CC;
    s8 unknown_CE, unknown_CF;
    u8 unknown_D0;
    u8 boss_turn_frames;
    u8 shot_wait, unknown_D3;
    u8 throttle_wait, unknown_D5;
    s16 next_form;
    s16 unknown_D8[13];
    s16 destroyed;
    s16 shooting_frames;
} Player; /* player */

typedef struct {
    Vector position;
    ANGLE pitch, yaw, roll;
    s16 unknown_12;
    FIXED distance, height;
} Camera; /* cameras[4] */

typedef struct {
    s16 on;
    u16 number;
    FIXED x;
    s32 unknown_08;
    FIXED z;
    s16 map_x, map_y;
} Target; /* targets[16] */

extern volatile s16 slave_steps;
extern s16 *height_map;
extern u16 text_screen[];

/* for what can hit what: lists of numbers, -1 ends them; the first is in the last element */
extern s8 next_harmful_shot[65];
extern s8 next_target_shot[65];
extern s8 next_solid_object[113];
extern s8 next_target_object[113];
extern s8 next_fragile_object[113];
extern s8 next_striking_shot[49];

typedef struct { s16 parent, matrix_flags, life, turn_order, shape, radius, height, model, points; } ArmBossPart;
typedef struct { s16 x, y, z, argument; } Blast;
typedef struct { s32 x[3]; } Block12;
typedef struct { s32 x[4]; } Block16;
typedef struct { s16 step, unknown_2, count, energy; s32 time_left, time_points, energy_points, total; } Bonus;
typedef struct { s16 x, y, width, height; u16 *text; } Box;
typedef struct { s16 character; s8 from_x, from_y, to_x, to_y, x; u8 y; s8 next_x, next_y; } FlyingCharacter;
typedef struct { s16 x, z, angle; } GiantStart;
typedef struct { s16 count, unknown_02, x, z; struct { s16 x, y, z, number; } buildings[15]; } MapPart;
typedef struct { s16 x, height, z; u16 kind; } PlacedBuilding;
typedef struct { u16 count; s16 number, x, z; PlacedBuilding buildings[15]; } MapSquare;
typedef struct { s16 on, frames, moves, unknown_06, voice, who, level, unknown_0E; s32 silence; s16 dim, face, lit, posing, pose, pose_frame, pose_frames, pose_wait, pose_delay, last_line, line, line_priority, line_choice, asked, asked_priority, asked_choice, said, said_priority, said_choice, blinks, unknown_3C, warnings, chatter; } Navigator;
typedef struct { s16 x, y, z; } PartPlace;
typedef struct { Vector position; s16 pitch, angle, roll; u16 on; s16 unknown_14, unknown_16; } PlayerWarp;
typedef struct { s16 x, y, z; ANGLE angle_x, angle_y, angle_z; } Pose;
typedef struct { s16 width, height, depth; } Size;
typedef struct { s32 score; u32 played, as_robot, as_plane, hits; s16 unknown_14[2], level, navigator; } StageLog;
