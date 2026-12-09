/**
 * @file effj8.c
 * TODO: identify what this effect does
 */

#include "sf33rd/Source/Game/effect/effj8.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/eff05.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/charset.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/rendering/aboutspr.h"
#include "sf33rd/Source/Game/rendering/texcash.h"
#include "sf33rd/Source/Game/stage/bg.h"
#include "sf33rd/Source/Game/stage/bg_sub.h"
#include "sf33rd/Source/Game/stage/ta_sub.h"

/* ===================== Lane B: shallow decomposition =====================
 * Baseline biomarkers: Complex Method (effect_J8_move cc=9,
 * dragonfly_move_0001/0005 cc=11, dragonfly_l/r_move cc=9), Complex
 * Conditional (effect_J8_move:39), Code Duplication (the mirrored l/r
 * dragonfly steps and the 0000/0004 + 0001/0005 pairs).
 *
 * Every header-visible function keeps its exact name, signature and
 * observable behaviour; data tables (effj8_timer_tbl / effj8_y_tbl /
 * effj8_sp_tbl) and the utility bodies (dragonfly_stop_timer,
 * dragonfly_line_set, dragonfly_move_next, effect_J8_init) are verbatim.
 * The restructured parts:
 * - dragonfly_place / dragonfly_bound_step / dragonfly_bound_stop /
 *   dragonfly_timer_step hold the mirrored left/right step bodies; `left`
 *   selects the bound expression, never a different code path;
 * - dragonfly_side_move is the shared l_move/r_move state machine (case-0
 *   fallthrough preserved; case 4 keeps the original double char_move:
 *   once in the frame, once inside the timer step);
 * - dragonfly_dive parameterizes the 0000/0004 pair; the pair's timing
 *   values live in indexed constant tables (original literals);
 * - dragonfly_move_0001/0005 keep their own case skeletons (0001 falls
 *   through case 2 into case 3 and char_moves per case; 0005 char_moves
 *   once at function top and breaks at case 2) over shared bodies
 *   (flight_wait_common / flight_timer / flight_default);
 * - j8_run_active splits effect_J8_move's 3-term run condition with the
 *   same short-circuit order; j8_spawn_frame / j8_flight_frame hold the
 *   former case bodies verbatim.
 */

/* ===================== Effect_J8 move dispatch ===================== */

/* Original case-0 body. */
static void j8_spawn_frame(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    ewk->wu.disp_flag = 1;
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
}

/* Original case-1 run condition (!EXE_flag && !Game_pause && !EXE_obroll),
 * split into single-term guards with the same short-circuit order. */
static int j8_run_active(void) {
    if (EXE_flag != 0) {
        return 0;
    }

    if (Game_pause != 0) {
        return 0;
    }

    return EXE_obroll == 0;
}

/* Original case-1 body. */
static void j8_flight_frame(WORK_Other* ewk) {
    if (compel_dead_check(ewk)) {
        ewk->wu.routine_no[0]++;
        ewk->wu.disp_flag = 0;
        return;
    }

    if (j8_run_active()) {
        dragonfly_move(ewk);
    }

    disp_pos_trans_entry(ewk);
}

void effect_J8_move(WORK_Other* ewk) {
    if (obr_no_disp_check()) {
        return;
    }

    switch (ewk->wu.routine_no[0]) {
    case 0:
        j8_spawn_frame(ewk);
        break;

    case 1:
        j8_flight_frame(ewk);
        break;

    default:
        all_cgps_put_back(&ewk->wu);
        push_effect_work(&ewk->wu);
        break;
    }
}

/* ===================== Dragonfly flight index dispatch ===================== */

void dragonfly_move(WORK_Other* ewk) {
    void (*const dragonfly_move_jp1[8])(WORK_Other*) = {
        dragonfly_move_0000, dragonfly_move_0001, dragonfly_r_move, dragonfly_l_move,
        dragonfly_move_0004, dragonfly_move_0005, dragonfly_l_move, dragonfly_r_move,
    };

    dragonfly_move_jp1[ewk->wu.routine_no[1]](ewk);
}

