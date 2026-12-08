/**
 * @file spgauge.c
 * Super Art Gauge Controller
 */

#include "sf33rd/Source/Game/engine/spgauge.h"
#include "arcade/arcade_balance.h"
#include "common.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/plmain.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/sound/se.h"
#include "sf33rd/Source/Game/system/sysdir.h"
#include "sf33rd/Source/Game/ui/sc_sub.h"

s8 Old_Stop_SG;
s8 Exec_Wipe_F;
s8 time_clear[2];
s16 spg_number;
s16 spg_work;
s16 spg_offset;
s8 time_num;
s8 time_timer;
s8 time_flag[2];
s16 col;
s8 time_operate[2];
s8 sast_now[2];
s8 max2[2];
s8 max_rno2[2];
SPG_DAT spg_dat[2];

const u16 spgauge_tbl[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

const u16 spg1p_npos_tbl[16] = { 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6 };

const u16 spg2p_npos_tbl[16] = { 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41 };

const u16 sa_time_data_tbl[6][2] = { { 0, 16 }, { 4, 20 }, { 8, 24 }, { 12, 28 }, { 8, 24 }, { 4, 20 } };

const u16 sa_color_data2_tbl[3][2] = { { 13, 141 }, { 12, 140 }, { 13, 141 } };

const u16 sagauge_colchg_tbl[4][2] = { { 17, 145 }, { 18, 146 }, { 19, 147 }, { 18, 146 } };

const u16* spgauge_puttbl[2] = { spgauge_tbl, spgauge_tbl };
const u16* spgauge_postbl[2] = { spg1p_npos_tbl, spg2p_npos_tbl };

void spgauge_control(s8 Spg_Num);
void wipe_check();
void satime_ko_after_clear(s8 Stpl_Num);
void sa_time_moji_send();
void samoji_control(s8 Stpl_Num);
void sast_control(s8 Stpl_Num);
void sast_color_chenge(s8 Stpl_Num);
void sagauge_color_chenge(s8 Stpl_Num);
void sa_moji_trans(s8 Stpl_Num, s8 Kind, s8 OnOff);
void sa_gauge_trans(s8 pl_kind);
void spgauge_sound_request(s8 Stpl_Num);
void spgauge_work_clear(s8 Stpl_Num);
void spgauge_wipe_write(s8 Stpl_Num);
void sa_waku_trans(s8 Stpl_Num, s8 Spg_Col);

/* ---------------------------------------------------------------------------
 * Lane C calibration helpers (static, file-local).
 *
 * Behaviour-preserving decomposition of the gauge state machines: the four
 * init prologues, the sast time/max step bodies and the colour-change selects
 * are lifted into shallow predicates and step helpers. Public symbols, the
 * SPG_DAT surface and the data tables are unchanged.
 * --------------------------------------------------------------------------- */

/* Gauge geometry derived from the stock length (shared by the init prologues). */
static void spg_dat_gauge_geometry(s8 pl) {
    spg_dat[pl].mass_len = spg_dat[pl].spg_len - 5;

    if (spg_dat[pl].spg_len & 1) {
        spg_dat[pl].mchar = 5;
    } else {
        spg_dat[pl].mass_len = spg_dat[pl].mass_len - 1;
        spg_dat[pl].mchar = 6;
    }

    spg_dat[pl].mass_len /= 2;
}

/* Per-player gauge reset shared by the four init prologues. `demo` selects
 * the demo-init fields (full stock); otherwise the match-init zeros apply. */
static void spg_dat_player_reset(s8 pl, s8 demo) {
    if (demo) {
        demo_set_sa_full(&super_arts[pl]);
        spg_dat[pl].current_spg = super_arts[pl].gauge_len;
        spg_dat[pl].old_spg = super_arts[pl].gauge_len;
        spg_dat[pl].spg_level = super_arts[pl].store;
        spg_dat[pl].flag = 1;
        spg_dat[pl].kind = 1;
        spg_dat[pl].max_old = 1;
        spg_dat[pl].max_rno = 2;
        spg_dat[pl].time_rno = 5;
    } else {
        spg_dat[pl].current_spg = 0;
        spg_dat[pl].old_spg = 0;
        spg_dat[pl].spg_level = 0;
        spg_dat[pl].flag = 0;
        spg_dat[pl].kind = 0;
        spg_dat[pl].max_old = 0;
        spg_dat[pl].max_rno = 0;
        spg_dat[pl].time_rno = 0;
    }

    spg_dat[pl].spgtbl_ptr = spgauge_puttbl[pl];
    spg_dat[pl].spg_maxlevel = super_arts[pl].store_max;
    spg_dat[pl].spg_len = super_arts[pl].gauge_len / 8;
    spg_dat[pl].spg_dotlen = super_arts[pl].gauge_len;
    spg_dat[pl].flag2 = 0;
    spg_dat[pl].level_flag = 0;
    spg_dat[pl].timer = 51;
    spg_dat[pl].timer2 = 2;
    spg_dat[pl].max = 0;
    spg_dat[pl].gauge_flash_time = 2;
    spg_dat[pl].gauge_flash_col = 0;
    spg_dat[pl].sa_flag = 0;
    spg_dat[pl].ex_flag = 0;
    spg_dat[pl].no_chgcol = 0;
    spg_dat[pl].time_no_clear = 0;
    spg_dat[pl].sa_mukou = 0;
    sa_gauge_flash[pl] = 0;
    spg_dat[pl].spgptbl_ptr = spgauge_postbl[pl];

    if (super_arts[pl].gauge_type == 1) {
        spg_dat[pl].time = 1;
        time_flag[pl] = 1;
    } else {
        spg_dat[pl].time = 0;
        time_flag[pl] = 0;
    }

    spg_dat_gauge_geometry(pl);

    time_operate[pl] = 0;
    sast_now[pl] = 0;
    max2[pl] = 0;
    max_rno2[pl] = 0;
}

/* Colour-number select shared by the colour-change helpers (p0/p1 values). */
static void spg_set_col_number(s8 Stpl_Num, u16 col_p0, u16 col_p1) {
    if (Stpl_Num == 0) {
        spg_dat[0].spgcol_number = col_p0;
    } else {
        spg_dat[1].spgcol_number = col_p1;
    }
}

/* Timer-SA moji send gate for one player. */
static s8 sa_time_player_active(s8 pl) {
    if (time_flag[pl] != 1) {
        return 0;
    }

    return time_operate[pl] == 1;
}

/* kind/timer2 blink toggle shared by the three state-machine step bodies. */
static void sast_timer2_kind_toggle(s8 Stpl_Num) {
    spg_dat[Stpl_Num].timer2--;

    if (spg_dat[Stpl_Num].kind == 0) {
        if (spg_dat[Stpl_Num].timer2 == 0) {
            sa_stock_trans(spg_dat[Stpl_Num].spg_level, 0, Stpl_Num);
            sa_waku_trans(Stpl_Num, 0);
            spg_dat[Stpl_Num].kind = 1;
            spg_dat[Stpl_Num].timer2 = 2;
        }
    } else if (spg_dat[Stpl_Num].timer2 == 0) {
        sa_stock_trans(spg_dat[Stpl_Num].spg_level, 1, Stpl_Num);
        sa_waku_trans(Stpl_Num, 1);
        spg_dat[Stpl_Num].kind = 0;
        spg_dat[Stpl_Num].timer2 = 2;
    }
}

/* EX-gauge hold guard (time case 3 and max case 1 share this condition). */
static s8 sast_ex_gauge_guard(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].ex_flag == 1 && omop_use_ex_gauge_ix[Stpl_Num] == 0) {
        return spg_dat[Stpl_Num].max_old == 1 || max_rno2[Stpl_Num] == 1;
    }

    return 0;
}

