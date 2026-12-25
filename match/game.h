/* What the C in match/ shares. Variables and routines have their names from decomp/symbols.txt. */
typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef s32 FIXED;                  /* 16.16 */
typedef s16 ANGLE;                  /* 65536 to a turn */
typedef struct {
    FIXED x, y, z;                  /* up is negative y */
} Vector;
typedef struct {
    ANGLE x, y, z;
} Angles;
typedef struct {
    s16 x, y, z;
} Point;
typedef struct {
    FIXED m[3][3];
    Vector place;                   /* in the world */
} Matrix;

typedef struct { u8 name[12], comment[11], language; u32 date, size; u16 blocks; } BackupFile;
typedef struct { s32 score; s8 stage, navigator, name[4]; } Ranking;
typedef struct { s16 status, device; u16 partition; s16 used; } SaveFile;
typedef struct { s32 start, sectors, size, samples; } Voice;
