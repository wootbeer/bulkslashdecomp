/* Movie */
#include "game.h"

extern u8 dma_cpu_dis_adr[], movie_files[], movie_picture[], movie_variables_end[], movie_file_error_text[], stream_work[], movie_error_text[];
extern u8 movie_ring_buffer[], movie_work[], cpk_process_copy_cb_tbl[], cpk_process_tbl_2[];
extern s8 SynchConst;
extern s32 movie_picture_bytes, stream_group, BIOS_EXIT_TO_CDPLAYER[], cpkstm_server_call, cpkstm_trans_mode, cpk_err_func[], cpk_err_obj;
extern s32 cpk_hn_next, cpkd_sys[], stm_mng_ptr;
extern s16 movie_sprite[];
extern u16 pad_new;
extern void play_movie(), CPK_CompleteDisp(), CPK_DestroyStmMovie(), CPK_Start(), CPK_Task(), DMA_ScuMemCopy(), STM_Reset(), close_movie();
extern void init_cinepak(), init_movie_files(), movie_vblank(), slInitSynch(), slIntFunction(), slSetSprite(), slSynch(), slTVOff(), slTVOn();
extern void slDispHex(), slPrint(), STM_SetErrFunc(), STM_Close(), CPK_VblIn(), CPK_SetErrFunc(), CPK_SetColor(), CPK_SetDecodeAddr();
extern void CPK_SetStartTrgSize(), set_movie_sprite(), CPK_MeSetErrCode(), CPK_MeGetWrite(), CPK_MeSetTrModePcm(), CPK_MeTask(), cpkstm_loadBuf();
extern void CPKD_SetPrintAddr(), cpk_CallProcessCopyCodebook(), cpk_CallProcessDecode(), cpk_CallProcessMakeCodebook();
extern void cpk_CallProcessSeeThrough(), STL_GetPlayArea(), STMERR_Exec(), STMERR_SetFunc(), CDC_ClrHirqReq();
extern s32 CPK_GetPlayStatus(), CPK_IsDispTime(), SND_SetTlVl(), clear_color_offset_fades(), color_fade_task(), create_movie(), install_vblank();
extern s32 open_movie(), read_pad(), slScrAutoDisp(), soft_reset_asked(), start_color_offset_fade(), slLocate(), STM_Init(), STM_OpenGrp();
extern s32 STM_SetExecGrp(), STM_SetLoop(), GFS_NameToId(), STM_OpenFid(), CPK_Init(), CPK_CreateStmMovie(), CPK_GetHeader(), CPK_PreloadHeader();
extern s32 CPK_MePause(), CPK_MeGetPara(), CPK_MeGetStatus(), CPK_MeGetHeader(), CPK_MeGetStockSize(), CPK_MeGetStockTime(), strncpy();
extern s32 STMERR_CheckFatalErr(), STL_CsctGetFreeSctnum(), STL_CsctGetSctNum(), STM_ExecServer(), STM_NwSetExecGrp(), GFS_Seek(), GFCD_Play();
extern s32 CDC_GetHirqReq();

void movie_main(void)
{
    play_movie();
}