/* ===================== Static dragonfly step helpers ===================== */

/* Mirrored placement step (original dragonfly_l_move_0 / dragonfly_r_move_0). */
static void dragonfly_place(WORK_Other* ewk, int left) {
    s16 work;

    if (left) {
        ewk->wu.rl_flag = 1;
        ewk->wu.xyz[0].disp.pos = bg_w.bgw[1].r_limit2 + bg_w.pos_offset + 32;
    } else {
        ewk->wu.rl_flag = 0;
        ewk->wu.xyz[0].disp.pos = bg_w.bgw[1].l_limit2 - bg_w.pos_offset - 32;
    }

    work = random_16();
    work &= 7;
    ewk->wu.xyz[1].disp.pos = effj8_y_tbl[work];
    ewk->wu.xyz[1].disp.low = 0;
}

/* Mirrored bound step (original dragonfly_l_move_2 / dragonfly_r_move_2):
 * char_move + both subs, then the side's inner-bound and stall tests. */
static s16 dragonfly_bound_step(WORK_Other* ewk, int left) {
    char_move(&ewk->wu);
    add_x_sub(&ewk->wu);
    add_y_sub(&ewk->wu);

    int inner_bound_hit = left ? (ewk->wu.xyz[0].disp.pos <= bg_w.bgw[1].l_limit2 - bg_w.pos_offset - 24)
                               : (ewk->wu.xyz[0].disp.pos > bg_w.bgw[1].r_limit2 + bg_w.pos_offset + 24);
    if (inner_bound_hit) {
        dragonfly_stop_timer(ewk);
        return 99;
    }

    int sp_stall = left ? (ewk->wu.mvxy.a[0].sp < -0x2FFFF) : (ewk->wu.mvxy.a[0].sp < 0x30001);
    if (sp_stall) {
        return 1;
    }

    return 0;
}

/* Mirrored bound-stop step (original dragonfly_l_move_3 / dragonfly_r_move_3):
 * both subs only (no char_move), then the side's bound/direction tests. */
static s16 dragonfly_bound_stop(WORK_Other* ewk, int left) {
    add_x_sub(&ewk->wu);
    add_y_sub(&ewk->wu);

    int inner_bound_hit = left ? (ewk->wu.xyz[0].disp.pos <= bg_w.bgw[1].l_limit2 - bg_w.pos_offset - 24)
                               : (ewk->wu.xyz[0].disp.pos >= bg_w.bgw[1].r_limit2 + bg_w.pos_offset + 24);
    if (inner_bound_hit) {
        dragonfly_stop_timer(ewk);
        set_char_move_init(&ewk->wu, 0, 6);
        return 99;
    }

    int sp_done = left ? (ewk->wu.mvxy.a[0].sp >= 0) : (ewk->wu.mvxy.a[0].sp <= 0);
    if (sp_done) {
        dragonfly_stop_timer(ewk);
        set_char_move_init(&ewk->wu, 0, 6);
        return 1;
    }

    return 0;
}

/* Timer step (original dragonfly_l_move_4 / dragonfly_r_move_4 - identical). */
static s16 dragonfly_timer_step(WORK_Other* ewk) {
    char_move(&ewk->wu);
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        set_char_move_init(&ewk->wu, 0, 4);
        return 1;
    }

    return 0;
}

/* Shared l_move/r_move state machine frames (case bodies verbatim). */
static void side_place_frame(WORK_Other* ewk, int left) {
    ewk->wu.routine_no[2]++;
    dragonfly_place(ewk, left);
}

static void side_line_frame(WORK_Other* ewk, int left) {
    ewk->wu.routine_no[2]++;

    if (left) {
        dragonfly_l_move_1(ewk);
    } else {
        dragonfly_r_move_1(ewk);
    }
}

/* Original case 4: char_move here AND inside the timer step (double call
 * preserved exactly as in dragonfly_l_move / dragonfly_r_move). */