/* Max-branch gauge refresh gate (max case 1 tail). */
static s8 sast_max_gauge_gate(s8 Stpl_Num) {
    if (max2[Stpl_Num] != 0) {
        return 0;
    }

    if (spg_dat[Stpl_Num].max_old != 0) {
        return 0;
    }

    return spg_dat[Stpl_Num].sa_mukou == 0;
}

/* Time-branch case 1 gate: (!sa_mukou || timer != 0) && (spg_level == store). */
static s8 sast_time_case1_gate(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].sa_mukou && (spg_dat[Stpl_Num].timer == 0)) {
        return 0;
    }

    return spg_dat[Stpl_Num].spg_level == plw[Stpl_Num].sa->store;
}

/* Time-branch case 0 body. Returns 1 to fall through into case 1, 0 once the
 * case-3 entry takes over. */
static s8 sast_time_case0(s8 Stpl_Num) {
    if (plw[Stpl_Num].sa->ok == -1) {
        spg_dat[Stpl_Num].time_rno = 1;
        return 1;
    }

    if (plw[Stpl_Num].sa->store > spg_dat[Stpl_Num].spg_level) {
        spg_dat[Stpl_Num].current_spg = spg_dat[Stpl_Num].spg_dotlen;
        sa_gauge_trans(Stpl_Num);
        spg_dat[Stpl_Num].spg_level = plw[Stpl_Num].sa->store;
        sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    }

    spg_dat[Stpl_Num].time_rno = 3;
    return 0;
}

/* Time-branch case 1 body. Returns 1 when the jump block must run. */
static s8 sast_time_case1(s8 Stpl_Num) {
    spg_dat[Stpl_Num].timer--;

    if (sast_time_case1_gate(Stpl_Num)) {
        sast_timer2_kind_toggle(Stpl_Num);
        return 0;
    }

    if (spg_dat[Stpl_Num].sa_flag != 0 && spg_dat[Stpl_Num].sa_mukou == 0) {
        sa_waku_trans(Stpl_Num, 1);
        sa_moji_trans(Stpl_Num, 1, 1);
        time_operate[Stpl_Num] = 1;
        sast_color_chenge(Stpl_Num);
        spg_dat[Stpl_Num].time_rno = 2;
        spg_dat[Stpl_Num].no_chgcol = 1;

        spg_dat[Stpl_Num].current_spg = spg_dat[Stpl_Num].spg_dotlen;
        sa_gauge_trans(Stpl_Num);
        return 0;
    }

    return 1;
}

/* Time-branch jump block (reached from case 1 and from case 3 -> case 4). */
static void sast_time_jump(s8 Stpl_Num) {
    time_operate[Stpl_Num] = 0;
    sast_color_chenge(Stpl_Num);
    spg_dat[Stpl_Num].spg_level = plw[Stpl_Num].sa->store;
    sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    sa_waku_trans(Stpl_Num, col);

    if (max2[Stpl_Num] == 0 && spg_dat[Stpl_Num].sa_mukou == 0) {
        sa_gauge_trans(Stpl_Num);
    }

    spg_dat[Stpl_Num].flag = 0;
    spg_dat[Stpl_Num].time_rno = 5;
    spg_dat[Stpl_Num].max_rno = 0;
    spg_dat[Stpl_Num].sa_flag = 0;
    spg_dat[Stpl_Num].ex_flag = 0;
    spg_dat[Stpl_Num].no_chgcol = 0;
    spg_dat[Stpl_Num].sa_mukou = 0;

    spg_dat[Stpl_Num].flag2 = 0;
    sast_now[Stpl_Num] = 0;
}

