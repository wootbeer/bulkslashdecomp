/* The CD's files, as Sega's GFS shows them. A read is done as soon as it is asked for. */
#include "port.h"

enum { SECTOR = 2048, HANDLES = 24 };

static struct {
    int file;                   /* + 1; 0: free */
    u32 place;                  /* sectors */
    u32 bytes;                  /* of the last read */
    u32 ahead;                  /* sectors the CD was told to read that weren't fetched yet */
} handles[HANDLES];
static u32 music_file;

static int file_of(u32 gfs) { return gfs && gfs <= HANDLES ? handles[gfs - 1].file - 1 : -1; }

/* Reads up to size bytes at a sector of a file; returns how many */
static u32 read_file(const DiscFile *f, u32 sector, u32 to, u32 size)
{
    u8 d[SECTOR];
    u32 done = 0, n;

    if (sector * SECTOR >= f->size)
        return 0;
    while (done < size && sector * SECTOR < f->size) {
        n = size - done < SECTOR ? size - done : SECTOR;
        if (!disc_read(f->first + sector, d))
            fail("The disc image is damaged (%s)", f->name);
        memcpy(at(to + done), d, n);
        done += n;
        sector++;
    }
    if (to == 0x06026000u || (to & 0x07FFFFFFu) == 0x06026000u)
        set_overlay(f->name);
    return done;
}

int file_read(int id, u32 offset, void *to, u32 size)
{
    u8 d[SECTOR], *p = to;

    if (id < 0 || id >= disc_file_count || offset > disc_files[id].size || size > disc_files[id].size - offset)
        return 0;
    while (size) {
        const u32 from = offset % SECTOR, n = size < SECTOR - from ? size : SECTOR - from;
        if (!disc_read(disc_files[id].first + offset / SECTOR, d))
            return 0;
        memcpy(p, d + from, n);
        p += n;
        offset += n;
        size -= n;
    }
    return 1;
}

u32 GFS_Init(u32 max, u32 work, u32 dir)
{
    (void)max; (void)work; (void)dir;
    return (u32)disc_file_count;
}

u32 GFS_SetErrFunc(u32 routine, u32 object) { (void)routine; (void)object; return 0; }

u32 GFS_NameToId(u32 name)
{
    int i;

    for (i = 0; i < disc_file_count; i++)
        if (!strcmp(disc_files[i].name, (const char *)at(name)))
            return (u32)i;
    fail("%s is not on the disc", (const char *)at(name));
    return (u32)-1;
}

u32 GFS_Open(u32 id)
{
    u32 i;

    for (i = 0; i < HANDLES; i++)
        if (!handles[i].file) {
            handles[i].file = (int)id + 1;
            handles[i].place = handles[i].bytes = handles[i].ahead = 0;
            return i + 1;
        }
    return 0;
}

u32 GFS_Close(u32 gfs)
{
    if (gfs == music_file)
        music_stop();
    if (file_of(gfs) >= 0)
        handles[gfs - 1].file = 0;
    return 0;
}

u32 GFS_Seek(u32 gfs, u32 offset, u32 from)
{
    const int f = file_of(gfs);

    if (f < 0)
        return (u32)-1;
    if (from == 1)
        offset += handles[gfs - 1].place;
    else if (from == 2)
        offset += (disc_files[f].size + SECTOR - 1) / SECTOR;
    return handles[gfs - 1].place = offset;
}

u32 GFS_Load(u32 id, u32 offset, u32 to, u32 size)
{
    if ((int)id < 0 || (int)id >= disc_file_count)
        return (u32)-1;
    return read_file(&disc_files[id], offset, to, size);
}

u32 GFS_Fread(u32 gfs, u32 sectors, u32 to, u32 size)
{
    const int f = file_of(gfs);
    u32 n;

    if (f < 0)
        return (u32)-1;
    if (size > sectors * SECTOR)
        size = sectors * SECTOR;
    n = read_file(&disc_files[f], handles[gfs - 1].place, to, size);
    sectors = (n + SECTOR - 1) / SECTOR;
    handles[gfs - 1].place += sectors;
    handles[gfs - 1].ahead -= sectors < handles[gfs - 1].ahead ? sectors : handles[gfs - 1].ahead;
    return handles[gfs - 1].bytes = n;
}

u32 GFS_NwCdRead(u32 gfs, u32 sectors)
{
    if (file_of(gfs) < 0)
        return (u32)-1;
    handles[gfs - 1].ahead = sectors;
    return 0;
}

u32 GFS_NwFread(u32 gfs, u32 sectors, u32 to, u32 size)
{
    const int f = file_of(gfs);

    if (f >= 0 && strstr(disc_files[f].name, ".SD2")) {     /* CD audio: reading it is playing it */
        music_play(disc_files[f].first, disc_files[f].size / SECTOR);
        music_file = gfs;
        return 0;
    }
    return (s32)GFS_Fread(gfs, sectors, to, size) < 0 ? (u32)-1 : 0;
}

u32 GFS_NwStop(u32 gfs)
{
    if (file_of(gfs) < 0)
        return 0;
    handles[gfs - 1].ahead = 0;
    return handles[gfs - 1].place;
}
u32 GFS_NwExecOne(u32 gfs) { (void)gfs; return 0; }

/* what it is doing: 0, nothing any more; 1, the CD still reads */
u32 GFS_NwGetStat(u32 gfs, u32 mode, u32 bytes)
{
    w32u(mode, file_of(gfs) >= 0 && handles[gfs - 1].ahead);
    w32u(bytes, file_of(gfs) < 0 ? 0 : handles[gfs - 1].bytes);
    return 0;
}

u32 GFS_SetGmode(u32 gfs, u32 mode) { (void)gfs; (void)mode; return 0; }
u32 GFS_SetTmode(u32 gfs, u32 mode) { (void)gfs; (void)mode; return 0; }
u32 GFS_SetReadPara(u32 gfs, u32 sectors) { (void)gfs; (void)sectors; return 0; }
u32 GFS_SetTransPara(u32 gfs, u32 sectors) { (void)gfs; (void)sectors; return 0; }
u32 CDC_GetHirqReq(void) { return 0; }