static void side_timer_frame(WORK_Other* ewk) {
    char_move(&ewk->wu);

    if (dragonfly_timer_step(ewk)) {
        ewk->wu.routine_no[2] = 1;
    }
}

static void side_default_frame(WORK_Other* ewk) {
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        dragonfly_move_next(ewk);
        set_char_move_init(&ewk->wu, 0, 4);
    }
}

/* Shared l_move/r_move state machine (case-0 fallthrough preserved). */
static void dragonfly_side_move(WORK_Other* ewk, int left) {
    switch (ewk->wu.routine_no[2]) {
    case 0:
        side_place_frame(ewk, left);
        /* fallthrough */

    case 1:
        side_line_frame(ewk, left);
        break;

    case 2:
        ewk->wu.routine_no[2] += dragonfly_bound_step(ewk, left);
        break;

    case 3:
        ewk->wu.routine_no[2] += dragonfly_bound_stop(ewk, left);
        break;

    case 4:
        side_timer_frame(ewk);
        break;

    default:
        side_default_frame(ewk);
        break;
    }
}

/* 0000/0004 dive timing values, indexed by `first`: 0 = dragonfly_move_0000,
 * 1 = dragonfly_move_0004 (original literals). */
static const s16 dive_timer_init[2] = { 150, 180 };
static const s32 dive_sp_a0[2] = { -0x32C5F, 0x364FA };
static const s32 dive_sp_a1[2] = { -0x1B4E, -0x27D2 };
static const s16 dive_exit_pos0[2] = { 512, 627 };
static const s16 dive_exit_pos1[2] = { 91, 92 };

/* Original case-0 body of dragonfly_move_0000/0004. */
static void dive_setup(WORK_Other* ewk, int first) {
    ewk->wu.routine_no[2]++;

    if (!first) {
        ewk->wu.rl_flag = 1;
        ewk->wu.xyz[0].disp.pos = bg_w.bgw[1].r_limit2 + bg_w.pos_offset + 32;
        ewk->wu.xyz[0].disp.low = 0;
        ewk->wu.xyz[1].disp.pos = 107;
        ewk->wu.xyz[1].disp.low = 0;
    } else {
        ewk->wu.rl_flag = 0;
    }

    dragonfly_stop_timer(ewk);
}

/* Original case-1 body (dir_timer countdown, then re-arm with the pair's values). */
static void dive_wait(WORK_Other* ewk, int first) {
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        ewk->wu.routine_no[2]++;
        ewk->wu.dir_timer = dive_timer_init[first];
        ewk->wu.mvxy.a[0].sp = dive_sp_a0[first];
        ewk->wu.mvxy.d[0].sp = 0;
        ewk->wu.mvxy.a[1].sp = dive_sp_a1[first];
        ewk->wu.mvxy.d[1].sp = 0;
    }
}

/* Original case-2 body (exit reposition, else keep integrating). */
static void dive_exit(WORK_Other* ewk, int first) {
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        dragonfly_move_next(ewk);
        ewk->wu.xyz[0].disp.pos = dive_exit_pos0[first];
        ewk->wu.xyz[0].disp.low = 0;
        ewk->wu.xyz[1].disp.pos = dive_exit_pos1[first];
        ewk->wu.xyz[1].disp.low = 0;
        return;
    }

    add_x_sub(&ewk->wu);
    add_y_sub(&ewk->wu);
}

/* Shared 0000/0004 dive pattern (first==0 selects the 0000 extras). */
static void dragonfly_dive(WORK_Other* ewk, int first) {
    char_move(&ewk->wu);

    switch (ewk->wu.routine_no[2]) {
    case 0:
        dive_setup(ewk, first);
        break;

    case 1:
        dive_wait(ewk, first);
        break;

    case 2:
        dive_exit(ewk, first);
        break;
    }
}

/* Shared 0001/0005 case-1 body: countdown only. 0001 char_moves before it
 * (per-case char_move); 0005 relies on its function-top char_move. */
static void flight_wait_common(WORK_Other* ewk) {
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        ewk->wu.routine_no[2]++;
    }
}

