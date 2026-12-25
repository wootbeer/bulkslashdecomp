#include "game.h"
extern u16 pad_now, pad_new, pad_before;
extern s16 next_program, last_stage, stages_cleared, stage, stage_result, stage_end_wait;
extern s16 navigator, navigator_level, data_060235E6, stage_end_asked, second_battle, difficulty, demo;
extern s16 data_060235DC, navigators_cleared_count, movie_asked, player_energy;
extern u16 demo_number, pad_type, strength;
extern s16 navigator_levels[7];
extern u32 score, best_score, random_seed, ram_060FFF3C;
extern u8 stage_cleared[8], navigators_cleared[7], ram_060FFC12;
typedef struct { u8 a, b, c, d, e; } Left;
extern Left data_06023AC4;
extern void run_overlay(char *name, int count, int map, int x, int page);
extern s16 soft_reset_asked(void);
extern int sound_reset_requests(void), sound_set_map(int), sound_mark_maps_loaded(void);
extern void set_buttons(u16), slInitSynch(void), install_vblank(void), install_soft_reset(void), slSynch(void);
extern void load_stage(void), allow_soft_reset(int), data_06026000(void), close_stage(void);

typedef struct { int from[3], to[3]; } Fade;
/* The linker's: where the variables that start as 0 are */
#define bss_start ram_06021E70
#define bss_end ram_06023AC8
#define common_start data_06023AC8
#define common_end data_06024884
extern u8 bss_start[], bss_end[], common_start[], common_end[], ram_060FFC00[], ram_060B0000[], data_0601DD50[];
extern void __main(void), slInitSystem(int, void *, int), slColRAMMode(int), init_files(void), slTVOff(void);
extern void slBack1ColSet(int, int), slCharNbg0(int, int), slPageNbg0(int, int, int), slPlaneNbg0(int);
extern void slMapNbg0(int, int, int, int), expand_characters(void *, int, int, int, int), slDMAXCopy(void *, int, int, int);
extern void slDMAWait(void), show_loading_screen(int), load_fonts(void);
extern int slScrAutoDisp(int), sound_start(int), voice_init(void), clear_color_fades(void), backup_init(void);
extern int find_saves(void), set_current_save(int), load_game(void);
extern int time_left;
extern u32 data_060234F8;
extern s16 data_06023542, section_loading, section_wanted, data_06023590, data_06021FC4, current_save;
extern void play_game(void), play_demo(void);

void main(void)
{
    u8 zero[8];
    Fade fade = { { -255, -255, -255 }, { 0, 0, 0 } };
    s16 i;
    u8 *p;

    for (p = bss_start; p < bss_end; p++)
        *p = 0;
    for (p = common_start; p < common_end; p++)
        *p = 0;
    p = ram_060FFC00;
    for (i = 0; i < 0x400; i++)
        *p = 0;
    slInitSystem(0, ram_060B0000, -1);
    install_soft_reset();
    allow_soft_reset(0);
    slColRAMMode(1);
    init_files();
    slTVOff();
    slSynch();
    slBack1ColSet(0x25E3FFFE, 0);
    slCharNbg0(0, 0);
    slPageNbg0(0x25E60000, 0, 0xC000);
    slPlaneNbg0(0);
    slMapNbg0(0x25E7C000, 0x25E7C000, 0x25E7C000, 0x25E7C000);
    expand_characters(data_0601DD50, 0x25E60000, 0x80, 0, 32);
    zero[0] = 0;
    zero[1] = 0;
    slDMAXCopy(zero, 0x25E7C000, 0x4000, 10);
    slDMAWait();
    slScrAutoDisp(1);
    pad_now = pad_new = pad_before = 0xFFFF;
    stage = 0;
    score = 0;
    second_battle = 0;
    time_left = data_06023542 = 0;
    section_loading = section_wanted = 0;
    data_060235DC = 0;
    data_06023590 = 1;
    random_seed = data_060234F8 = 0x41C64E6D;
    data_06021FC4 = 0;
    data_060235DC = 0;
    sound_start(0x26026000);
    show_loading_screen(0);
    load_fonts();
    install_vblank();
    voice_init();
    clear_color_fades();
    current_save = 0;
    backup_init();
    slSynch();
    slSynch();
    current_save = find_saves();
    set_current_save(current_save);
    if (current_save < 0) {
        i = 3;
        switch (current_save) {
        case -1:
            i = 2;
            break;
        case -2:
            i = 3;
            break;
        case -3:
            i = 0;
            break;
        case -4:
            i = 1;
            break;
        }
        next_program = i;
        run_overlay("ERR.ALL", 0, 0, 0, -1);
        current_save = 0;
    }
    if (load_game()) {
        next_program = 3;
        run_overlay("ERR.ALL", 0, 0, 0, -1);
    }
    next_program = 0;
    demo_number = 0;
    demo = 0;
    for (;;) {
        movie_asked = 0;
        do {
            if (movie_asked) {
                run_overlay("MOVIE.BIN", 0, 0, 0, -1);
                movie_asked = 0;
            }
            run_overlay("TITLE.ALL", 0, 0, 0, 31);
        } while (movie_asked);
        if (next_program == -1) {
            play_game();
        } else {
            play_demo();
            demo_number++;
            if (demo_number > 3)
                demo_number = 0;
        }
    }
}

