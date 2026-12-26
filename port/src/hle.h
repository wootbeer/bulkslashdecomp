/* Our own routines in place of Sega's. port/tools/translate.py reads this list: a library routine that isn't here is
 * run from the disc by sh2.c. Arguments and results are the game's, 32 bits each. */
#ifndef HLE_H
#define HLE_H

#include "memory.h"

/* sgl.c: frames, the second CPU, models and sprites */
u32 slInitSystem(u32 mode, u32 textures, u32 frames);
u32 slInitSynch(void);
u32 slSynch(void);
u32 slDynamicFrame(u32 on);
u32 slSlaveFunc(u32 routine, u32 argument);
u32 slTransferEntry(u32 from, u32 to, u32 size);
u32 slCashPurge(void);
u32 slRequestCommand(u32 command, u32 wait);
u32 slGetSoundOutput(void);
u32 DMA_ScuMemCopy(u32 to, u32 from, u32 size);
u32 slDispPolygon(u32 model, u32 step);
u32 slPutPolygon(u32 model);
u32 slPutPolygonS(u32 model);
/* sgl_math.c */
u32 slMulFX(u32 a, u32 b);
u32 slDivFX(u32 by, u32 of);
u32 slSin(u32 angle);
u32 slCos(u32 angle);
u32 slPushMatrix(void);
u32 slPopMatrix(void);
u32 slTranslate(u32 x, u32 y, u32 z);
u32 slScale(u32 x, u32 y, u32 z);
u32 slRotX(u32 angle);
u32 slRotY(u32 angle);
u32 slRotZ(u32 angle);
u32 slMultiMatrix(u32 matrix);
u32 slGetMatrix(u32 to);
u32 slLoadMatrix(u32 from);
u32 slCalcPoint(u32 x, u32 y, u32 z, u32 to);
/* the C library */
u32 game_abs(u32 value);
/* gfs.c: the CD's files */
u32 GFS_Init(u32 max, u32 work, u32 dir);
u32 GFS_SetErrFunc(u32 routine, u32 object);
u32 GFS_NameToId(u32 name);
u32 GFS_Open(u32 id);
u32 GFS_Close(u32 gfs);
u32 GFS_Seek(u32 gfs, u32 offset, u32 from);
u32 GFS_Load(u32 id, u32 offset, u32 to, u32 size);
u32 GFS_Fread(u32 gfs, u32 sectors, u32 to, u32 size);
u32 GFS_NwCdRead(u32 gfs, u32 sectors);
u32 GFS_NwFread(u32 gfs, u32 sectors, u32 to, u32 size);
u32 GFS_NwStop(u32 gfs);
u32 GFS_NwGetStat(u32 gfs, u32 mode, u32 bytes);
u32 GFS_NwExecOne(u32 gfs);
u32 GFS_SetGmode(u32 gfs, u32 mode);
u32 GFS_SetTmode(u32 gfs, u32 mode);
u32 GFS_SetReadPara(u32 gfs, u32 sectors);
u32 GFS_SetTransPara(u32 gfs, u32 sectors);
u32 CDC_GetHirqReq(void);
/* sound.c */
u32 SND_Init(u32 init);
u32 SND_ChgMap(u32 map);
u32 SND_OffAllSound(void);
u32 SND_StopDsp(void);
u32 SND_SetTlVl(u32 volume);
u32 SND_StartSeq(u32 channel, u32 bank, u32 song, u32 priority);
u32 SND_StopSeq(u32 channel);
u32 SND_PauseSeq(u32 channel);
u32 SND_ContSeq(u32 channel);
u32 SND_SetSeqVl(u32 channel, u32 volume, u32 time);
u32 SND_SetSeqPan(u32 channel, u32 mono, u32 pan);
u32 SND_GetSeqStat(u32 state, u32 channel);
u32 SND_SetCdDaLev(u32 left, u32 right);
u32 SND_SetCdDaPan(u32 left, u32 right);
u32 PCM_Init(void);
u32 PCM_VblIn(void);
u32 PCM_SetErrFunc(u32 routine, u32 object);
u32 PCM_CreateMemHandle(u32 setup);
u32 PCM_DestroyMemHandle(u32 pcm);
u32 PCM_NotifyWriteSize(u32 pcm, u32 size);
u32 PCM_SetVolume(u32 pcm, u32 volume);
u32 PCM_Start(u32 pcm);
u32 PCM_Stop(u32 pcm);
u32 PCM_Task(u32 pcm);
u32 PCM_GetPlayStatus(u32 pcm);
u32 PCM_GetTime(u32 pcm);
/* movie.c: Cinepak films and the streams they come in */
u32 STM_Init(u32 a, u32 b, u32 work);
u32 STM_Reset(void);
u32 STM_SetErrFunc(u32 routine, u32 object);
u32 STM_OpenGrp(void);
u32 STM_OpenFid(u32 group, u32 file, u32 range, u32 mode);
u32 STM_Close(u32 stream);
u32 STM_SetExecGrp(u32 group);
u32 STM_SetLoop(u32 group, u32 from, u32 times);
u32 CPK_Init(void);
u32 CPK_SetErrFunc(u32 routine, u32 object);
u32 CPK_CreateStmMovie(u32 setup, u32 stream);
u32 CPK_DestroyStmMovie(u32 movie);
u32 CPK_SetColor(u32 movie, u32 bits);
u32 CPK_SetDecodeAddr(u32 movie, u32 to, u32 line);
u32 CPK_SetStartTrgSize(u32 movie, u32 size);
u32 CPK_PreloadHeader(u32 movie);
u32 CPK_GetHeader(u32 movie);
u32 CPK_Start(u32 movie);
u32 CPK_Task(u32 movie);
u32 CPK_GetPlayStatus(u32 movie);
u32 CPK_IsDispTime(u32 movie);
u32 CPK_CompleteDisp(u32 movie);
u32 CPK_VblIn(void);
/* backup.c: saves, called through the BIOS's table */

#endif
