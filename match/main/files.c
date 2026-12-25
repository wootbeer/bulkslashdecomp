#include "game.h"
#include "gfs.h"

#define SECTOR 2048

/* A section of an overlay file */
typedef struct {
    int first;                  /* sector */
    int sectors;
    void *to;
    int unused;
} Section;

extern GfsHn data_06023530;     /* the overlay's file, open */
extern Section data_06023640[]; /* its sections */
extern int ram_060B8000[];      /* where its first sector is read */
extern s16 data_0602343C, data_06023616;
extern void slSynch(void);

typedef struct {
    int type;
    int max;
    void *names;
} DirTable;

extern DirTable data_060235F0;
extern char data_06022090[], data_06022520[];
extern int data_060235EC, data_060235D4, data_0602353C;
extern void (*BIOS_EXIT_TO_CDPLAYER)(void);
extern int GFS_Init(int max, void *work, DirTable *dir);
extern void GFS_SetErrFunc(void (*f)(void *, int), void *object);
extern int sub_0601D796(int x, int y);  /* where a place on the text screen is */
extern void sub_0601D7CC(char *text, int at);

void file_error(void *object, int error)
{
    if (error == -23)
        BIOS_EXIT_TO_CDPLAYER();
}

void init_files(void)
{
    data_060235F0.type = 1;
    data_060235F0.names = data_06022090;
    data_060235F0.max = 48;
    if (GFS_Init(4, data_06022520, &data_060235F0) < 0) {
        sub_0601D7CC("Error File Open", sub_0601D796(9, 3));
        return;
    }
    GFS_SetErrFunc(file_error, 0);
    data_06023530 = 0;
    data_060235EC = 0;
    data_060235D4 = 0;
    data_0602353C = 0;
    data_0602343C = data_06023616 = 0;
}

void sub_060043B8(GfsHn gfs, int read, int trans)
{
    GFS_SetTmode(gfs, 1);
    GFS_SetReadPara(gfs, read / SECTOR);
    GFS_SetTransPara(gfs, trans / SECTOR);
}

void sub_06004420(GfsHn gfs, int read, int trans)
{
    GFS_SetTmode(gfs, 3);
    GFS_SetReadPara(gfs, read / SECTOR);
    GFS_SetTransPara(gfs, trans / SECTOR);
}

GfsHn open_file(char *name)
{
    GfsHn gfs;

    do
        gfs = GFS_Open(GFS_NameToId(name));
    while (gfs == 0);
    GFS_SetGmode(gfs, 0);
    return gfs;
}

GfsHn close_file(GfsHn gfs)
{
    int mode, sectors;

    if (gfs) {
        while (GFS_NwStop(gfs) < 0)
            ;
        do {
            GFS_NwExecOne(gfs);
            GFS_NwGetStat(gfs, &mode, &sectors);
        } while (mode);
        GFS_Close(gfs);
    }
    return 0;
}

void load_file(char *name, void *to)
{
    while (GFS_Load(GFS_NameToId(name), 0, to, -1) < 0)
        ;
}

int sub_06004570(GfsHn gfs, Section *s)
{
    while (GFS_Seek(gfs, s->first, 0) < 0)
        ;
    while (GFS_Fread(gfs, s->sectors, s->to, s->sectors * SECTOR) < 0)
        ;
    return 0;
}

int sub_060045C0(GfsHn gfs, Section *s)
{
    while (GFS_Fread(gfs, s->sectors, s->to, s->sectors * SECTOR) < 0)
        ;
    return 0;
}

/* count: how many sections, 0 for all; below 0 it reads only the list */
void load_overlay(char *name, s8 count)
{
    int i, n, sectors;
    int *p;

    while ((data_06023530 = open_file(name)) == 0)
        slSynch();
    sub_060043B8(data_06023530, 0x100000, 0x100000);
    while (GFS_Fread(data_06023530, 1, ram_060B8000, 2 * SECTOR) < 0)
        ;
    sectors = 0;
    n = 0;
    p = ram_060B8000;
    while (*p > 0) {
        data_06023640[n].first = *p++;
        data_06023640[n].sectors = *p++;
        data_06023640[n].to = (void *)*p++;
        sectors += data_06023640[n].sectors;
        p++;
        n++;
    }
    if (count >= 0) {
        while (GFS_Seek(data_06023530, 1, 0) < 0)
            ;
        while (GFS_NwCdRead(data_06023530, sectors + 1) < 0)
            ;
        if (count != 0 && n > count)
            n = count;
        for (i = 0; i < n; i++) {
            sub_060045C0(data_06023530, &data_06023640[i]);
            slSynch();
        }
        data_06023530 = close_file(data_06023530);
        slSynch();
    }
}