static void sast_time_run_case1(s8 Stpl_Num) {
    if (!sast_time_case1(Stpl_Num)) {
        return;
    }

    sast_time_jump(Stpl_Num);
}

/* Time-branch case 2 body. */
static void sast_time_case2(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].current_spg > 0 && plw[Stpl_Num].sa->ok == -1) {
        if (spg_dat[Stpl_Num].current_spg != spg_dat[Stpl_Num].old_spg) {
            sa_gauge_trans(Stpl_Num);
        }

        spg_dat[Stpl_Num].old_spg = spg_dat[Stpl_Num].current_spg;
    } else {
        spg_dat[Stpl_Num].time_rno = 4;
    }
}

/* Time-branch case 3 body (also the goto case_3 entry). Returns:
 * 2 = timer blink path handled; 1 = EX-gauge hold (post-switch A);
 * 0 = fall through into case 4. */
static s8 sast_time_case3_body(s8 Stpl_Num) {
    spg_dat[Stpl_Num].timer--;

    if (spg_dat[Stpl_Num].timer) {
        sast_timer2_kind_toggle(Stpl_Num);
        return 2;
    }

    if (sast_ex_gauge_guard(Stpl_Num)) {
        return 1;
    }

    if (plw[Stpl_Num].sa->store == plw[Stpl_Num].sa->store_max) {
        max2[Stpl_Num] = 1;
    }

    if (spg_dat[Stpl_Num].sa_mukou == 1) {
        max2[Stpl_Num] = 0;
    }

    spg_dat[Stpl_Num].time_rno = 4;
    return 0;
}

/* EX-gauge hold commit shared by the post-switch A and post-switch B blocks. */
static void sast_ex_hold_commit(s8 Stpl_Num) {
    sast_color_chenge(Stpl_Num);
    sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    sa_waku_trans(Stpl_Num, col);

    spg_dat[Stpl_Num].flag = 1;
    spg_dat[Stpl_Num].max_old = 1;
    spg_dat[Stpl_Num].max_rno = 2;
    spg_dat[Stpl_Num].sa_flag = 0;
    spg_dat[Stpl_Num].ex_flag = 0;
    spg_dat[Stpl_Num].sa_mukou = 0;
    spg_dat[Stpl_Num].flag2 = 0;

    max2[Stpl_Num] = 0;
    max_rno2[Stpl_Num] = 0;
    sast_now[Stpl_Num] = 0;
}

/* Post-switch A block (EX-gauge hold exit from time case 3). */
static void sast_time_post_a(s8 Stpl_Num) {
    sast_ex_hold_commit(Stpl_Num);

    spg_dat[Stpl_Num].time_rno = 5;
    spg_dat[Stpl_Num].no_chgcol = 0;
}

/* Time-branch case 4 body. */
static void sast_time_case4_body(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].sa_mukou == 0) {
        sa_moji_trans(Stpl_Num, 1, 0);
        spg_dat[Stpl_Num].max_old = 0;
    }
}

/* case_3 entry: handles all three case-3 outcomes. */
static void sast_time_enter_case3(s8 Stpl_Num) {
    s8 outcome = sast_time_case3_body(Stpl_Num);

    if (outcome == 2) {
        return;
    }

    if (outcome == 1) {
        sast_time_post_a(Stpl_Num);
        return;
    }

    sast_time_case4_body(Stpl_Num);
    sast_time_jump(Stpl_Num);
}

/* case 0 entry: fallthrough into case 1 or handoff to the case-3 entry. */
static void sast_time_enter_case0(s8 Stpl_Num) {
    if (sast_time_case0(Stpl_Num)) {
        sast_time_run_case1(Stpl_Num);
    } else {
        sast_time_enter_case3(Stpl_Num);
    }
}

/* Whole time branch of sast_control; every path terminates here. */
static void sast_time_branch(s8 Stpl_Num) {
    switch (spg_dat[Stpl_Num].time_rno) {
    case 0:
        sast_time_enter_case0(Stpl_Num);
        break;

    case 1:
        sast_time_run_case1(Stpl_Num);
        break;

    case 2:
        sast_time_case2(Stpl_Num);
        break;

    case 3:
        sast_time_enter_case3(Stpl_Num);
        break;

    case 4:
        sast_time_case4_body(Stpl_Num);
        sast_time_jump(Stpl_Num);
        break;

    default:
    case 5:
        sast_now[Stpl_Num] = 0;
        break;
    }
}

/* Max-branch case 0 body. */
static void sast_max_case0(s8 Stpl_Num) {
    if (plw[Stpl_Num].sa->store > spg_dat[Stpl_Num].spg_level) {
        spg_dat[Stpl_Num].current_spg = spg_dat[Stpl_Num].spg_dotlen;
        sa_gauge_trans(Stpl_Num);
        spg_dat[Stpl_Num].spg_level = plw[Stpl_Num].sa->store;
        sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    }

    spg_dat[Stpl_Num].max_rno = 1;
}

/* Max-branch case 1 body. Returns: 2 = timer blink path; 1 = EX-gauge hold
 * (post-switch B); 0 = completed (caller runs the case-2 tail). */
