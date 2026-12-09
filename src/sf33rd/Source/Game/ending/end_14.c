/**
 * @file end_14.c
 * Akuma/Gouki's Ending
 */

#include "sf33rd/Source/Game/ending/end_14.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effe6.h"
#include "sf33rd/Source/Game/effect/efff9.h"
#include "sf33rd/Source/Game/ending/end_data.h"
#include "sf33rd/Source/Game/ending/end_main.h"
#include "sf33rd/Source/Game/sound/se.h"
#include "sf33rd/Source/Game/stage/bg.h"
#include "sf33rd/Source/Game/stage/bg_data.h"
#include "sf33rd/Source/Game/system/sys_sub.h"
#include "sf33rd/Source/Game/ui/sc_sub.h"

/* ===================== Lane B: shallow decomposition =====================
 * Baseline biomarkers: Bumpy Road Ahead (end_e00_2000, red), Overall Code
 * Complexity, Complex Method (end_e00_0000 cc=15, end_e01_0000 cc=13,
 * end_e00_6000 cc=11, end_e00_3000/2000 cc=10, end_e00_7000/4000 cc=9),
 * Code Duplication (col_sub pair, e01_7000/e02_7000, e02_2000/3000/7000).
 *
 * Behaviour-preserving restructuring:
 * - branch-heavy case bodies move verbatim into static helpers so every
 *   dispatcher stays at cc <= 8; straight-line case bodies stay inline so
 *   the dispatchers keep their distinct content;
 * - the two 8-state machines (end_e00_0000, end_e01_0000) dispatch states
 *   0-3 directly and route everything else through a *_late helper that
 *   switches on states 4-7; states outside 0..7 do nothing in both the
 *   original switch and the split, exactly as before;
 * - original fallthroughs (case 4->5->6, case 0->1, case 2->3, case 1->2)
 *   are preserved as fallthroughs;
 * - the inner `break` of end_e00_2000 case 3 becomes an early return in
 *   the flattened e00_2000_f3 (no nesting -> Bumpy Road cleared);
 * - identical bodies are shared: bg_free_wait_frame (free countdown of
 *   end_e00_0000/end_e01_0000 case 1 and end_e00_6000 case 2),
 *   fade3_request_frame (Request_Fade(3) of end_e00_3000/6000 case 3),
 *   fade2_request_frame (Request_Fade(2) of end_e00_4000/7000 case 1 - the
 *   two independent assignments happen in the other order in the original,
 *   which is unobservable), fade_done_clear_frame (end_fade_complete of
 *   end_e00_4000/7000 case 2);
 * - duplication pairs collapse onto col_countdown_step (col_sub/col_sub2),
 *   e7000_place_frame + e7x_wait_bg0_frame (e01_7000/e02_7000) and
 *   e02_place_frame (e02_2000/e02_3000);
 * - end_14000, end_e00_1000, end_e00_5000, end_e02_0000/1000/4000, the
 *   col_tbl data and gxy/timer_e_tbl/end_e_pos are verbatim.
 */

void end_e00_move();
void end_e01_move();
void end_e02_move();

void end_e00_0000();
void end_e00_1000();
void end_e00_2000();
void end_e00_3000();
void end_e00_4000();
void end_e00_5000();
void end_e00_6000();
void end_e00_7000();

void end_e01_0000();
void end_e01_7000();

void end_e02_0000();
void end_e02_1000();
void end_e02_2000();
void end_e02_3000();
void end_e02_4000();
void end_e02_7000();

s16 end_e00_0000_col_sub();
s16 end_e00_0000_col_sub2();
void end_e00_1000_col_sub();

/* Shared static frames (defined after the first dispatchers that use them). */
static void bg_free_wait_frame(void);
static void fade3_request_frame(void);
static void fade2_request_frame(void);
static void fade_done_clear_frame(void);

struct {
    XY xy[2];
} gxy;

const s16 timer_e_tbl[9] = { 1320, 240, 900, 1200, 360, 360, 300, 420, 600 };

const s16 end_e_pos[10][2] = { { 256, 768 }, { 768, 0 }, { 768, 768 }, { 256, 0 },   { 768, 768 },
                               { 768, 768 }, { 256, 0 }, { 256, 768 }, { 256, 256 }, { 768, 256 } };