void sub_06004724(u8 i)
{
    if (data_06023530)
        sub_06004570(data_06023530, &data_06023640[i]);
}

/* The background loader: a section comes 8 sectors at a time while the game goes on */
#define PART (8 * SECTOR)
#define BUFFER ((void *)0x260BA000)

extern s16 data_06023F3A, data_06023F12;    /* the music needs the CD */
extern char *data_06022514;                 /* where the next part goes */
extern int data_06023568;                   /* bytes left */
extern Section data_06023630[];             /* sections - 1 */
extern void sub_0601D7E8(void *from, void *to, int size);
extern void sub_0601D76C(void);

int sub_06004754(Section *s)
{
    if (data_06023F3A || data_06023F12 || data_0602343C)
        return -1;
    if (data_06023530) {
        data_06022514 = s->to;
        data_06023568 = s->sectors * SECTOR;
        while (GFS_Seek(data_06023530, s->first, 0) < 0)
            ;
        while (GFS_NwCdRead(data_06023530, s->sectors + 4) < 0)
            ;
        while (GFS_NwFread(data_06023530, 8, BUFFER, PART))
            ;
        data_0602343C = 1;
    }
    return 0;
}

int sub_06004814(int i)
{
    return sub_06004754(&data_06023640[i]);
}

int sub_06004838(int i)
{
    if (data_06023616 || data_06023F3A || data_06023F12)
        return -1;
    data_06023616 = i + 1;
    return 0;
}

int sub_06004874(void)
{
    int mode, size;

    if (data_06023530 && data_0602343C) {
        GFS_NwExecOne(data_06023530);
        GFS_NwGetStat(data_06023530, &mode, &size);
        if (mode == 0) {
            mode = 1;
            size = data_06023568;
        }
        if (mode == 1) {
            mode = PART;
            if (mode > data_06023568)
                mode = data_06023568;
            if (size >= mode) {
                sub_0601D7E8(BUFFER, data_06022514, mode);
                data_06023568 -= mode;
                data_06022514 += mode;
                if (data_06023568 > 0) {
                    while (GFS_NwFread(data_06023530, 8, BUFFER, PART))
                        ;
                } else {
                    GFS_NwStop(data_06023530);
                    data_0602343C = 0;
                }
                sub_0601D76C();
            }
        }
    }
    if (data_0602343C == 0 && data_06023616) {
        if (sub_06004754(&data_06023630[data_06023616]) == 0)
            data_06023616 = 0;
    }
    return data_0602343C;
}

extern s16 data_06022512;                   /* stage */
extern char data_060219A0[][16];            /* ALL.ST1 to ALL.ST7 */
extern void sub_06004148(int page);

/* The stage's first seven sections; its file stays open for the others */
void sub_06004988(void)
{
    int order[7];
    int i, sectors;
    int *p;

    order[0] = 0;
    order[1] = 1;
    order[2] = 2;
    order[3] = 3;
    order[4] = 4;
    order[5] = 5;
    order[6] = 6;
    sub_06004148(31);
    while ((data_06023530 = open_file(data_060219A0[data_06022512])) == 0)
        slSynch();
    sub_060043B8(data_06023530, 0x100000, 0x100000);
    while (GFS_Fread(data_06023530, 1, ram_060B8000, 2 * SECTOR) < 0)
        ;
    sectors = 0;
    i = 0;
    p = ram_060B8000;
    while (*p > 0) {
        data_06023640[i].first = *p++;
        data_06023640[i].sectors = *p++;
        data_06023640[i].to = (void *)*p++;
        sectors += data_06023640[i].sectors;
        p++;
        i++;
    }
    while (GFS_Seek(data_06023530, 1, 0) < 0)
        ;
    while (GFS_NwCdRead(data_06023530, sectors + 1) < 0)
        ;
    for (i = 0; i < 7; i++) {
        sub_060045C0(data_06023530, &data_06023640[order[i]]);
        slSynch();
    }
    GFS_NwStop(data_06023530);
    slSynch();
    data_0602343C = data_06023616 = 0;
}

void sub_06004AE0(void)
{
    data_06023530 = close_file(data_06023530);
    data_0602343C = data_06023616 = 0;
}

void sub_06004B30(void)
{
    struct {
        char name[24];
        void *to;
        int size;
    } files[2] = {
        { "JPAT.BIN", (void *)0x002C0000, 0x40000 },
        { "KANJI.FON", (void *)0x00200000, 0x40000 },
    };
    int i;

    for (i = 0; i < 2; i++)
        load_file(files[i].name, files[i].to);
}