static s8 sast_max_case1(s8 Stpl_Num) {
    spg_dat[Stpl_Num].timer--;

    if (spg_dat[Stpl_Num].timer) {
        sast_timer2_kind_toggle(Stpl_Num);
        return 2;
    }

    if (plw[Stpl_Num].sa->store == plw[Stpl_Num].sa->store_max) {
        max2[Stpl_Num] = 1;
    }

    if (spg_dat[Stpl_Num].sa_mukou == 1) {
        max2[Stpl_Num] = 0;
    }

    if (sast_ex_gauge_guard(Stpl_Num)) {
        return 1;
    }

    if (spg_dat[Stpl_Num].max_old != 0 && spg_dat[Stpl_Num].sa_mukou == 0) {
        sa_moji_trans(Stpl_Num, 0, 0);
        spg_dat[Stpl_Num].max_old = 0;
    }

    sast_color_chenge(Stpl_Num);
    spg_dat[Stpl_Num].spg_level = plw[Stpl_Num].sa->store;
    sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    sa_waku_trans(Stpl_Num, col);

    if (sast_max_gauge_gate(Stpl_Num)) {
        sa_gauge_trans(Stpl_Num);
    }

    spg_dat[Stpl_Num].flag = 0;
    spg_dat[Stpl_Num].max_rno = 2;
    spg_dat[Stpl_Num].sa_flag = 0;
    spg_dat[Stpl_Num].ex_flag = 0;
    spg_dat[Stpl_Num].sa_mukou = 0;

    spg_dat[Stpl_Num].flag2 = 0;
    sast_now[Stpl_Num] = 0;
    return 0;
}

static void sast_max_run_case1(s8 Stpl_Num) {
    s8 outcome = sast_max_case1(Stpl_Num);

    if (outcome == 2) {
        return;
    }

    if (outcome == 1) {
        sast_ex_hold_commit(Stpl_Num);
        return;
    }

    sast_now[Stpl_Num] = 0;
}

/* Whole max branch of sast_control. */
static void sast_max_branch(s8 Stpl_Num) {
    switch (spg_dat[Stpl_Num].max_rno) {
    case 0:
        sast_max_case0(Stpl_Num);
        sast_max_run_case1(Stpl_Num);
        break;

    case 1:
        sast_max_run_case1(Stpl_Num);
        break;

    default:
    case 2:
        sast_now[Stpl_Num] = 0;
        break;
    }
}

/* Second-flash branch gate: sast_now == 0 && flag2 == 0 && sa_gauge_flash != 0. */
static s8 spg_second_flash_gate(s8 Spg_Num) {
    if (sast_now[Spg_Num] != 0) {
        return 0;
    }

    if (spg_dat[Spg_Num].flag2 != 0) {
        return 0;
    }

    return sa_gauge_flash[Spg_Num] != 0;
}

/* Full-stock gate: store == store_max && max_old == 0 && max == 0. */
static s8 spg_full_store_max_gate(s8 Spg_Num) {
    if (plw[Spg_Num].sa->store != plw[Spg_Num].sa->store_max) {
        return 0;
    }

    if (spg_dat[Spg_Num].max_old != 0) {
        return 0;
    }

    return spg_dat[Spg_Num].max == 0;
}

/* Flash-ex branch body (first branch of spgauge_control). */
static void spg_flash_ex_branch(s8 Spg_Num) {
    spgauge_sound_request(Spg_Num);

    if (Conclusion_Flag != 0) {
        spg_dat[Spg_Num].sa_mukou = 1;
    }

    spg_dat[Spg_Num].max = 0;
    spg_dat[Spg_Num].max_rno = 0;
    spg_dat[Spg_Num].flag = 1;
    spg_dat[Spg_Num].flag2 = 1;
    spg_dat[Spg_Num].time_rno = 0;
    spg_dat[Spg_Num].timer2 = 2;
    spg_dat[Spg_Num].kind = 0;
    spg_dat[Spg_Num].no_chgcol = 0;
    spg_dat[Spg_Num].ex_flag = 1;
    spg_dat[Spg_Num].timer = 16;
    sa_gauge_flash[Spg_Num] &= ~2;
}

/* ok/mp sub-branch of the second-flash branch. */
static void spg_sA_ok_mp_branch(s8 Spg_Num) {
    spg_dat[Spg_Num].sa_flag = 1;
    spg_dat[Spg_Num].timer = 51;

    if (Conclusion_Flag != 0) {
        if ((spg_dat[Spg_Num].time) == 1) {
            spg_dat[Spg_Num].time_no_clear = 1;
        }

        if (My_char[Spg_Num] == CHAR_GILL && (plw[Spg_Num].sa->ok == -1)) {
            spg_dat[Spg_Num].sa_mukou = 0;
        } else {
            spg_dat[Spg_Num].sa_mukou = 1;
        }
    }

    sa_gauge_flash[Spg_Num] &= ~4;
}

/* Second-flash branch body (second branch of spgauge_control). */
static void spg_second_flash_branch(s8 Spg_Num) {
    spgauge_sound_request(Spg_Num);

    if (super_arts[Spg_Num].gt2 == 1) {
        spg_dat[Spg_Num].time = 1;
        time_flag[Spg_Num] = 1;
    } else {
        spg_dat[Spg_Num].time = 0;
        time_flag[Spg_Num] = 0;
    }

    if (spg_full_store_max_gate(Spg_Num)) {
        spg_dat[Spg_Num].max = 1;
    } else {
        spg_dat[Spg_Num].max = 0;
    }

    spg_dat[Spg_Num].flag = 1;
    spg_dat[Spg_Num].flag2 = 1;
    spg_dat[Spg_Num].max_rno = 0;
    spg_dat[Spg_Num].time_rno = 0;
    spg_dat[Spg_Num].timer2 = 2;
    spg_dat[Spg_Num].kind = 0;
    spg_dat[Spg_Num].no_chgcol = 0;

    if (plw[Spg_Num].sa->ok == -1 || plw[Spg_Num].sa->mp == -1) {
        spg_sA_ok_mp_branch(Spg_Num);
    } else {
        spg_dat[Spg_Num].timer = 25;
        sa_gauge_flash[Spg_Num] &= ~1;
    }
}