void end_14000(s16 pl_num) {
    switch (end_w.r_no_1) {
    case 0:
        nosekae = 0;
        g_kakikae[0] = 0;
        g_kakikae[1] = 0;
        g_number[0] = 0;
        g_number[1] = 0;
        gxy.xy[1].disp.pos = 0;
        end_w.r_no_1++;
        end_w.r_no_2 = 0;
        common_end_init00(pl_num);
        end_w.timer = timer_e_tbl[end_w.r_no_2];
        common_end_init01();
        BGM_Request(0x32);
        break;

    case 1:
        end_w.timer--;

        if (end_w.timer < 0) {
            end_w.r_no_2++;

            if (end_w.r_no_2 == 8) {
                end_w.r_no_1++;
                end_w.end_flag = 1;
                fadeout_to_staff_roll();
                end_scn_pos_set2();
                end_bg_pos_hosei2();
                end_fam_set2();
                break;
            }

            end_w.timer = timer_e_tbl[end_w.r_no_2];
            bg_w.bgw[0].r_no_1 = 0;
            bg_w.bgw[1].r_no_1 = 0;
            bg_w.bgw[2].r_no_1 = 0;
        }

        end_e00_move();
        end_e01_move();
        end_e02_move();
        /* fallthrough */

    case 2:
        end_scn_pos_set2();
        end_bg_pos_hosei2();
        end_fam_set2();
        break;
    }
}

void end_e00_move() {
    void (*end_e00_jp[8])() = { end_e00_0000, end_e00_1000, end_e00_2000, end_e00_3000,
                                end_e00_4000, end_e00_5000, end_e00_6000, end_e00_7000 };
    bgw_ptr = &bg_w.bgw[0];
    end_e00_jp[end_w.r_no_2]();
}

/* ===================== end_e00_0000 ===================== */

/* Original case 2 body (slide-in handoff to the E6 effect + bcm map). */
static void e00_0000_f2(void) {
    bgw_ptr->xy[1].cal -= 0x18000;
    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;

    if (bgw_ptr->xy[1].disp.pos < 273) {
        bgw_ptr->r_no_1++;
        effect_E6_init(0x19);
        gxy.xy[1].disp.pos = bgw_ptr->xy[1].disp.pos;
        nosekae = 1;
        *scr_bcm = ending_map_tbl[20][0];
    }
}

/* Original case 3 body (bg + gxy counter scroll with two clamps). */
static void e00_0000_f3(void) {
    bgw_ptr->xy[1].cal -= 0x18000;
    gxy.xy[1].cal = gxy.xy[1].cal - 0x18000;
    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;

    if (bgw_ptr->xy[1].disp.pos < 0) {
        bgw_ptr->xy[1].disp.pos = 0;
    }

    if (gxy.xy[1].disp.pos < -223) {
        bgw_ptr->xy[1].disp.pos = 752;
    }
}

/* Original cases 4-7 verbatim; states outside 4..7 do nothing here (and did
 * nothing in the original switch), so the main dispatcher routes its
 * default case here. */
static void e00_0000_late(void) {
    switch (bgw_ptr->r_no_1) {
    case 4:
        bgw_ptr->r_no_1++;
        bgw_ptr->free = 7;
        bgw_ptr->l_limit = 0;
        g_kakikae[0] = 1;
        /* fallthrough */

    case 5:
        if (end_e00_0000_col_sub()) {
            bgw_ptr->r_no_1++;
        }

        /* fallthrough */

    case 6:
        bgw_ptr->xy[1].cal -= 0x4000;

        if (bgw_ptr->xy[1].disp.pos < 713) {
            bgw_ptr->r_no_1++;
            bgw_ptr->xy[1].cal = 0x2C80000;
            end_w.timer = 20;
        }

        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        break;

    case 7:
        break;
    }
}

void end_e00_0000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        Bg_On_W(1);
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[0].disp.pos += 64;
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->free = 0x3C;
        Rewrite_End_Message(1);
        break;

    case 1:
        bg_free_wait_frame();
        break;

    case 2:
        e00_0000_f2();
        break;

    case 3:
        e00_0000_f3();
        break;

    default:
        e00_0000_late();
        break;
    }
}

