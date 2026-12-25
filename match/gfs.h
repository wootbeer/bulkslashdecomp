/* Sega's file library, as far as the game uses it */
typedef void *GfsHn;

extern int GFS_NameToId(char *name);
extern GfsHn GFS_Open(int id);
extern void GFS_Close(GfsHn gfs);
extern int GFS_Seek(GfsHn gfs, int offset, int from);
extern int GFS_Load(int id, int offset, void *to, int size);
extern int GFS_Fread(GfsHn gfs, int sectors, void *to, int size);
extern int GFS_NwCdRead(GfsHn gfs, int sectors);
extern int GFS_NwFread(GfsHn gfs, int sectors, void *to, int size);
extern int GFS_NwStop(GfsHn gfs);
extern void GFS_NwGetStat(GfsHn gfs, int *mode, int *sectors);
extern int GFS_NwExecOne(GfsHn gfs);
extern int GFS_SetGmode(GfsHn gfs, int mode);
extern int GFS_SetTmode(GfsHn gfs, int mode);
extern int GFS_SetReadPara(GfsHn gfs, int sectors);
extern int GFS_SetTransPara(GfsHn gfs, int sectors);