/* Colour-change gate: (ex != 0 || ex_flag == 1 || sa_flag == 1) && !Game_pause. */
static s8 spg_color_chg_gate(s8 Spg_Num) {
    if (Game_pause) {
        return 0;
    }

    if (plw[Spg_Num].sa->ex != 0) {
        return 1;
    }

    if (spg_dat[Spg_Num].ex_flag == 1) {
        return 1;
    }

    return spg_dat[Spg_Num].sa_flag == 1;
}

/* Gauge refresh gate: max2 != 1 && max == 0 && flag == 0 && max_old == 0 && time_no_clear == 0. */
static s8 spg_trans_gate(s8 Spg_Num) {
    if (max2[Spg_Num] == 1) {
        return 0;
    }

    if (spg_dat[Spg_Num].max != 0) {
        return 0;
    }

    if (spg_dat[Spg_Num].flag == 0) {
        return 0;
    }

    if (spg_dat[Spg_Num].max_old != 0) {
        return 0;
    }

    return spg_dat[Spg_Num].time_no_clear == 0;
}

/* Gauge sync tail of spgauge_control. */
static void spg_gauge_sync(s8 Spg_Num) {
    if (spg_dat[Spg_Num].current_spg != plw[Spg_Num].sa->gauge.s.h || spg_dat[Spg_Num].max != 0) {
        if (spg_dat[Spg_Num].max) {
            spg_dat[Spg_Num].current_spg = spg_dat[Spg_Num].spg_dotlen;
        } else {
            spg_dat[Spg_Num].current_spg = plw[Spg_Num].sa->gauge.s.h;
        }

        if (spg_trans_gate(Spg_Num)) {
            sa_gauge_trans(Spg_Num);
        }
    }
}

/* Arcade-balance wipe gate: ArcadeBalance_IsEnabled() && Exec_Wipe != 0 && Exec_Wipe_F == 0. */
static s8 spg_wipe_balance_gate(void) {
    if (!ArcadeBalance_IsEnabled()) {
        return 0;
    }

    return Exec_Wipe != 0 && Exec_Wipe_F == 0;
}

/* Wipe-frame gauge restore for one player. */
static void spg_wipe_restore_player(s8 pl) {
    if (spg_dat[pl].time == 1 && time_clear[pl] == 1) {
        plw[pl].sa->gauge.s.h = plw[pl].sa->bacckup_g_h;
        spg_dat[pl].current_spg = plw[pl].sa->gauge.s.h;
    }
}

/* Wipe-start meter clear for one player. */
static void spg_wipe_player_clear(s8 pl) {
    if (spg_dat[pl].time == 1 && time_clear[pl] == 1) {
        if (spg_dat[pl].time_no_clear == 0) {
            spgauge_work_clear(pl);

            if (pl == 0) {
                sc_clear(1, 25, 4, 26);
            } else {
                sc_clear(43, 25, 46, 26);
            }

            sast_color_chenge(pl);
            spgauge_wipe_write(pl);
        } else {
            satime_ko_after_clear(pl);
        }
    }
}

/* Idle-path meter bookkeeping for one player. */
static void spg_wipe_idle_player(s8 pl) {
    if (spg_dat[pl].time_no_clear == 1 || plw[pl].sa->ok == -1) {
        plw[pl].sa->ok = 0;
        time_clear[pl] = 1;
        spg_dat[pl].spg_level = plw[pl].sa->store;
    }
}

/* sa_moji_trans kind 0 body. */
static void sa_moji_kind0(s8 Stpl_Num, s8 OnOff) {
    if (OnOff) {
        spg_dat[Stpl_Num].current_spg = spg_dat[Stpl_Num].spg_dotlen;
        sa_gauge_trans(Stpl_Num);
        max_mark_write(Stpl_Num, spg_dat[Stpl_Num].spg_len, spg_dat[Stpl_Num].mchar, spg_dat[Stpl_Num].mass_len);
        return;
    }

    if (max2[Stpl_Num] == 0) {
        sa_gauge_trans(Stpl_Num);
    }
}

/* sa_moji_trans kind 1 body (both players). */
static void sa_moji_kind1(s8 Stpl_Num, s8 OnOff) {
    if (Stpl_Num == 0) {
        if (OnOff) {
            scfont_sqput2(1, 25, 11, 0, 2, sa_time_data_tbl[time_num][0], 0, 4, 2);
            scfont_sqput2(1, 27, 11, 0, 0, 13, 12, 2, 1);
            return;
        }

        sc_clear(1, 25, 4, 26);
        sc_clear(1, 27, 2, 27);
        return;
    }

    if (OnOff) {
        scfont_sqput2(43, 25, 11, 0, 2, sa_time_data_tbl[time_num][1], 0, 4, 2);
        scfont_sqput2(45, 27, 11, 0, 0, 14, 8, 2, 1);
        return;
    }

    sc_clear(43, 25, 46, 26);
    sc_clear(45, 27, 46, 27);
}

/* sagauge p1 paint gate: max == 1 || max_old == 1 || spg_level == spg_maxlevel. */
static s8 sagauge_p1_max_gate(void) {
    if (spg_dat[1].max == 1) {
        return 1;
    }

    if (spg_dat[1].max_old == 1) {
        return 1;
    }

    return spg_dat[1].spg_level == spg_dat[1].spg_maxlevel;
}

void spgauge_cont_init() {
    s8 lpy;

    Sa_frame_Clear();

    for (lpy = 0; lpy < 2; lpy++) {
        spg_dat_player_reset(lpy, 0);
    }

    spg_dat[0].spgcol_number = 17;
    spg_dat[1].spgcol_number = 145;
    sa_stock_trans(0, 0, 0);
    sa_stock_trans(0, 0, 1);
    sa_waku_trans(0, 0);
    sa_waku_trans(1, 0);
    sa_gauge_trans(0);
    sa_gauge_trans(1);
    Old_Stop_SG = 0;
    Exec_Wipe_F = 0;
    time_clear[0] = 0;
    time_clear[1] = 0;
    spg_offset = 0;
    time_num = 0;
    time_timer = 3;
    col = 0;
}