/* ===================== column countdown (shared) ===================== */

const u8 end_e00_0000_col_tbl[12] = { 0, 1, 2, 3, 4, 5, 6, 5, 6, 5, 6, 6 };

/* Shared countdown core of end_e00_0000_col_sub / col_sub2: free--, reload
 * at <= 0, advance l_limit; returns 1 at the 12 limit and sets *reloaded
 * when the counter reloaded below the limit (col_sub writes g_number then). */
static s16 col_countdown_step(s16* reloaded) {
    *reloaded = 0;
    bgw_ptr->free--;

    if (bgw_ptr->free <= 0) {
        bgw_ptr->free = 7;
        bgw_ptr->l_limit++;

        if (bgw_ptr->l_limit >= 12) {
            return 1;
        }

        *reloaded = 1;
    }

    return 0;
}

s16 end_e00_0000_col_sub() {
    s16 reloaded;

    if (col_countdown_step(&reloaded)) {
        return 1;
    }

    if (reloaded) {
        *g_number = end_e00_0000_col_tbl[bgw_ptr->l_limit];
    }

    return 0;
}

s16 end_e00_0000_col_sub2() {
    s16 reloaded;

    return col_countdown_step(&reloaded);
}

/* ===================== end_e00_1000 (verbatim) ===================== */

const u8 end_e00_1000_col_tbl[8] = { 0, 0, 1, 2, 3, 4, 5, 6 };

void end_e00_1000_col_sub() {
    if (bgw_ptr->l_limit >= 8) {
        return;
    }

    bgw_ptr->free--;

    if (bgw_ptr->free > 0) {
        return;
    }

    bgw_ptr->l_limit++;

    if (bgw_ptr->l_limit < 7) {
        bgw_ptr->free = 8;
        g_number[1] = end_e00_1000_col_tbl[bgw_ptr->l_limit];
    }
}

void end_e00_1000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = 768;
        bgw_ptr->xy[1].disp.pos = 128;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 128;
        bgw_ptr->free = 8;
        bgw_ptr->l_limit = 0;
        g_kakikae[1] = 1;
        g_number[1] = 0;
        Rewrite_End_Message(2);
        break;

    case 1:
        bgw_ptr->xy[1].cal -= 0x8000;

        if (bgw_ptr->xy[1].disp.pos < 36) {
            bgw_ptr->r_no_1++;
            bgw_ptr->xy[1].cal = 0x240000;
        }

        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        /* fallthrough */

    case 2:
        end_e00_1000_col_sub();
        break;
    }
}

/* ===================== end_e00_2000 ===================== */

const u8 end_e00_2000_col_tbl[8] = { 6, 5, 4, 3, 2, 1, 0, 0 };

/* Original case 3, flattened: the inner break becomes an early return, so
 * the function has no nested conditional chunk (Bumpy Road cleared). */
static void e00_2000_f3(void) {
    bgw_ptr->free--;

    if (bgw_ptr->free > 0) {
        return;
    }

    bgw_ptr->l_limit++;

    if (bgw_ptr->l_limit >= 8) {
        bgw_ptr->r_no_1++;
        end_w.timer = 120;
        return;
    }

    bgw_ptr->free = 8;
    g_number[1] = end_e00_2000_col_tbl[bgw_ptr->l_limit];
}

void end_e00_2000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        break;

    case 1:
        bgw_ptr->xy[1].cal += 0x10000;

        if (bgw_ptr->xy[1].disp.pos > 80) {
            bgw_ptr->r_no_1++;
            bgw_ptr->xy[1].cal = 0x500000;
            bgw_ptr->free = 0x4E;
        }

        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        break;

    case 2:
        bgw_ptr->free--;

        if (bgw_ptr->free < 0) {
            bgw_ptr->r_no_1++;
            bgw_ptr->free = 8;
            bgw_ptr->l_limit = 0;
        }

        break;

    case 3:
        e00_2000_f3();
        break;

    case 4:
        g_kakikae[1] = 0;
        g_number[1] = 0;
        break;
    }
}

/* ===================== end_e00_3000 ===================== */

