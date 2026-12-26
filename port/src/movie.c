/* Films: not there yet. One that is started has ended at the next look. */
#include "port.h"

u32 STM_Init(u32 a, u32 b, u32 work) { (void)a; (void)b; (void)work; return 1; }
u32 STM_Reset(void) { return 0; }
u32 STM_SetErrFunc(u32 routine, u32 object) { (void)routine; (void)object; return 0; }
u32 STM_OpenGrp(void) { return 1; }
u32 STM_OpenFid(u32 group, u32 file, u32 range, u32 mode) { (void)group; (void)file; (void)range; (void)mode; return 1; }
u32 STM_Close(u32 stream) { (void)stream; return 0; }
u32 STM_SetExecGrp(u32 group) { (void)group; return 0; }
u32 STM_SetLoop(u32 group, u32 from, u32 times) { (void)group; (void)from; (void)times; return 0; }
u32 CPK_Init(void) { return 1; }
u32 CPK_SetErrFunc(u32 routine, u32 object) { (void)routine; (void)object; return 0; }
u32 CPK_CreateStmMovie(u32 setup, u32 stream) { (void)setup; (void)stream; return 1; }
u32 CPK_DestroyStmMovie(u32 movie) { (void)movie; return 0; }
u32 CPK_SetColor(u32 movie, u32 bits) { (void)movie; (void)bits; return 0; }
u32 CPK_SetDecodeAddr(u32 movie, u32 to, u32 line) { (void)movie; (void)to; (void)line; return 0; }
u32 CPK_SetStartTrgSize(u32 movie, u32 size) { (void)movie; (void)size; return 0; }
u32 CPK_PreloadHeader(u32 movie) { (void)movie; return 0; }
u32 CPK_GetHeader(u32 movie) { (void)movie; return 0; }
u32 CPK_Start(u32 movie) { (void)movie; return 0; }
u32 CPK_Task(u32 movie) { (void)movie; return 0; }
u32 CPK_GetPlayStatus(u32 movie) { (void)movie; return 5; }
u32 CPK_IsDispTime(u32 movie) { (void)movie; return 0; }
u32 CPK_CompleteDisp(u32 movie) { (void)movie; return 0; }
u32 CPK_VblIn(void) { return 0; }