void spgauge_cont_demo_init() {
    s8 lpy;

    Sa_frame_Clear();

    for (lpy = 0; lpy < 2; lpy++) {
        spg_dat_player_reset(lpy, 1);
    }

    spg_dat[0].spgcol_number = 17;
    spg_dat[1].spgcol_number = 145;
    sa_stock_trans(spg_dat[0].spg_maxlevel, 1, 0);
    sa_stock_trans(spg_dat[1].spg_maxlevel, 1, 1);
    sa_waku_trans(0, 1);
    sa_waku_trans(1, 1);
    sa_gauge_trans(0);
    sa_gauge_trans(1);
    sa_moji_trans(0, 0, 1);
    sa_moji_trans(1, 0, 1);
    Old_Stop_SG = 0;
    Exec_Wipe_F = 0;
    time_clear[0] = 0;
    time_clear[1] = 0;
    spg_offset = 0;
    time_num = 0;
    time_timer = 3;
    col = 1;
}

void spgauge_cont_main() {
    u8 i;

    for (i = 0; i < 2; i++) {
        spgauge_base_put(i, spg_dat[i].spg_len);
    }

    if ((Game_pause & 0x80) || EXE_flag) {
        return;
    }

    if (Stop_SG) {
        wipe_check();
        Old_Stop_SG = Stop_SG;
        return;
    }

    if (Old_Stop_SG) {
        Old_Stop_SG = 0;
        Exec_Wipe_F = 0;
        time_clear[0] = 0;
        time_clear[1] = 0;
    }

    sa_time_moji_send();

    if (gauge_stop_flag[0] == 0) {
        spgauge_control(0);
    }

    if (gauge_stop_flag[1] == 0) {
        spgauge_control(1);
    }
}

void sag_bug_fix(s32 side) {
    spg_dat[side].max = spg_dat[side].max_old = spg_dat[side].max_rno = 0;
}

void spgauge_control(s8 Spg_Num) {
    if (sa_gauge_flash[Spg_Num] != 0 && plw[Spg_Num].sa->ex == -1) {
        spg_flash_ex_branch(Spg_Num);
    } else if (spg_second_flash_gate(Spg_Num)) {
        spg_second_flash_branch(Spg_Num);
    }

    if (spg_dat[Spg_Num].max) {
        samoji_control(Spg_Num);
    } else if (spg_dat[Spg_Num].flag) {
        sast_control(Spg_Num);
    }

    if (spg_color_chg_gate(Spg_Num)) {
        sagauge_color_chenge(Spg_Num);
    }

    spg_gauge_sync(Spg_Num);
}

void wipe_check() { // 🟡 CPS3 clears an active timer-SA meter at wipe start
    if (!Old_Stop_SG) {
        spg_wipe_idle_player(0);
        spg_wipe_idle_player(1);
        return;
    }

    if (spg_wipe_balance_gate()) {
        // Stop_SG is raised one frame before WipeOut advances; CPS3 clears on that first wipe frame.
        spg_wipe_restore_player(0);
        spg_wipe_restore_player(1);

        // Preserve the pending post-wipe UI cleanup while remembering that the meter state is committed.
        Exec_Wipe_F = -1;
    }

    if (Exec_Wipe != 0) {
        return;
    }

    if (Exec_Wipe_F == 1) {
        return;
    }

    Exec_Wipe_F = 1;

    spg_wipe_player_clear(0);
    spg_wipe_player_clear(1);
}

void satime_ko_after_clear(s8 Stpl_Num) {
    spg_dat[Stpl_Num].max = 0;

    if (plw[Stpl_Num].sa->store == spg_dat[Stpl_Num].spg_maxlevel) {
        spg_dat[Stpl_Num].max_old = 1;
        spg_dat[Stpl_Num].max_rno = 2;
    } else {
        spg_dat[Stpl_Num].max_old = 0;
        spg_dat[Stpl_Num].max_rno = 0;
    }

    spg_dat[Stpl_Num].kind = 1;
    spg_dat[Stpl_Num].timer2 = 2;
    spg_dat[Stpl_Num].time_rno = 5;
    spg_dat[Stpl_Num].time_no_clear = 0;
    plw[Stpl_Num].sa->gauge.s.h = spg_dat[Stpl_Num].current_spg = plw[Stpl_Num].sa->bacckup_g_h;
    plw[Stpl_Num].sa->bacckup_g_h = 0;
}

void sa_time_moji_send() {
    if (time_flag[0] == 0 && time_flag[1] == 0) {
        return;
    }

    time_timer--;

    if (time_timer != 0) {
        return;
    }

    if (sa_time_player_active(0)) {
        scfont_sqput2(1, 25, 11, 0, 2, sa_time_data_tbl[time_num][0], 0, 4, 2);
    }

    if (sa_time_player_active(1)) {
        scfont_sqput2(43, 25, 11, 0, 2, sa_time_data_tbl[time_num][1], 0, 4, 2);
    }

    time_timer = 3;

    if (time_num == 5) {
        time_num = 0;
        return;
    }

    time_num++;
}