/* Original case 2 body (hold counter, else rise the frame). */
static void e00_3000_f2(void) {
    bgw_ptr->free--;

    if (bgw_ptr->free < 1) {
        bgw_ptr->r_no_1++;
    } else {
        Frame_Up(0xC0, 0x30, 1);
    }
}

/* Original case 4 body (fade-complete handoff with frame drop). */
static void e00_3000_f4(void) {
    if (end_fade_complete()) {
        bgw_ptr->r_no_1++;
        end_no_cut = 0;
        end_w.timer = 10;
        overwrite_panel(0xFFFFFFFF, 0x17);
        Frame_Down(0xC0, 0x30, 0x10);
    }
}

void end_e00_3000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        Bg_Off_W(1);
        bgw_ptr->xy[0].disp.pos = 256;
        bgw_ptr->xy[1].disp.pos = 0;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 0;
        effect_E6_init(0x1A);
        bgw_ptr->free = 0x30;
        Rewrite_End_Message(0);
        break;

    case 1:
        break;

    case 2:
        e00_3000_f2();
        break;

    case 3:
        fade3_request_frame();
        break;

    case 4:
        e00_3000_f4();
        break;

    case 5:
        Frame_Down(0xC0, 0x30, 3);
        overwrite_panel(0xFFFFFFFF, 0x17);
        break;
    }
}

/* ===================== end_e00_4000 ===================== */

/* Original case 3 body (scroll out with clamp). */
static void e00_4000_f3(void) {
    bgw_ptr->xy[1].cal += 0x4000;

    if (bgw_ptr->xy[1].disp.pos >= 64) {
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[1].cal = 0x400000;
    }

    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

void end_e00_4000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        overwrite_panel(0xFFFFFFFF, 0x17);
        bgw_ptr->r_no_1++;
        Zoomf_Init();
        bgw_ptr->xy[0].disp.pos = 256;
        bgw_ptr->xy[1].disp.pos = 0;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 0;
        effect_E6_init(0x1D);
        effect_E6_init(0x1E);
        break;

    case 1:
        fade2_request_frame();
        break;

    case 2:
        fade_done_clear_frame();
        break;

    case 3:
        e00_4000_f3();
        break;

    case 4:
        break;
    }
}

/* ===================== end_e00_5000 (verbatim) ===================== */

void end_e00_5000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        Bg_On_W(1);
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 0;
        Rewrite_End_Message(3);
        break;

    case 1:
        break;
    }
}

/* ===================== end_e00_6000 ===================== */

/* Original case 1 body (wait for the etc flag, then arm the counter). */
static void e00_6000_f1(void) {
    if (end_etc_flag) {
        bgw_ptr->r_no_1++;
        bgw_ptr->free = 10;
    }
}

/* Original case 4 body (fade-complete handoff; falls through into case 5). */
static void e00_6000_f4(void) {
    if (end_fade_complete()) {
        bgw_ptr->r_no_1++;
        end_no_cut = 0;
        end_w.timer = 10;
        overwrite_panel(0xFFFFFFFF, 0x17);
    }
}

void end_e00_6000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        Bg_Off_W(1);
        effect_E6_init(0x1E);
        end_etc_flag = 0;
        effect_E6_init(0x1F);
        Rewrite_End_Message(4);
        break;

    case 1:
        e00_6000_f1();
        break;

    case 2:
        bg_free_wait_frame();
        break;

    case 3:
        fade3_request_frame();
        break;

    case 4:
        e00_6000_f4();
        /* fallthrough */

    case 5:
        overwrite_panel(0xFFFFFFFF, 0x17);
        break;
    }
}

/* ===================== end_e00_7000 ===================== */

/* Original case 3 body (scroll out with clamp). */
static void e00_7000_f3(void) {
    bgw_ptr->xy[1].cal -= 0x3000;

    if (bgw_ptr->xy[1].disp.pos < 697) {
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[1].cal = 0x2B80000;
    }

    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

void end_e00_7000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        overwrite_panel(0xFFFFFFFF, 0x17);
        bgw_ptr->r_no_1++;
        nosekae = 2;
        *scr_bcm = ending_map_tbl[20][1];
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->xy[1].disp.pos += 48;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        Bg_On_W(1);
        end_fade_flag = 1;
        end_fade_timer = timer_e_tbl[end_w.r_no_2] - 120;
        Rewrite_End_Message(5);
        /* fallthrough */

    case 1:
        fade2_request_frame();
        break;

    case 2:
        fade_done_clear_frame();
        /* fallthrough */

    case 3:
        e00_7000_f3();
        break;

    case 4:
        break;
    }
}

