#include "game.h"

typedef struct {
    int score;
    u8 stage;
    u8 navigator;               /* 7: none */
    char name[4];
} Ranking;

extern Ranking rankings[10];
extern s16 new_ranking;
extern void slVRAMMode(int x), show_loading_screen(int page), slSynch(void), allow_soft_reset(int exits);
extern int sound_reset_requests(void), sound_set_map(int map), sound_mark_maps_loaded(void);     /* they return nothing that is used */
extern int SND_SetTlVl(int volume);
extern void load_overlay(char *name, s8 count);
extern void data_06026000(void);             /* where overlays start */
extern void slTVOff(void);

typedef struct {
    int from[3];
    int to[3];
} Fade;

void run_overlay(char *name, u8 count, s8 map, int unused, s16 page)
{
    Fade fade;

    fade.from[0] = -255;
    fade.from[1] = -255;
    fade.from[2] = -255;
    fade.to[0] = 0;
    fade.to[1] = 0;
    fade.to[2] = 0;
    slVRAMMode(3);
    if (page >= 0)
        show_loading_screen(page);
    sound_reset_requests();
    if (map >= 0)
        sound_set_map(map);
    SND_SetTlVl(15);
    load_overlay(name, count);
    if (map >= 0)
        sound_mark_maps_loaded();
    slSynch();
    allow_soft_reset(0);
    data_06026000();
    slSynch();
    slVRAMMode(3);
    slTVOff();
    slSynch();
}

void reset_rankings(void)
{
    Ranking first[10] = {
        { 5000, 0, 0, "AZe" }, { 4500, 0, 1, "AMI" }, { 4000, 0, 2, "INK" }, { 3500, 0, 3, "OHK" },
        { 3000, 0, 4, "JUN" }, { 2500, 0, 5, "LEO" }, { 2000, 0, 6, "LIR" }, { 1500, 0, 0, "MET" },
        { 1000, 0, 1, "NIR" }, { 500, 0, 2, "COR" },
    };
    int i;

    for (i = 0; i < 10; i++) {
        rankings[i].score = first[i].score;
        rankings[i].stage = first[i].stage;
        rankings[i].navigator = first[i].navigator;
        rankings[i].name[0] = first[i].name[0];
        rankings[i].name[1] = first[i].name[1];
        rankings[i].name[2] = first[i].name[2];
        rankings[i].name[3] = first[i].name[3];
    }
    new_ranking = -1;
}