void play_game(void)
{
    s16 i, n;

    next_program = 0;
    for (i = 0; i < 8; i++)
        stage_cleared[i] = 0;
    stages_cleared = 0;
    stage = 0;
    last_stage = -1;
    stage_result = stage_end_wait = 0;
    score = best_score = 0;
    navigator = -1;
    navigator_level = 0;
    data_06023AC4.a = data_06023AC4.b = data_06023AC4.d = data_06023AC4.e = 0;
    do {
        run_overlay("SEL_DEMO.ALL", 0, 0, 1, 31);
        if (soft_reset_asked())
            break;
        if (next_program < 0)
            return;
        if (last_stage < 0) {
            if ((u16)navigator <= 6)
                navigator_level = navigator_levels[navigator];
            else
                navigator = -1;
        }
        if (stage_result == 0) {
            player_energy = 0x1000;
            score = 0;
        }
        data_060235E6 = stage_end_asked = 0;
        stage_result = stage_end_wait = 0;
        second_battle = 0;
        last_stage = stage;
        sound_reset_requests();
        set_buttons(pad_type);
        strength = difficulty << 14;
        i = stages_cleared;
        if (i > 2)
            i -= 3;
        if (i > 2)
            i -= 3;
        strength += (u16)i * 0x1800;
        demo = 0;
        ram_060FFC12 = 2;
        slInitSynch();
        install_vblank();
        install_soft_reset();
        slSynch();
        sound_set_map(stage + 1);
        load_stage();
        sound_mark_maps_loaded();
        allow_soft_reset(0);
        data_06026000();
        close_stage();
        if (soft_reset_asked())
            break;
        if (score > best_score)
            best_score = score;
        ram_060FFC12 = 1;
        slSynch();
        install_vblank();
        install_soft_reset();
        slSynch();
        if (stage_result) {
            if (stage_result > 0) {
                stage_cleared[stage]++;
                stages_cleared++;
                if (data_060235DC)
                    stage++;
                if ((u16)stages_cleared > 6)
                    last_stage = -1;
            } else
                last_stage = -1;
        }
    } while (last_stage >= 0);
    if (!soft_reset_asked()) {
        if ((u16)stages_cleared > 6) {
            if ((u16)navigator <= 6) {
                navigators_cleared[navigator] = 1;
                navigator_levels[navigator] = navigator_level;
                n = 0;
                for (i = 0; i < 7; i++)
                    if (navigators_cleared[i])
                        n++;
                navigators_cleared_count = n;
            } else
                navigator = -1;
            run_overlay("END.ALL", 0, 0, 1, -1);
        }
        if (!soft_reset_asked())
            run_overlay("RANK.ALL", 0, 0, 1, -1);
    }
    next_program = 0;
}

void play_demo(void)
{
    u32 a, b;
    u8 c;

    next_program = 0;
    if (demo_number == 0) {
        movie_asked = 0;
        run_overlay("MOVIE.BIN", 0, 0, 0, -1);
    } else {
        stage = demo_number - 1;
        strength = 0x4000;
        player_energy = 0x1000;
        score = best_score = 0;
        data_060235E6 = stage_end_asked = 0;
        stage_result = stage_end_wait = 0;
        second_battle = 0;
        sound_reset_requests();
        set_buttons(0);
        ram_060FFC12 = 2;
        slInitSynch();
        install_vblank();
        install_soft_reset();
        slSynch();
        a = ram_060FFF3C;
        b = random_seed;
        ram_060FFF3C = random_seed = 0x41C64E6D;
        c = navigators_cleared[0];
        if (stage) {
            navigator = stage;
            navigator_level = 0x4000;
        } else {
            navigator = -1;
            navigators_cleared[0] = 0;
        }
        demo = 1;
        sound_set_map(stage + 1);
        load_stage();
        sound_mark_maps_loaded();
        allow_soft_reset(0);
        data_06026000();
        close_stage();
        ram_060FFC12 = 1;
        slInitSynch();
        install_vblank();
        install_soft_reset();
        slSynch();
        ram_060FFF3C = a;
        random_seed = b;
        navigators_cleared[0] = c;
        navigator = -1;
        demo = 1;
        if (!soft_reset_asked() && next_program >= 0) {
            score = best_score = 0;
            run_overlay("RANK.ALL", 0, 0, 1, 8);
        }
    }
}
