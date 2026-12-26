/* Movies */
#include "menu.h"

extern u8 movie_work[];
extern s32 stream_group;
extern u16 navigator;
extern s16 movie_sprite[];
extern void init_cinepak(), movie_vblank(), open_stream_group(), set_movie_sprite(), slIntFunction(), slSynch(), STM_Reset(), STM_Close();
extern void draw_movie();
extern s32 install_vblank(), STM_Init(), STM_OpenGrp(), STM_SetExecGrp(), STM_SetLoop(), play_ending_movie(), slSetSprite();

void init_movies(void)
{
    slIntFunction(0);
    slIntFunction(movie_vblank);
    slSynch();
    set_movie_sprite(0, 0);
    open_stream_group();
    init_cinepak();
}

void end_movies(void)
{
    STM_Reset();
    install_vblank();
}

void open_stream_group(void)
{
    STM_Init(12, 24, movie_work);
    stream_group = STM_OpenGrp();
    if (stream_group) {
        STM_SetLoop(stream_group, -1, 0x7FFFFFFF);
        STM_SetExecGrp(stream_group);
    }
}

void movie_stream_close(stream)
    s32 stream;
{
    STM_Close(stream);
}

s32 play_all_movies(void)
{
    s16 navigator_now, play_ending_movie2, result;

    init_movies();
    if ((s16)navigator >= 0) {
        navigator_now = navigator + 2;
        play_ending_movie(1, 1);
        slSynch();
        slSynch();
        play_ending_movie2 = play_ending_movie(navigator_now, 0);
    } else
        play_ending_movie2 = play_ending_movie(1, 0);
    result = play_ending_movie2;
    end_movies();
    draw_movie();
    slSynch();
    return result;
}

void draw_movie(void)
{
    slSetSprite(movie_sprite, 0xAA0000);
}