/* Shared 0001/0005 case-5 body (char_move here, then the side's timer step). */
static void flight_timer(WORK_Other* ewk, int left) {
    char_move(&ewk->wu);

    s16 done = left ? dragonfly_l_move_4(ewk) : dragonfly_r_move_4(ewk);

    if (done) {
        ewk->wu.routine_no[2] = 2;
    }
}

/* Shared 0001/0005 default body. */
static void flight_default(WORK_Other* ewk) {
    ewk->wu.dir_timer--;

    if (ewk->wu.dir_timer <= 0) {
        dragonfly_move_next(ewk);
        set_char_move_init(&ewk->wu, 0, 4);
    }
}

/* ===================== Public dragonfly steps (API-stable forwarders) ===== */

void dragonfly_l_move_0(WORK_Other* ewk) {
    dragonfly_place(ewk, 1);
}

void dragonfly_r_move_0(WORK_Other* ewk) {
    dragonfly_place(ewk, 0);
}

void dragonfly_l_move_1(WORK_Other* ewk) {
    char_move(&ewk->wu);
    dragonfly_line_set(ewk, 0);
}

void dragonfly_r_move_1(WORK_Other* ewk) {
    char_move(&ewk->wu);
    dragonfly_line_set(ewk, 1);
}

s16 dragonfly_l_move_2(WORK_Other* ewk) {
    return dragonfly_bound_step(ewk, 1);
}

s16 dragonfly_r_move_2(WORK_Other* ewk) {
    return dragonfly_bound_step(ewk, 0);
}

s16 dragonfly_l_move_3(WORK_Other* ewk) {
    return dragonfly_bound_stop(ewk, 1);
}

s16 dragonfly_r_move_3(WORK_Other* ewk) {
    return dragonfly_bound_stop(ewk, 0);
}

s16 dragonfly_l_move_4(WORK_Other* ewk) {
    return dragonfly_timer_step(ewk);
}

s16 dragonfly_r_move_4(WORK_Other* ewk) {
    return dragonfly_timer_step(ewk);
}

void dragonfly_l_move(WORK_Other* ewk) {
    dragonfly_side_move(ewk, 1);
}

void dragonfly_r_move(WORK_Other* ewk) {
    dragonfly_side_move(ewk, 0);
}

/* ===================== Flight index patterns ===================== */

void dragonfly_move_0000(WORK_Other* ewk) {
    dragonfly_dive(ewk, 0);
}

void dragonfly_move_0004(WORK_Other* ewk) {
    dragonfly_dive(ewk, 1);
}

/* 0001: char_move per case; case 2 falls through into case 3 (original). */
void dragonfly_move_0001(WORK_Other* ewk) {
    switch (ewk->wu.routine_no[2]) {
    case 0:
        char_move(&ewk->wu);
        ewk->wu.routine_no[2]++;
        ewk->wu.rl_flag = 1;
        dragonfly_stop_timer(ewk);
        break;

    case 1:
        char_move(&ewk->wu);
        flight_wait_common(ewk);
        break;

    case 2:
        ewk->wu.routine_no[2]++;
        dragonfly_l_move_1(ewk);
        /* fallthrough */

    case 3:
        ewk->wu.routine_no[2] += dragonfly_l_move_2(ewk);
        break;

    case 4:
        ewk->wu.routine_no[2] += dragonfly_l_move_3(ewk);
        break;

    case 5:
        flight_timer(ewk, 1);
        break;

    default:
        flight_default(ewk);
        break;
    }
}

/* 0005: single char_move at function top; case 2 breaks (no fallthrough). */
void dragonfly_move_0005(WORK_Other* ewk) {
    char_move(&ewk->wu);

    switch (ewk->wu.routine_no[2]) {
    case 0:
        ewk->wu.routine_no[2]++;
        ewk->wu.rl_flag = 0;
        dragonfly_stop_timer(ewk);
        break;

    case 1:
        flight_wait_common(ewk);
        break;

    case 2:
        ewk->wu.routine_no[2]++;
        dragonfly_r_move_1(ewk);
        break;

    case 3:
        ewk->wu.routine_no[2] += dragonfly_r_move_2(ewk);
        break;

    case 4:
        ewk->wu.routine_no[2] += dragonfly_r_move_3(ewk);
        break;

    case 5:
        flight_timer(ewk, 0);
        break;

    default:
        flight_default(ewk);
        break;
    }
}

