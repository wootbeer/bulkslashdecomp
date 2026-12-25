#include "game.h"
extern void *volatile voice_pcm;
extern void PCM_Task(void *), PCM_Stop(void *), PCM_DestroyMemHandle(void *);
extern int PCM_GetPlayStatus(void *);
extern int voice_error, voice_bytes_read, voice_samples, voice_left, voice_samples_played;
extern int PCM_Init(void);
typedef struct { void *work; void *ring; int ring_size; void *pcm; int pcm_size; } Create;
extern Create voice_pcm_setup;
extern int voice_pcm_work[];
extern void voice_pcm_error(void), PCM_SetErrFunc(void (*f)(void), int x);
extern s16 voice_starting, voice_number, voice_reading, voice_wait, voice_playing, voice_step, voice_block;
void voice_init(void)
{
    PCM_Init();
    voice_pcm = 0;
    voice_error = 0;
    voice_pcm_setup.work = voice_pcm_work;
    voice_pcm_setup.ring = (void *)0x260BA000;
    voice_pcm_setup.ring_size = 0x6000;
    voice_pcm_setup.pcm = (void *)0x25A7E000;
    voice_pcm_setup.pcm_size = 0x2000;
    PCM_SetErrFunc(voice_pcm_error, 0);
    voice_starting = voice_number = voice_reading = 0;
    voice_wait = voice_playing = voice_step = 0;
    voice_block = voice_bytes_read = voice_samples = voice_left = 0;
    voice_samples_played = 0;
}
void voice_pcm_task(void)
{
    if (voice_pcm)
        PCM_Task(voice_pcm);
}
void voice_pcm_error(void)
{
}
void *voice_pcm_stop(void *movie)
{
    int state;

    if (movie) {
        PCM_Stop(movie);
        do {
            PCM_Task(movie);
            state = PCM_GetPlayStatus(movie);
        } while (state != -1 && state != 5);
        PCM_DestroyMemHandle(movie);
        movie = 0;
    }
    voice_samples = voice_left = voice_samples_played = 0;
    return movie;
}