/* ===================== shared fade / countdown frames ===================== */

/* free countdown of the original end_e00_0000 / end_e01_0000 case 1 and
 * end_e00_6000 case 2 (identical bodies). */
static void bg_free_wait_frame(void) {
    bgw_ptr->free--;

    if (bgw_ptr->free < 0) {
        bgw_ptr->r_no_1++;
    }
}

/* Request_Fade(3) arm of the original end_e00_3000 / end_e00_6000 case 3. */
static void fade3_request_frame(void) {
    if (Request_Fade(3)) {
        end_no_cut = 1;
        bgw_ptr->r_no_1++;
    }
}

/* Request_Fade(2) arm of the original end_e00_4000 / end_e00_7000 case 1.
 * The original writes r_no_1/end_no_cut in the other order in end_e00_7000;
 * both are independent stores, so the order is unobservable. */
static void fade2_request_frame(void) {
    overwrite_panel(0xFFFFFFFF, 0x17);

    if (Request_Fade(2)) {
        bgw_ptr->r_no_1++;
        end_no_cut = 1;
    }
}

/* end_fade_complete arm of the original end_e00_4000 / end_e00_7000 case 2. */
static void fade_done_clear_frame(void) {
    if (end_fade_complete()) {
        bgw_ptr->r_no_1++;
        end_no_cut = 0;
    }
}

/* ===================== end_e01_move ===================== */

void end_e01_move() {
    void (*end_101_jp[8])() = { end_e01_0000, end_X_com01, end_X_com01, end_X_com01,
                                end_X_com01,  end_X_com01, end_X_com01, end_e01_7000 };
    bgw_ptr = &bg_w.bgw[1];
    end_101_jp[end_w.r_no_2]();
}

/* ===================== end_e01_0000 ===================== */

/* Original case 2 body (slide-in handoff, bg off at threshold). */
static void e01_0000_f2(void) {
    bgw_ptr->xy[1].cal -= 0x18000;
    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;

    if (bgw_ptr->xy[1].disp.pos < 273) {
        bgw_ptr->r_no_1++;
        Bg_Off_W(2);
    }

    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

/* Original case 6 body (scroll out with clamp). */
static void e01_0000_f6(void) {
    bgw_ptr->xy[1].cal -= 0x4000;

    if (bgw_ptr->xy[1].disp.pos < -311) {
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[1].cal = 0xFEC80000;
        end_w.timer = 20;
    }

    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

/* Original cases 4-7; states outside 4..7 do nothing here (and did nothing
 * in the original switch), so the main dispatcher routes its default here. */
static void e01_0000_late(void) {
    switch (bgw_ptr->r_no_1) {
    case 4:
        bgw_ptr->r_no_1++;
        bgw_ptr->free = 7;
        bgw_ptr->l_limit = 0;
        /* fallthrough */

    case 5:
        if (end_e00_0000_col_sub2()) {
            bgw_ptr->r_no_1++;
        }

        /* fallthrough */

    case 6:
        e01_0000_f6();
        break;

    case 7:
        break;
    }
}

void end_e01_0000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        Bg_On_W(2);
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        bgw_ptr->free = 0x3C;
        break;

    case 1:
        bg_free_wait_frame();
        break;

    case 2:
        e01_0000_f2();
        break;

    case 3:
        bgw_ptr->xy[1].cal -= 0x18000;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        break;

    default:
        e01_0000_late();
        break;
    }
}

/* ===================== e01_7000 / e02_7000 shared frames ===================== */