/* ===================== Shared data and utilities (verbatim) ===================== */

const s16 effj8_timer_tbl[8] = { 60, 120, 180, 90, 150, 30, 220, 160 };

const s16 effj8_y_tbl[8] = { 128, 80, 96, 160, 176, 112, 144, 168 };

const s32 effj8_sp_tbl[8][4] = { { 0x60000, -0x4000, 0x4000, 0 }, { 0x60000, -0x4800, -0x4000, 0 },
                                 { 0x60000, -0x1000, 0x4000, 0 }, { 0x60000, -0x2000, -0x4000, 0 },
                                 { 0x80000, -0xA000, 0x4000, 0 }, { 0x80000, -0x2000, -0x4000, 0 },
                                 { 0x80000, -0x6000, 0x4000, 0 }, { 0x80000, -0x4000, -0x4000, 0 } };

void dragonfly_stop_timer(WORK_Other* ewk) {
    s16 work = random_16();

    work &= 7;
    ewk->wu.dir_timer = effj8_timer_tbl[work];
}

void dragonfly_line_set(WORK_Other* ewk, s16 dir_type) {
    s16 work = random_16();
    const s32* sp_ptr;

    work &= 7;
    sp_ptr = &effj8_sp_tbl[work][0];

    if (dir_type) {
        ewk->wu.mvxy.a[0].sp = *sp_ptr++;
        ewk->wu.mvxy.d[0].sp = *sp_ptr++;
    } else {
        ewk->wu.mvxy.a[0].sp = -*sp_ptr++;
        ewk->wu.mvxy.d[0].sp = -*sp_ptr++;
    }

    ewk->wu.xyz[0].disp.low = 0;
    ewk->wu.mvxy.a[1].sp = *sp_ptr++;
    ewk->wu.mvxy.d[1].sp = *sp_ptr++;
}

void dragonfly_move_next(WORK_Other* ewk) {
    ewk->wu.routine_no[1]++;
    ewk->wu.routine_no[1] &= 7;
    ewk->wu.routine_no[2] = 0;
    ewk->wu.routine_no[3] = 0;
}

s32 effect_J8_init() {
    WORK_Other* ewk;
    s16 ix;
    s16 i;

    for (i = 0; i < 2; i++) {
        if ((ix = pull_effect_work(4)) == -1) {
            return -1;
        }

        ewk = (WORK_Other*)frw[ix];
        ewk->wu.be_flag = 1;
        ewk->wu.id = 198;
        ewk->wu.work_id = 16;
        ewk->wu.cgromtype = 1;
        ewk->wu.rl_flag = 0;
        ewk->wu.my_col_mode = 0x4200;
        ewk->wu.type = i;
        ewk->wu.dead_f = 1;
        ewk->wu.my_family = 2;
        ewk->wu.my_col_code = 8492;
        ewk->wu.my_mts = 7;
        ewk->wu.my_trans_mode = get_my_trans_mode(ewk->wu.my_mts);

        switch (ewk->wu.type) {
        case 0:
            ewk->wu.routine_no[1] = 4;
            ewk->wu.xyz[0].disp.pos = 16;
            ewk->wu.xyz[1].disp.pos = 120;
            break;
        case 1:
            ewk->wu.routine_no[1] = 0;
            ewk->wu.xyz[0].disp.pos = -1;
            ewk->wu.xyz[1].disp.pos = 104;
            break;
        }

        ewk->wu.my_priority = ewk->wu.position_z = 83;
        ewk->wu.char_index = 4;
        ewk->wu.sync_suzi = 0;
        ewk->wu.char_table[0] = char_add[bg_w.bg_index];
        suzi_offset_set(ewk);
    }

    return 0;
}