void play_movie(void)
{
    Vector dark = {-255, -255, -255};
    Vector clear = {0, 0, 0};
    u8 *p;
    s32 stream, movie, going, playing;
    s16 ending, shown, volume;

    for (p = dma_cpu_dis_adr; p < movie_variables_end; p++)
        *p = 0;
    SynchConst = 1;
    slIntFunction(0);
    slIntFunction(movie_vblank);
    slInitSynch();
    slTVOff();
    slScrAutoDisp(0);
    clear_color_offset_fades();
    start_color_offset_fade(0, 64, 256, &clear, &clear);
    color_fade_task();
    slSynch();
    init_movie_files();
    if (stream_group) {
        init_cinepak();
        stream = open_movie(movie_files);
        if (stream) {
            slTVOn();
            slSynch();
            movie = create_movie(stream);
            if (movie) {
                CPK_Start(movie);
                volume = 14;
                SND_SetTlVl(volume);
                ending = 0;
                shown = 0;
                going = 1;
                playing = going;
                while (1) {
                    if (playing) {
                        CPK_Task(movie);
                        if (CPK_IsDispTime(movie) == 1) {
                            DMA_ScuMemCopy(0x25C10000, movie_picture, movie_picture_bytes);
                            slSetSprite(movie_sprite, 0xAA0000);
                            color_fade_task();
                            slSynch();
                            shown++;
                            CPK_CompleteDisp(movie);
                        }
                        if (CPK_GetPlayStatus(movie) == 5) {
                            playing = 0;
                            if (!ending)
                                ending = -1;
                        }
                    } else {
                        slSetSprite(movie_sprite, 0xAA0000);
                        color_fade_task();
                        slSynch();
                        shown++;
                    }
                    if (shown) {
                        shown = 0;
                        read_pad();
                        if (!ending) {
                            if (!(pad_new & 2048))
                                ending = -1;
                        } else if (ending < 0) {
                            start_color_offset_fade(0, 64, 8, &clear, &dark);
                            ending = 1;
                        } else {
                            if (ending & 1) {
                                volume--;
                                if (volume < 0)
                                    volume = 0;
                                SND_SetTlVl((u8)volume);
                            }
                            if (ending > 32)
                                going = -1;
                            ending++;
                        }
                        if (soft_reset_asked())
                            break;
                    }
                    if (going < 0)
                        break;
                }
                CPK_DestroyStmMovie(movie);
            }
            close_movie(stream);
        }
    }
    SND_SetTlVl(15);
    slTVOff();
    slSynch();
    STM_Reset();
    install_vblank();
    slInitSynch();
}

void movie_file_error(s32 which, s32 value)
{
    if (value == -23) {
        (*((void (**)())BIOS_EXIT_TO_CDPLAYER))();
L_6026326:
        slPrint(movie_file_error_text, slLocate(9, 3));
        slDispHex(value, slLocate(9, 5));
    } else
        goto L_6026326;
    for (;;)
        slSynch();
}

void init_movie_files(void)
{
    STM_Init(12, 24, stream_work);
    STM_SetErrFunc(movie_file_error, 0);
    stream_group = STM_OpenGrp();
    if (stream_group) {
        STM_SetLoop(stream_group, -1, 0x7FFFFFFF);
        STM_SetExecGrp(stream_group);
    }
}

s32 open_movie(char *name)
{
    s16 range[6];
    s32 file;

    file = GFS_NameToId(name);
    range[0] = (range[1] = (range[2] = (range[3] = (range[4] = (range[5] = -1)))));
    return STM_OpenFid(stream_group, file, range, 0);
}

void close_movie(s32 stream)
{
    STM_Close(stream);
}

void movie_vblank(void)
{
    CPK_VblIn();
}

void movie_error(void)
{
    slPrint(movie_error_text, slLocate(9, 3));
}

void init_cinepak(void)
{
    CPK_Init();
    CPK_SetErrFunc(movie_error, 0);
}

s32 create_movie(s32 stream)
{
    s32 *CPK_GetHeader2;
    s32 values[6];
    s32 CPK_CreateStmMovie2, value, value2;

    values[0] = movie_work;
    values[1] = 0x21CC;
    values[2] = movie_ring_buffer;
    values[3] = 0x4B000;
    values[4] = 0x25A40000;
    values[5] = 0x10000;
    CPK_CreateStmMovie2 = CPK_CreateStmMovie(values, stream);
    if (CPK_CreateStmMovie2) {
        CPK_SetColor(CPK_CreateStmMovie2, 15);
        CPK_SetStartTrgSize(CPK_CreateStmMovie2, 0x3B000);
        CPK_PreloadHeader(CPK_CreateStmMovie2);
        CPK_GetHeader2 = CPK_GetHeader(CPK_CreateStmMovie2);
        value = CPK_GetHeader2[8];
        value2 = CPK_GetHeader2[7];
        set_movie_sprite(value, value2);
        CPK_SetDecodeAddr(CPK_CreateStmMovie2, movie_picture, value * 2);
        movie_picture_bytes = value * value2 * 2;
    }
    return CPK_CreateStmMovie2;
}

