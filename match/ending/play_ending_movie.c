/* by itself: its declarations differ from the others' */
#include "menu.h"
extern s32 start_color_offset_fade();
extern s32 soft_reset_asked();
extern void slSynch();
extern void slInitSynch();
extern s32 read_pad();
extern s32 open_movie();
extern void movie_stream_close();
extern void init_movies();
extern void end_movies();
extern void draw_movie();
extern s32 create_movie();
extern s32 color_fade_task();
extern s32 SND_SetTlVl();
extern void DMA_ScuMemCopy();
extern void CPK_Task();
extern void CPK_Start();
extern s32 CPK_IsDispTime();
extern s32 CPK_GetPlayStatus();
extern void CPK_DestroyStmMovie();
extern void CPK_CompleteDisp();
extern s32 stream_group;
extern s32 movie_picture_bytes;
extern u8 movie_picture[];
extern u8 movie_files[];
s32 play_ending_movie(s16 number, s16 fade)
{
    s16 stopping = 0;
    s32 stream, movie;
    s32 result = 0;
    Vector black = { -255, -255, -255 };
    Vector normal = { 0, 0, 0 };
    s32 running, playing;
    s16 volume, shown;

    start_color_offset_fade(0, 64, 256, &normal, &normal);
    color_fade_task();
    init_movies();
    if (stream_group) {
        stream = open_movie((u8 *)movie_files + number * 16);
        if (stream) {
            movie = create_movie(stream);
            if (movie) {
                CPK_Start(movie);
                if (!number)
                    volume = 14;
                else
                    volume = 15;
                SND_SetTlVl((u8)volume);
                result = 0;
                shown = 0;
                running = 1;
                playing = running;
                do {
                    if (playing) {
                        CPK_Task(movie);
                        if (CPK_IsDispTime(movie) == 1) {
                            DMA_ScuMemCopy(0x25C10000, movie_picture, movie_picture_bytes);
                            draw_movie();
                            color_fade_task();
                            slSynch();
                            shown++;
                            CPK_CompleteDisp(movie);
                        }
                        if (CPK_GetPlayStatus(movie) == 5) {
                            playing = 0;
                            if (!stopping)
                                stopping = -1;
                        }
                    } else {
                        draw_movie();
                        color_fade_task();
                        slSynch();
                        shown++;
                    }
                    if (shown) {
                        shown = 0;
                        read_pad();
                        if (stopping) {
                            if (stopping < 0) {
                                if (fade)
                                    start_color_offset_fade(0, 64, 8, &normal, &black);
                                stopping = 1;
                            } else {
                                if (stopping & 1) {
                                    volume--;
                                    if (volume < 0)
                                        volume = 0;
                                    SND_SetTlVl((u8)volume);
                                }
                                if (stopping > 32)
                                    running = -1;
                                stopping++;
                            }
                        }
                        if (soft_reset_asked())
                            break;
                    }
                } while (running >= 0);
                CPK_DestroyStmMovie(movie);
            }
            movie_stream_close(stream);
        }
    }
    end_movies();
    SND_SetTlVl(15);
    draw_movie();
    color_fade_task();
    slInitSynch();
    return result;
}