/* Layer placement prefix of the original end_e02_7000 case 0. */
static void e7000_place_frame(void) {
    bgw_ptr->r_no_1++;
    bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
    bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
    bgw_ptr->abs_x = 512;
    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

/* Original case 1 of both 7000 variants: wait for bg0 to reach sub-state 4,
 * else drift the layer by the variant's cal step (0x7000 / 0x6000). */
static void e7x_wait_bg0_frame(s32 cal_step) {
    if (bg_w.bgw[0].r_no_1 >= 4) {
        bgw_ptr->r_no_1++;
    } else {
        bgw_ptr->xy[1].cal -= cal_step;
    }

    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

void end_e01_7000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        effect_E6_init(0x23);
        break;

    case 1:
        e7x_wait_bg0_frame(0x7000);
        break;

    case 2:
        break;
    }
}

/* ===================== end_e02_move ===================== */

void end_e02_move() {
    void (*end_102_jp[8])() = { end_e02_0000, end_e02_1000, end_e02_2000, end_e02_3000,
                                end_e02_4000, end_X_com01,  end_X_com01,  end_e02_7000 };
    bgw_ptr = &bg_w.bgw[2];
    end_102_jp[end_w.r_no_2]();
}

/* ===================== end_e02_0000 / end_e02_1000 (verbatim) ===================== */

void end_e02_0000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = end_e_pos[end_w.r_no_2][0];
        bgw_ptr->xy[1].disp.pos = end_e_pos[end_w.r_no_2][1];
        bgw_ptr->abs_x = bgw_ptr->xy[0].disp.pos;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        effect_E6_init(0x16);
        effect_E6_init(0x17);
        effect_E6_init(0x18);
        effect_E6_init(0x1B);
        effect_E6_init(0x1C);
        bgw_ptr->free = 0x3C;
        break;

    case 1:
        bgw_ptr->free--;

        if (bgw_ptr->free < 0) {
            bgw_ptr->r_no_1++;
        }

        break;

    case 2:
        bgw_ptr->xy[0].cal -= 0x8000;
        bgw_ptr->abs_x = bgw_ptr->xy[0].disp.pos;
        bgw_ptr->xy[1].cal += 0xFFFDE000;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        break;
    }
}

void end_e02_1000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        Bg_On_W(4);
        bgw_ptr->xy[0].disp.pos = 768;
        bgw_ptr->xy[1].disp.pos = 0;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 0;
        break;

    case 1:
        break;
    }
}

/* ===================== end_e02_2000 / end_e02_3000 ===================== */

/* Layer placement of the original end_e02_2000 / end_e02_3000 case 0. */
static void e02_place_frame(s16 pos_y) {
    bgw_ptr->r_no_1++;
    bgw_ptr->xy[0].disp.pos = 768;
    bgw_ptr->xy[1].disp.pos = pos_y;
    bgw_ptr->abs_x = 512;
    bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
}

void end_e02_2000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        e02_place_frame(256);
        break;

    case 1:
        bgw_ptr->xy[1].cal += 0xF000;
        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;

        if (bgw_ptr->xy[1].disp.pos >= 432) {
            bgw_ptr->r_no_1++;
        }

        break;

    case 2:
        break;
    }
}

void end_e02_3000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        e02_place_frame(408);
        break;

    case 1:
        bgw_ptr->xy[1].cal += -0x18000;

        if (bgw_ptr->xy[1].disp.pos < 353) {
            bgw_ptr->r_no_1++;
            bgw_ptr->xy[1].cal = 0x1600000;
        }

        bgw_ptr->abs_y = bgw_ptr->xy[1].disp.pos;
        break;

    case 2:
        break;
    }
}

/* ===================== end_e02_4000 (verbatim) ===================== */

void end_e02_4000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        bgw_ptr->r_no_1++;
        bgw_ptr->xy[0].disp.pos = 768;
        bgw_ptr->xy[1].disp.pos = 0;
        bgw_ptr->abs_x = 512;
        bgw_ptr->abs_y = 0;
        break;

    case 1:
        bgw_ptr->r_no_1++;
        Bg_Off_W(4);
        break;

    case 2:
        break;
    }
}

/* ===================== end_e02_7000 ===================== */

void end_e02_7000() {
    switch (bgw_ptr->r_no_1) {
    case 0:
        e7000_place_frame();
        effect_E6_init(0x20);
        effect_E6_init(0x21);
        effect_E6_init(0x22);
        break;

    case 1:
        e7x_wait_bg0_frame(0x6000);
        break;

    case 2:
        break;
    }
}