void samoji_control(s8 Stpl_Num) {
    switch (spg_dat[Stpl_Num].max_rno) {
    case 0:
        max2[Stpl_Num] = 0;
        max_rno2[Stpl_Num] = 1;
        sa_moji_trans(Stpl_Num, 0, 1);
        spg_dat[Stpl_Num].spg_level = plw[Stpl_Num].sa->store;
        sa_stock_trans(spg_dat[Stpl_Num].spg_level, 1, Stpl_Num);
        sa_waku_trans(Stpl_Num, 1);
        sagauge_color_chenge(Stpl_Num);
        spg_dat[Stpl_Num].max_rno = 1;
        break;

    case 1:
        spg_dat[Stpl_Num].timer--;

        if (spg_dat[Stpl_Num].timer) {
            spg_dat[Stpl_Num].timer2--;

            if (spg_dat[Stpl_Num].timer2 != 0) {
                break;
            }

            spg_dat[Stpl_Num].kind++;

            if (spg_dat[Stpl_Num].kind == 3) {
                spg_dat[Stpl_Num].kind = 0;
            }

            sa_waku_trans(Stpl_Num, spg_dat[Stpl_Num].kind);
            sa_stock_trans(spg_dat[Stpl_Num].spg_level, spg_dat[Stpl_Num].kind, Stpl_Num);
            spg_dat[Stpl_Num].timer2 = 1;
        } else {
            sa_waku_trans(Stpl_Num, 1);
            sa_stock_trans(spg_dat[Stpl_Num].spg_level, 1, Stpl_Num);
            spg_dat[Stpl_Num].max = 0;
            spg_dat[Stpl_Num].max_old = 1;
            spg_dat[Stpl_Num].kind = 1;
            spg_dat[Stpl_Num].timer2 = 2;
            spg_dat[Stpl_Num].max_rno = 2;
            spg_dat[Stpl_Num].time_rno = 5;
            spg_dat[Stpl_Num].flag2 = 0;
            max_rno2[Stpl_Num] = 0;
        }

        break;

    case 2:
        break;
    }
}

void sast_control(s8 Stpl_Num) {
    sast_now[Stpl_Num] = 1;

    if (spg_dat[Stpl_Num].time) {
        sast_time_branch(Stpl_Num);
        return;
    }

    sast_max_branch(Stpl_Num);
}

void sast_color_chenge(s8 Stpl_Num) {
    if (plw[Stpl_Num].sa->gauge_type == 1 && plw[Stpl_Num].sa->ok == -1) {
        col = 1;
        spg_set_col_number(Stpl_Num, 14, 142);
        return;
    }

    if (plw[Stpl_Num].sa->store) {
        col = 1;
        spg_set_col_number(Stpl_Num, 18, 146);
        return;
    }

    col = 0;
    spg_set_col_number(Stpl_Num, 17, 145);
}

void sa_color_chenge(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].kind) {
        spg_set_col_number(Stpl_Num, 18, 146);
    } else {
        spg_set_col_number(Stpl_Num, 17, 145);
    }
}

void sagauge_color_chenge(s8 Stpl_Num) {
    if (spg_dat[Stpl_Num].no_chgcol) {
        return;
    }

    spg_dat[Stpl_Num].gauge_flash_time--;

    if (spg_dat[Stpl_Num].gauge_flash_time != 0) {
        return;
    }

    spg_dat[Stpl_Num].gauge_flash_time = 2;

    if (Stpl_Num == 0) {
        sq_paint_chenge(6, 26, spg_dat[0].spg_len, 1, sagauge_colchg_tbl[spg_dat[0].gauge_flash_col][0]);
    } else if (sagauge_p1_max_gate()) {
        sq_paint_chenge(
            42 - spg_dat[1].spg_len, 26, spg_dat[1].mass_len, 1, sagauge_colchg_tbl[spg_dat[1].gauge_flash_col][1]);
        sq_paint_chenge(42 - spg_dat[1].spg_len + spg_dat[1].mass_len,
                        26,
                        spg_dat[1].mchar,
                        1,
                        sagauge_colchg_tbl[spg_dat[1].gauge_flash_col][0]);
        sq_paint_chenge(42 - spg_dat[1].spg_len + spg_dat[1].mass_len + spg_dat[1].mchar,
                        26,
                        spg_dat[1].mass_len,
                        1,
                        sagauge_colchg_tbl[spg_dat[1].gauge_flash_col][1]);
    } else {
        sq_paint_chenge(
            42 - spg_dat[1].spg_len, 26, spg_dat[1].spg_len, 1, sagauge_colchg_tbl[spg_dat[1].gauge_flash_col][1]);
    }

    if (spg_dat[Stpl_Num].gauge_flash_col == 3) {
        spg_dat[Stpl_Num].gauge_flash_col = 0;
    } else {
        spg_dat[Stpl_Num].gauge_flash_col++;
    }

    spg_dat[Stpl_Num].spgcol_number = sagauge_colchg_tbl[spg_dat[Stpl_Num].gauge_flash_col][Stpl_Num];
}

void sa_moji_trans(s8 Stpl_Num, s8 Kind, s8 OnOff) {
    switch (Kind) {
    case 0:
        sa_moji_kind0(Stpl_Num, OnOff);
        break;

    default:
    case 1:
        sa_moji_kind1(Stpl_Num, OnOff);
        break;
    }
}

void sa_gauge_trans(s8 pl_kind) {
    s8 i;
    s16 len;
    const u16* sa_char_ptr;

    spg_work = 0;
    spg_number = 0;
    sa_char_ptr = *spgauge_puttbl;
    len = super_arts[pl_kind].gauge_len / 8;

    for (i = 0; i < len; i++) {
        spg_work += 8;

        if (spg_work >= spg_dat[pl_kind].current_spg) {
            if (spg_dat[pl_kind].current_spg >= (spg_work - 8)) {
                spg_offset = spg_dat[pl_kind].current_spg - (i * 8);
                scfont_put2((&spg_dat[pl_kind].spgptbl_ptr[spg_number])[16 - len],
                            26,
                            spg_dat[pl_kind].spgcol_number,
                            0,
                            sa_char_ptr[spg_offset],
                            11);
            } else {
                scfont_put2((&spg_dat[pl_kind].spgptbl_ptr[spg_number])[16 - len],
                            26,
                            spg_dat[pl_kind].spgcol_number,
                            0,
                            0,
                            11);
            }
        } else {
            scfont_put2(
                (&spg_dat[pl_kind].spgptbl_ptr[spg_number])[16 - len], 26, spg_dat[pl_kind].spgcol_number, 0, 8, 11);
        }

        spg_number++;
    }
}

