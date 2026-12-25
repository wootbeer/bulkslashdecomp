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

extern GfsHn overlay_file;     /* the overlay's file, open */
extern Section sections[]; /* its sections */
extern int ram_060B8000[];      /* where its first sector is read */
extern s16 section_loading, section_wanted;
extern void slSynch(void);

typedef struct {
    int type;
    int max;
    void *names;
} DirTable;

extern DirTable data_060235F0;
extern char data_06022090[], data_06022520[];
extern int voice_file, data_060235D4, cd_music_file;
extern void (*BIOS_EXIT_TO_CDPLAYER)(void);
extern int GFS_Init(int max, void *work, DirTable *dir);
extern void GFS_SetErrFunc(void (*f)(void *, int), void *object);
extern int slLocate(int x, int y);  /* where a place on the text screen is */
extern void slPrint(char *text, int at);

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
        slPrint("Error File Open", slLocate(9, 3));
        return;
    }
    GFS_SetErrFunc(file_error, 0);
    overlay_file = 0;
    voice_file = 0;
    data_060235D4 = 0;
    cd_music_file = 0;
    section_loading = section_wanted = 0;
}

void set_cd_buffer(GfsHn gfs, int read, int trans)
{
    GFS_SetTmode(gfs, 1);
    GFS_SetReadPara(gfs, read / SECTOR);
    GFS_SetTransPara(gfs, trans / SECTOR);
}

void set_cd_buffer_dma(GfsHn gfs, int read, int trans)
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

int read_section(GfsHn gfs, Section *s)
{
    while (GFS_Seek(gfs, s->first, 0) < 0)
        ;
    while (GFS_Fread(gfs, s->sectors, s->to, s->sectors * SECTOR) < 0)
        ;
    return 0;
}

int read_next_section(GfsHn gfs, Section *s)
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

    while ((overlay_file = open_file(name)) == 0)
        slSynch();
    set_cd_buffer(overlay_file, 0x100000, 0x100000);
    while (GFS_Fread(overlay_file, 1, ram_060B8000, 2 * SECTOR) < 0)
        ;
    sectors = 0;
    n = 0;
    p = ram_060B8000;
    while (*p > 0) {
        sections[n].first = *p++;
        sections[n].sectors = *p++;
        sections[n].to = (void *)*p++;
        sectors += sections[n].sectors;
        p++;
        n++;
    }
    if (count >= 0) {
        while (GFS_Seek(overlay_file, 1, 0) < 0)
            ;
        while (GFS_NwCdRead(overlay_file, sectors + 1) < 0)
            ;
        if (count != 0 && n > count)
            n = count;
        for (i = 0; i < n; i++) {
            read_next_section(overlay_file, &sections[i]);
            slSynch();
        }
        overlay_file = close_file(overlay_file);
        slSynch();
    }
}

void read_section_again(u8 i)
{
    if (overlay_file)
        read_section(overlay_file, &sections[i]);
}

/* The background loader: a section comes 8 sectors at a time while the game goes on */
#define PART (8 * SECTOR)
#define BUFFER ((void *)0x260BA000)

extern s16 voice_starting, voice_playing;    /* the music needs the CD */
extern char *section_to;                 /* where the next part goes */
extern int section_left;                   /* bytes left */
extern Section button_down_2[];             /* sections - 1 */
extern void slDMACopy(void *from, void *to, int size);
extern void slDMAWait(void);

int section_load_start(Section *s)
{
    if (voice_starting || voice_playing || section_loading)
        return -1;
    if (overlay_file) {
        section_to = s->to;
        section_left = s->sectors * SECTOR;
        while (GFS_Seek(overlay_file, s->first, 0) < 0)
            ;
        while (GFS_NwCdRead(overlay_file, s->sectors + 4) < 0)
            ;
        while (GFS_NwFread(overlay_file, 8, BUFFER, PART))
            ;
        section_loading = 1;
    }
    return 0;
}

int section_load(int i)
{
    return section_load_start(&sections[i]);
}

int section_load_later(int i)
{
    if (section_wanted || voice_starting || voice_playing)
        return -1;
    section_wanted = i + 1;
    return 0;
}

int section_load_task(void)
{
    int mode, size;

    if (overlay_file && section_loading) {
        GFS_NwExecOne(overlay_file);
        GFS_NwGetStat(overlay_file, &mode, &size);
        if (mode == 0) {
            mode = 1;
            size = section_left;
        }
        if (mode == 1) {
            mode = PART;
            if (mode > section_left)
                mode = section_left;
            if (size >= mode) {
                slDMACopy(BUFFER, section_to, mode);
                section_left -= mode;
                section_to += mode;
                if (section_left > 0) {
                    while (GFS_NwFread(overlay_file, 8, BUFFER, PART))
                        ;
                } else {
                    GFS_NwStop(overlay_file);
                    section_loading = 0;
                }
                slDMAWait();
            }
        }
    }
    if (section_loading == 0 && section_wanted) {
        if (section_load_start(&button_down_2[section_wanted]) == 0)
            section_wanted = 0;
    }
    return section_loading;
}

extern s16 stage;                   /* stage */
extern char stage_files[][16];            /* ALL.ST1 to ALL.ST7 */
extern void show_loading_screen(int page);

/* The stage's first seven sections; its file stays open for the others */
void load_stage(void)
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
    show_loading_screen(31);
    while ((overlay_file = open_file(stage_files[stage])) == 0)
        slSynch();
    set_cd_buffer(overlay_file, 0x100000, 0x100000);
    while (GFS_Fread(overlay_file, 1, ram_060B8000, 2 * SECTOR) < 0)
        ;
    sectors = 0;
    i = 0;
    p = ram_060B8000;
    while (*p > 0) {
        sections[i].first = *p++;
        sections[i].sectors = *p++;
        sections[i].to = (void *)*p++;
        sectors += sections[i].sectors;
        p++;
        i++;
    }
    while (GFS_Seek(overlay_file, 1, 0) < 0)
        ;
    while (GFS_NwCdRead(overlay_file, sectors + 1) < 0)
        ;
    for (i = 0; i < 7; i++) {
        read_next_section(overlay_file, &sections[order[i]]);
        slSynch();
    }
    GFS_NwStop(overlay_file);
    slSynch();
    section_loading = section_wanted = 0;
}

void close_stage(void)
{
    overlay_file = close_file(overlay_file);
    section_loading = section_wanted = 0;
}

void load_fonts(void)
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