void set_movie_sprite(s32 width, s32 height)
{
    s32 left, top, right, bottom;

    left = (320 - width) / 2;
    top = (224 - height) / 2;
    right = left + width - 1;
    bottom = top + height - 1;
    left -= 160;
    right -= 160;
    top -= 112;
    bottom -= 112;
    movie_sprite[0] = 2;
    movie_sprite[1] = 0;
    movie_sprite[2] = 168;
    movie_sprite[3] = 0;
    movie_sprite[4] = 0x2000;
    movie_sprite[5] = (width / 8 << 8) | height;
    movie_sprite[6] = left;
    movie_sprite[7] = top;
    movie_sprite[8] = right;
    movie_sprite[9] = top;
    movie_sprite[10] = right;
    movie_sprite[11] = bottom;
    movie_sprite[12] = left;
    movie_sprite[13] = bottom;
    movie_sprite[14] = 0;
    movie_sprite[15] = 0;
}

s32 CPK_Pause(s32 which, s32 value)
{
    s32 CPK_MePause2;

    if (which)
        CPK_MePause2 = CPK_MePause(which, value);
    else {
        CPK_MeSetErrCode(1284);
        CPK_MePause2 = 0;
    }
    return CPK_MePause2;
}

void CPK_SetPcmStreamNo(s32 movie, s32 number)
{
    s32 value;

    if (!movie) {
        value = 1284;
        CPK_MeSetErrCode(value);
    } else if ((u32)number > 7) {
        value = 1283;
        CPK_MeSetErrCode(value);
    } else
        *((s32 *)(CPK_MeGetPara(movie) + 28)) = number;
}

s32 CPK_GetPlayStatus(s32 *movie)
{
    s32 result;

    if (movie)
        result = *((s32 *)(CPK_MeGetStatus(movie) + 4));
    else {
        CPK_MeSetErrCode(1284);
        result = -1;
    }
    return result;
}

s32 CPK_GetHeader(s32 which)
{
    s32 CPK_MeGetHeader2;

    if (which)
        CPK_MeGetHeader2 = CPK_MeGetHeader(which);
    else {
        CPK_MeSetErrCode(1284);
        CPK_MeGetHeader2 = 0;
    }
    return CPK_MeGetHeader2;
}

s32 CPK_GetWriteBuf(s32 movie, s32 value, s32 free_in_all)
{
    s32 values[1];
    s32 result;

    if (movie) {
        CPK_MeGetWrite(movie, values, value, free_in_all);
        result = values[0];
    } else {
        CPK_MeSetErrCode(1284);
        result = 0;
    }
    return result;
}

void CPK_SetTrModePcm(s32 which, s32 value)
{
    if (!which)
        CPK_MeSetErrCode(1284);
    else {
        if (value == 2)
            CPK_MeSetErrCode(2049);
        CPK_MeSetTrModePcm(which, value);
    }
}

void memGetStockSize(s32 which, s32 *to)
{
    if (to)
        *to = CPK_MeGetStockSize(which);
}

void memGetStockTime(s32 which, s32 *to)
{
    if (to)
        *to = CPK_MeGetStockTime(which);
}

void CPK_StmTask(s32 movie)
{
    if (cpkstm_server_call == 1)
        cpkstm_loadBuf(movie);
    CPK_MeTask(movie);
}

void CPK_StmChgTask(s32 mode)
{
    cpkstm_trans_mode = mode;
}

void CPK_SetStmServerCall(s32 on)
{
    cpkstm_server_call = on;
}

void CPK_MeSetErrFunc(s32 routine, s32 argument)
{
    cpk_err_func[0] = routine;
    cpk_err_obj = argument;
}

void CPK_MeSetStartTrgSize(s32 *movie, s32 bytes)
{
    *((s32 *)(*movie + 12)) = bytes;
}