void spgauge_sound_request(s8 Stpl_Num) {
    if (plw[Stpl_Num].sa->store > spg_dat[Stpl_Num].spg_level) {
        Sound_SE(Stpl_Num + 107);
    }
}

void spgauge_work_clear(s8 Stpl_Num) {
    plw[Stpl_Num].sa->gauge.s.h = spg_dat[Stpl_Num].current_spg = plw[Stpl_Num].sa->bacckup_g_h;
    plw[Stpl_Num].sa->bacckup_g_h = 0;
    spg_dat[Stpl_Num].old_spg = spg_dat[Stpl_Num].current_spg;
    spg_dat[Stpl_Num].flag = 0;
    spg_dat[Stpl_Num].flag2 = 0;
    spg_dat[Stpl_Num].level_flag = 0;

    if (plw[Stpl_Num].sa->store) {
        spg_dat[Stpl_Num].timer = 0;
        spg_dat[Stpl_Num].time_rno = 5;
    } else {
        spg_dat[Stpl_Num].timer = 51;
        spg_dat[Stpl_Num].time_rno = 0;
    }

    spg_dat[Stpl_Num].timer2 = 2;
    spg_dat[Stpl_Num].kind = 0;
    spg_dat[Stpl_Num].max = 0;
    spg_dat[Stpl_Num].max_old = 0;
    spg_dat[Stpl_Num].max_rno = 0;
    spg_dat[Stpl_Num].gauge_flash_time = 2;
    spg_dat[Stpl_Num].gauge_flash_col = 0;
    spg_dat[Stpl_Num].sa_flag = 0;
    spg_dat[Stpl_Num].ex_flag = 0;
    spg_dat[Stpl_Num].no_chgcol = 0;
    spg_dat[Stpl_Num].time_no_clear = 0;
    spg_dat[Stpl_Num].sa_mukou = 0;
    sa_gauge_flash[Stpl_Num] = 0;
    sa_color_chenge(Stpl_Num);
    time_operate[Stpl_Num] = 0;
    sast_now[Stpl_Num] = 0;
    max2[Stpl_Num] = 0;
}

void spgauge_wipe_write(s8 Stpl_Num) {
    sa_stock_trans(spg_dat[Stpl_Num].spg_level, col, Stpl_Num);
    sa_gauge_trans(Stpl_Num);
    sa_waku_trans(Stpl_Num, col);
}

void sa_waku_trans(s8 Stpl_Num, s8 Spg_Col) {
    s8 lpy;

    sc_ram_to_vram(Stpl_Num + (Spg_Col * 2));

    if (Stpl_Num == 0) {
        for (lpy = 0; lpy < spg_dat[0].spg_len; lpy++) {
            scfont_put2(lpy + 6, 27, sa_color_data2_tbl[Spg_Col][0], 0, 15, 12);
        }

        if (cmd_sel[0] == 0 && no_sa[0] == 0) {
            sa_number_write(0, lpy + 6);
        } else {
            scfont_sqput2(lpy + 6, 26, 14, 0, 2, 27, 2, 1, 2);
        }

        sa_fullstock_trans(spg_dat[0].spg_maxlevel, Spg_Col, 0);
        return;
    }

    for (lpy = 0; lpy < spg_dat[1].spg_len; lpy++) {
        scfont_put2(41 - lpy, 27, sa_color_data2_tbl[Spg_Col][1], 0, 15, 12);
    }

    if (cmd_sel[1] == 0 && no_sa[1] == 0) {
        sa_number_write(1, 40 - lpy);
    } else {
        scfont_sqput2(41 - lpy, 26, 142, 1, 2, 27, 2, 1, 2);
    }

    sa_fullstock_trans(spg_dat[1].spg_maxlevel, Spg_Col, 1);
}

void tr_spgauge_cont_init(s8 pl) {
    Sa_frame_Clear2(pl);
    spg_dat_player_reset(pl, 0);

    if (pl == 0) {
        spg_dat[0].spgcol_number = 17;
    } else {
        spg_dat[1].spgcol_number = 145;
    }

    sa_stock_trans(0, 0, pl);
    sa_waku_trans(pl, 0);
    sa_gauge_trans(pl);
    Old_Stop_SG = 0;
    Exec_Wipe_F = 0;
    time_clear[pl] = 0;
    spg_offset = 0;
    time_num = 0;
    time_timer = 3;
    col = 0;
}

void tr_spgauge_cont_init2(s8 pl) {
    Sa_frame_Clear2(pl);
    spg_dat_player_reset(pl, 1);

    if (pl == 0) {
        spg_dat[0].spgcol_number = 17;
    } else {
        spg_dat[1].spgcol_number = 145;
    }

    sa_stock_trans(spg_dat[pl].spg_maxlevel, 1, pl);
    sa_waku_trans(pl, 1);
    sa_gauge_trans(pl);
    sa_moji_trans(pl, 0, 1);
    Old_Stop_SG = 0;
    Exec_Wipe_F = 0;
    time_clear[pl] = 0;
    spg_offset = 0;
    time_num = 0;
    time_timer = 3;
    col = 1;
}