void CPK_MeEntryNext(s32 movie)
{
    cpk_hn_next = movie;
}

void CPKD_SetMode(s32 on)
{
    cpkd_sys[4] = on;
}

void CPKD_Init(void)
{
    strncpy(cpkd_sys, "cpkd_sys_start", 16);
    CPKD_SetMode(0);
    CPKD_SetPrintAddr(0x4000000, 0x47FFFF0);
}

void cpk_ExecDual2Slave(void)
{
    cpk_CallProcessCopyCodebook(cpk_process_copy_cb_tbl);
    cpk_CallProcessMakeCodebook(cpk_process_tbl_2);
    cpk_CallProcessSeeThrough(cpk_process_tbl_2);
    cpk_CallProcessDecode(cpk_process_tbl_2);
}

void STMMNG_ResetLstStm(s32 *group)
{
    s32 *p;
    u8 values[4];
    s32 values2[1];
    s32 value, value2;

    value = 150;
    p = group[1];
    value2 = 0;
    while (p) {
        if (!(*((s32 *)(p[5] + 28)))) {
            STL_GetPlayArea(p[5], values, values2);
            if (value < values2[0]) {
                value = values2[0];
                value2 = p;
            }
        }
        p = p[3];
    }
    group[3] = value2;
}

s32 STMERR_SetCode(s32 code)
{
    s32 result;

    if (*((s32 *)(stm_mng_ptr + 28)))
        result = 0;
    else {
        *((s32 *)(stm_mng_ptr + 28)) = code;
        result = 1;
    }
    return result;
}

s32 STM_GetLoopCnt(s32 *group)
{
    s32 CheckFatalErr;

    STMERR_SetFunc(819);
    if (!group) {
        STMERR_SetCode(-11);
        STMERR_Exec();
        CheckFatalErr = -11;
    } else {
        CheckFatalErr = STMERR_CheckFatalErr();
        if (CheckFatalErr >= 0)
            CheckFatalErr = group[12];
    }
    return CheckFatalErr;
}

void STM_SetErrFunc(s32 which, s32 value)
{
    s32 *stm_mng_ptr_now;

    stm_mng_ptr_now = stm_mng_ptr;
    stm_mng_ptr_now[7] = 0;
    stm_mng_ptr_now[9] = which;
    stm_mng_ptr_now[10] = value;
}

void stm_execCsct(s32 group)
{
    *((s16 *)(group + 56)) |= 4;
    if (*((s32 *)(group + 36)))
        if (!(*((s32 *)(group + 28)))) {
            if (STL_CsctGetFreeSctnum() < *((s32 *)(group + 32)))
                *((s16 *)(group + 56)) |= 8;
        } else if (STL_CsctGetSctNum(*((s32 *)(*((s32 *)(group + 28)) + 20))) >= *((s32 *)(group + 32)))
            *((s16 *)(group + 56)) |= 8;
}

s32 STM_SetExecGrp(s32 which)
{
    s32 result;

    if (STM_NwSetExecGrp(which)) {
        do {
        } while (STM_ExecServer() != 260);
        result = 1;
    } else
        result = 0;
    return result;
}

void stm_resetAcp(s32 *group)
{
    s32 *p;

    p = *group;
    while (p) {
        GFS_Seek(p[4], 0, 0);
        p = p[2];
    }
}

s32 STL_Recover(s32 *pickup_user)
{
    struct { s32 start_type; u8 pad0[4]; s32 end_type; u8 pad1[4]; s8 play_mode; } values;
    s32 result;

    values.start_type = 3;
    values.end_type = 3;
    values.play_mode = -1;
    if (!GFCD_Play(&values, pickup_user[13]))
        result = 0;
    else
        result = -1;
    return result;
}

void STL_WaitCsct(void)
{
    s32 i;

    CDC_ClrHirqReq(-5);
    for (i = 0; i <= 0x5F33; i++) {
        if (CDC_GetHirqReq() & 4)
            break;
    }
}
