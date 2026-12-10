/**
 * @file bg_sub.c
 * Stage Subroutines
 */

#include "sf33rd/Source/Game/stage/bg_sub.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/io/gd3rd.h"
#include "sf33rd/Source/Game/rendering/texcash.h"
#include "sf33rd/Source/Game/system/ramcnt.h"
#include <SDL3/SDL.h>
#include "common.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/stage/bg.h"
#include "sf33rd/Source/Game/stage/bg_data.h"
#include "sf33rd/Source/Game/stage/ta_sub.h"
#include "structs.h"

void (*scr_x_mv_jp[35])() = { scr_10_20,   scr_10_21,   scr_10_22,   scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy,
                              scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy,
                              scr_x_dummy, scr_x_dummy, scr_11_20,   scr_11_21,   scr_11_22,   scr_x_dummy, scr_x_dummy,
                              scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy,
                              scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_x_dummy, scr_12_20,   scr_12_21,   scr_12_22 };

// Forward decls
static s16 remake_x_mvstep(s16 mvstep);
static s32 suzi_offset_set_sub(WORK_Other* ewk);

// What a cg_zoom pair requests: nothing, player 1's position, player 2's
// position, the midpoint of both, or (y axis only) the centred position.
typedef enum { ZOOM_REQ_NONE = 0, ZOOM_REQ_P1, ZOOM_REQ_P2, ZOOM_REQ_MID, ZOOM_REQ_ZERO } ZoomRequestAction;

#define ZOOM_X_MASK 0xE200
#define ZOOM_Y_MASK 0xD100

// Masked cg_zoom words that request a zoom, per axis; an array position is
// the table row, no match means "no request" (-1) - as in the original switch
// ladders, whose case constants were all <= 0x4000.
static const s16 zoom_x_keys[5] = { 0x4000, 0x2000, 0x200, 0x0, 0x2200 };
static const s16 zoom_y_keys[5] = { 0x4000, 0x1000, 0x100, 0x0, 0x1100 };

static s8 zoom_row_index(const s16* keys, int masked) {
    s8 i;
    for (i = 0; i < 5; i++) {
        if (keys[i] == masked) {
            return i;
        }
    }
    return -1;
}

// Rows and columns follow the index maps above; entries mirror the original
// switch ladders one-for-one.
static const ZoomRequestAction zoom_x_table[5][5] = {
    /* p1 0x4000 */ { ZOOM_REQ_NONE, ZOOM_REQ_NONE, ZOOM_REQ_NONE, ZOOM_REQ_NONE, ZOOM_REQ_NONE },
    /* p1 0x2000 */ { ZOOM_REQ_P1,   ZOOM_REQ_MID,  ZOOM_REQ_P2,   ZOOM_REQ_P2,   ZOOM_REQ_P2 },
    /* p1 0x200 */  { ZOOM_REQ_P1,   ZOOM_REQ_P1,   ZOOM_REQ_MID,  ZOOM_REQ_P1,   ZOOM_REQ_P1 },
    /* p1 0x0 */    { ZOOM_REQ_NONE, ZOOM_REQ_P1,   ZOOM_REQ_P2,   ZOOM_REQ_NONE, ZOOM_REQ_MID },
    /* p1 0x2200 */ { ZOOM_REQ_MID,  ZOOM_REQ_P1,   ZOOM_REQ_P2,   ZOOM_REQ_MID,  ZOOM_REQ_MID }
};

static const ZoomRequestAction zoom_y_table[5][5] = {
    /* p1 0x4000 */ { ZOOM_REQ_ZERO, ZOOM_REQ_ZERO, ZOOM_REQ_ZERO, ZOOM_REQ_ZERO, ZOOM_REQ_ZERO },
    /* p1 0x1000 */ { ZOOM_REQ_ZERO, ZOOM_REQ_MID,  ZOOM_REQ_P2,   ZOOM_REQ_P2,   ZOOM_REQ_P2 },
    /* p1 0x100 */  { ZOOM_REQ_ZERO, ZOOM_REQ_P1,   ZOOM_REQ_MID,  ZOOM_REQ_P1,   ZOOM_REQ_P1 },
    /* p1 0x0 */    { ZOOM_REQ_ZERO, ZOOM_REQ_P1,   ZOOM_REQ_P2,   ZOOM_REQ_NONE, ZOOM_REQ_MID },
    /* p1 0x1100 */ { ZOOM_REQ_ZERO, ZOOM_REQ_P1,   ZOOM_REQ_P2,   ZOOM_REQ_MID,  ZOOM_REQ_MID }
};

// While the stage is stopped and neither player forces a zoom, exchange the
// look directions and keep the higher zoom level.
static void merge_cg_zoom(u16* p1zoom, u16* p2zoom) {
    u16 zmlv, lookp1, lookp2;

    if (bg_stop != 0 && !(((*p1zoom) | (*p2zoom)) & 0x4000)) {
        zmlv = (*p1zoom) & 0xFF;
        if (zmlv < ((*p2zoom) & 0xFF)) {
            zmlv = (*p2zoom) & 0xFF;
        }
        lookp1 = (*p1zoom) >> 8 & 3;
        lookp2 = (*p2zoom) >> 8 & 3;
        (*p1zoom) = zmlv | (lookp2 << 12 | lookp1 << 8);
        (*p2zoom) = zmlv | (lookp1 << 12 | lookp2 << 8);
    }
}

// Repoint each player's screen-move position at its own or the other
// player's display position.
static void refresh_scr_mv(void) {
    s16 i;

    for (i = 0; i < 2; i++) {
        if (plw[i].scr_pos_set_flag) {
            plw[i].wu.scr_mv_x = plw[i].wu.xyz[0].disp.pos;
            plw[i].wu.scr_mv_y = plw[i].wu.xyz[1].disp.pos;
        } else if (plw[i].tsukamare_f) {
            plw[i].wu.scr_mv_x = plw[(i + 1) & 1].wu.xyz[0].disp.pos;
            plw[i].wu.scr_mv_y = plw[(i + 1) & 1].wu.xyz[1].disp.pos;
        }
    }
}

// Display position a zoom request targets on an axis: P1, midpoint, or P2.
static s16 zoom_axis_pos(ZoomRequestAction action, s8 axis) {
    if (action == ZOOM_REQ_P1) {
        return plw[0].wu.xyz[axis].disp.pos;
    }
    if (action == ZOOM_REQ_MID) {
        return (plw[0].wu.xyz[axis].disp.pos + plw[1].wu.xyz[axis].disp.pos) >> 1;
    }
    return plw[1].wu.xyz[axis].disp.pos;
}

// Raise the zoom-request flag for an axis and store the requested screen
// position; axis 0 = x, axis 1 = y (y alone can request the centred zero).
static void apply_zoom_request(ZoomRequestAction action, s8 axis) {
    if (action == ZOOM_REQ_NONE) {
        return;
    }
    if (axis == 0) {
        zoom_request_flag = 0x100;
        scr_req_x = zoom_axis_pos(action, 0);
        return;
    }
    zoom_request_flag |= 0x1000;
    if (action == ZOOM_REQ_ZERO) {
        scr_req_y = 0;
        return;
    }
    scr_req_y = zoom_axis_pos(action, 1);
}

void check_cg_zoom() {
    u16 p1zoom;
    u16 p2zoom;
    s8 row, col;

    p1zoom = plw[0].wu.cg_zoom;
    p2zoom = plw[1].wu.cg_zoom;

    merge_cg_zoom(&p1zoom, &p2zoom);

    zoom_req_flag_old = zoom_request_flag;
    zoom_request_flag = 0;

    refresh_scr_mv();

    row = zoom_row_index(zoom_x_keys, p1zoom & ZOOM_X_MASK);
    col = zoom_row_index(zoom_x_keys, p2zoom & ZOOM_X_MASK);
    if (row >= 0 && col >= 0) {
        apply_zoom_request(zoom_x_table[row][col], 0);
    }

    row = zoom_row_index(zoom_y_keys, p1zoom & ZOOM_Y_MASK);
    col = zoom_row_index(zoom_y_keys, p2zoom & ZOOM_Y_MASK);
    if (row >= 0 && col >= 0) {
        apply_zoom_request(zoom_y_table[row][col], 1);
    }

    zoom_request_level = p1zoom & 0xFF;
    if (zoom_request_level < (p2zoom & 0xFF)) {
        zoom_request_level = p2zoom & 0xFF;
    }
    if (zoom_request_level) {
        zoom_request_flag |= 1;
    }
}

// Retarget a chase point at the requested screen position; axis 0 = x, 1 = y.
static void chase_retarget(s8 axis) {
    if (axis != 0) {
        chase_y = scr_req_y;
        if (bgw_ptr->abs_y < 0) {
            bgw_ptr->chase_xy[1].disp.pos = 0;
        } else {
            bgw_ptr->chase_xy[1].disp.pos = bgw_ptr->abs_y;
        }
        chase_time_y = 6;
        cal_bg_speed_data_y(bgw_ptr->fam_no, chase_time_y, chase_y);
        return;
    }

    chase_x = scr_req_x;
    if (bgw_ptr->zuubun) {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->abs_x + bg_w.pos_offset;
    } else {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->position_x + bg_w.pos_offset;
    }
    chase_time_x = 6;
    cal_bg_speed_data_x(bgw_ptr->fam_no, chase_time_x, chase_x);
    bg_w.chase_flag |= 1;
    bg_w.chase_flag &= ~2;
    bg_w.old_chase_flag = 1;
}

// Start a return-to-idle chase phase from the current display position.
static void chase_x_idle_start(void) {
    bg_w.chase_flag |= 2;
    bg_w.chase_flag &= ~1;
    chase_x = bgw_ptr->wxy[0].disp.pos;
    chase_time_x = 6;
    cal_bg_speed_data_x(bgw_ptr->fam_no, chase_time_x, chase_x);
}

static void chase_y_idle_start(void) {
    bg_w.chase_flag |= 0x20;
    bg_w.chase_flag &= ~0x10;
    chase_y = bgw_ptr->xy[1].disp.pos;
    chase_time_y = 6;
    cal_bg_speed_data_y(bgw_ptr->fam_no, chase_time_y, chase_y);
}

// True when a request nibble went from set to clear since the last check.
static bool chase_request_cleared(int mask) {
    s16 work = zoom_req_flag_old & mask;
    s16 work2 = ~(zoom_request_flag & mask);
    return (work & work2) != 0;
}

// X-axis chase transition: a fresh x request retargets the chase point, a
// cleared request starts the return-to-idle phase.
static void chase_x_transition(void) {
    if (zoom_request_flag & 0xF00) {
        if (chase_x != scr_req_x) {
            chase_retarget(0);
        }
        return;
    }
    if (chase_request_cleared(0xF00)) {
        chase_x_idle_start();
    }
}

// Y-axis chase transition (mirror of the x axis, flags in the 0x10/0x20 bits).
static void chase_y_transition(void) {
    if (zoom_request_flag & 0xF000) {
        bg_w.chase_flag |= 0x10;
        bg_w.chase_flag &= ~0x20;
        bg_w.old_chase_flag |= 0x10;
        bg_w.old_chase_flag &= ~0x20;
        if (chase_y != scr_req_y) {
            chase_retarget(1);
        }
        return;
    }
    if (chase_request_cleared(0xF000)) {
        chase_y_idle_start();
    }
}

void chase_start_check() {
    chase_x_transition();
    chase_y_transition();
}

// Advance one timed easing phase of an axis chase; when the timer expires the
// snap phase lands the display position on the chase target and clears the
// axis nibble.
static void chase_easing_phase(s8 axis, bool snap) {
    s16* timer = (axis == 0) ? &chase_time_x : &chase_time_y;
    *timer -= 1;
    if (*timer > 0) {
        bg_mvxy.a[axis].sp += bg_mvxy.d[axis].sp;
        bgw_ptr->chase_xy[axis].cal += bg_mvxy.a[axis].sp;
        return;
    }
    if (snap) {
        if (axis == 0) {
            bg_w.chase_flag &= ~0xF;
            bg_w.old_chase_flag &= ~0xF;
            bgw_ptr->chase_xy[0].disp.pos = chase_x;
        } else {
            bg_w.chase_flag &= 0xF;
            bg_w.old_chase_flag &= 0xF;
            bgw_ptr->chase_xy[1].disp.pos = chase_y;
        }
    }
}

// Clamp the chase point to its window and record the axis speed shadow.
static void chase_axis_finish(s8 axis) {
    if (axis != 0) {
        if (bgw_ptr->chase_xy[1].disp.pos > bgw_ptr->y_limit2) {
            bgw_ptr->chase_xy[1].disp.pos = bgw_ptr->y_limit2;
            bgw_ptr->chase_xy[1].disp.low = 0;
        }
        bg_w.bg2_sp_y = bgw_ptr->chase_xy[1].disp.pos - bgw_ptr->pos_y_work;
        return;
    }
    if (bgw_ptr->chase_xy[0].disp.pos > bgw_ptr->r_limit2) {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->r_limit2;
        bgw_ptr->chase_xy[0].disp.low = 0;
    }
    if (bgw_ptr->chase_xy[0].disp.pos < bgw_ptr->l_limit2) {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->l_limit2;
        bgw_ptr->chase_xy[0].disp.low = 0;
    }
    bg_w.bg2_sp_x = bg_w.bg2_sp_x2 = bgw_ptr->chase_xy[0].disp.pos - bgw_ptr->pos_x_work;
}

// One step of an axis chase: ease, snap when the timer expires, then clamp
// to the chase window. axis 0 = x, 1 = y.
static void chase_axis_step(s8 axis) {
    u16 group_mask = axis ? 0xF0 : 0xF;
    u8 start_bit = axis ? 0x10 : 1;
    u8 stop_bit = axis ? 0x20 : 2;
    if (!(bg_w.chase_flag & group_mask)) {
        return;
    }
    if (axis == 0) {
        bg_w.bg2_sp_x2 = bg_w.bg2_sp_x = 0;
    }
    if (bg_w.chase_flag & start_bit) {
        chase_easing_phase(axis, false);
    }
    if (bg_w.chase_flag & stop_bit) {
        chase_easing_phase(axis, true);
    }
    chase_axis_finish(axis);
}

void chase_xy_move() {
    chase_axis_step(0);
    chase_axis_step(1);
}

void bg_chase_move() {
    if (!Bonus_Game_Flag) {
        chase_start_check();
        if (bg_w.chase_flag) {
            chase_xy_move();
        }
    }
}

void Bg_mv_tw(s32 value_x, s32 value_y) {
    bgw_ptr->xy[0].cal += value_x;
    bgw_ptr->xy[1].cal += value_y;
    bgw_ptr->wxy[0].cal += value_x;
    bgw_ptr->wxy[1].cal += value_y;
}

void x_right_check(s16 d1) {
    s32 speed_w;

    bg_w.scr_stop &= ~3;
    speed_w = bgw_ptr->speed_x * d1;
    ideal_w.iw[0].cal += speed_w;
}

void x_left_check(s16 d0) {
    s32 speed_w;

    bg_w.scr_stop &= ~3;
    speed_w = bgw_ptr->speed_x * d0;
    ideal_w.iw[0].cal += speed_w;
}

void scr_x_dummy() {}

void scr_10_20() {}

void scr_10_21() {
    s16 meri;
    meri = plw[1].wu.scr_mv_x - satse[plw[1].player_number];
    meri = meri - (ideal_w.iw[0].disp.pos - bg_w.pos_offset + 0x40);

    x_left_check(meri);
}

void scr_10_22() {
    s16 meri;
    meri = plw[1].wu.scr_mv_x + satse[plw[1].player_number];
    meri = meri - (ideal_w.iw[0].disp.pos + bg_w.pos_offset - 0x3F);

    x_right_check(meri);
}

void scr_11_20() {
    s16 meri;
    meri = plw[0].wu.scr_mv_x - satse[plw[0].player_number];
    meri = meri - (ideal_w.iw[0].disp.pos - bg_w.pos_offset + 0x40);

    x_left_check(meri);
}

// Selectors for the paired scr_* window-edge variants.
typedef enum { SCR_PICK_MIN = 0, SCR_PICK_MAX = 1 } ScrPick;           // smaller / larger scr_mv_x
typedef enum { SCR_EDGE_LEFT = 0, SCR_EDGE_RIGHT = 1 } ScrEdge;        // which window edge is tested
typedef enum { SCR_PLR1 = 0, SCR_PLR2 = 1 } ScrPlayerSlot;             // plw[] slot selectors

// scr_11_21 / scr_12_22: margin of the picked player (minus or plus its
// saturation radius) from the left or right window edge.
static void scr_extreme_player_check(ScrPick pick, ScrEdge edge) {
    s8 ix;
    s16 meri;

    if (pick == SCR_PICK_MIN) {
        ix = (plw[0].wu.scr_mv_x < plw[1].wu.scr_mv_x) ? SCR_PLR1 : SCR_PLR2;
    } else {
        ix = (plw[0].wu.scr_mv_x > plw[1].wu.scr_mv_x) ? SCR_PLR1 : SCR_PLR2;
    }

    meri = plw[ix].wu.scr_mv_x;
    if (edge == SCR_EDGE_RIGHT) {
        meri += satse[plw[ix].player_number];
        meri -= (ideal_w.iw[0].disp.pos + bg_w.pos_offset - 0x3F);
        x_right_check(meri);
    } else {
        meri -= satse[plw[ix].player_number];
        meri -= (ideal_w.iw[0].disp.pos - bg_w.pos_offset + 0x40);
        x_left_check(meri);
    }
}

void scr_11_21() {
    scr_extreme_player_check(SCR_PICK_MIN, SCR_EDGE_LEFT);
}

// scr_11_22 / scr_12_21: midpoint of the two players nudged by half the
// saturation-radius difference, gated by each player's contact flag.
static void scr_midpoint_check(ScrPlayerSlot sat_first, ScrPlayerSlot left_gate, ScrPlayerSlot right_gate) {
    s16 meri, meri2;

    meri = satse[plw[sat_first].player_number] - satse[plw[1 - sat_first].player_number];
    meri >>= 1;
    meri2 = plw[0].wu.scr_mv_x + plw[1].wu.scr_mv_x;
    meri2 >>= 1;
    meri2 += meri;
    meri2 -= ideal_w.iw[0].disp.pos;

    if (meri2 < 0) {
        if (plw[left_gate].micchaku_flag != 1) {
            x_left_check(meri2);
        }
    } else if (plw[right_gate].micchaku_flag != 2) {
        x_right_check(meri2);
    }
}

void scr_11_22() {
    scr_midpoint_check(SCR_PLR2, SCR_PLR2, SCR_PLR1);
}

void scr_12_20() {
    s16 meri;
    meri = plw[0].wu.scr_mv_x + satse[plw[0].player_number];
    meri = meri - (ideal_w.iw[0].disp.pos + bg_w.pos_offset - 0x3F);

    x_right_check(meri);
}

void scr_12_21() {
    scr_midpoint_check(SCR_PLR1, SCR_PLR1, SCR_PLR2);
}

void scr_12_22() {
    scr_extreme_player_check(SCR_PICK_MAX, SCR_EDGE_RIGHT);
}

// Screen margin of one player: (scr_mv_x minus or plus its saturation radius)
// measured against the window edge, expressed relative to bg_pos.
static s16 player_screen_margin(s8 player_idx, s16 bg_pos) {
    s16 pos, sat;

    pos = plw[player_idx].wu.scr_mv_x;
    sat = satse[plw[player_idx].player_number];
    if (pos < ideal_w.iw[0].disp.pos) {
        pos -= sat;
    } else {
        pos += sat;
    }
    pos -= bg_pos;
    return pos;
}

static s16 clamp_screen_margin(s16 margin) {
    if (margin < 0) {
        return 0;
    }
    if (margin > 0x17F) {
        return 0x17F;
    }
    return margin;
}

// Which window zone a clamped margin falls into (0 = middle, 1 = left edge,
// 2 = right edge); the zone pair indexes the scr_x_mv_jp dispatcher.
static s8 margin_zone(s16 margin) {
    if (0 <= margin && margin < 0x40) {
        return 1;
    }
    if (margin >= 0x140 && margin < 0x180) {
        return 2;
    }
    return 0;
}

void bg_base_x_move_sub() {
    s16 work[2];
    s8 st[2];
    s8 i;
    s16 bg_pos;

    bg_pos = ideal_w.iw[0].disp.pos - bg_w.pos_offset;

    work[0] = clamp_screen_margin(player_screen_margin(0, bg_pos));
    work[1] = clamp_screen_margin(player_screen_margin(1, bg_pos));

    for (i = 0; i < 2; i++) {
        st[i] = margin_zone(work[i]);
    }

    scr_x_mv_jp[(st[0] << 4) + st[1]]();
}

// Clamp a per-frame x movement step to +/-max_x and reshape it through the
// step curve.
static s16 limit_mvstep(s16 mvstep) {
    if (mvstep == 0) {
        return 0;
    }
    if (mvstep < 0) {
        if (mvstep < -bg_w.max_x) {
            mvstep = -bg_w.max_x;
        }
        return -remake_x_mvstep(-mvstep);
    }
    if (mvstep > bg_w.max_x) {
        mvstep = bg_w.max_x;
    }
    return remake_x_mvstep(mvstep);
}

// Pull the x positions back inside the left/right window when they escape.
static void clamp_bg_x_window(void) {
    if (bgw_ptr->wxy[0].disp.pos < bgw_ptr->l_limit2) {
        bgw_ptr->wxy[0].disp.pos = bgw_ptr->l_limit2;
        bgw_ptr->wxy[0].disp.low = 0;
        bgw_ptr->xy[0].disp.pos = bgw_ptr->l_limit2;
        bgw_ptr->xy[0].disp.low = 0;
    }
    if (bgw_ptr->wxy[0].disp.pos > bgw_ptr->r_limit2) {
        bgw_ptr->wxy[0].disp.pos = bgw_ptr->r_limit2;
        bgw_ptr->wxy[0].disp.low = 0;
        bgw_ptr->xy[0].disp.pos = bgw_ptr->r_limit2;
        bgw_ptr->xy[0].disp.low = 0;
    }
}

void bg_base_x_move_check() {
    s16 mvstep, old_work;

    bg_w.bg2_sp_x2 = bg_w.bg2_sp_x = 0;

    if (!bg_stop && !bg_app_stop) {
        if (bg_w.chase_flag & 0xF) {
            bgw_ptr->old_pos_x = bgw_ptr->chase_xy[0].disp.pos;
        } else {
            bgw_ptr->old_pos_x = bgw_ptr->wxy[0].disp.pos;
        }

        old_work = bgw_ptr->wxy[0].disp.pos;
        ideal_w.iw[0].cal = bgw_ptr->wxy[0].cal;
        bg_base_x_move_sub();
        mvstep = ideal_w.iw[0].disp.pos;
        mvstep -= old_work;
        ideal_w.iw[0].cal = 0;
        ideal_w.iw[0].disp.pos = mvstep;
        ideal_w.iw[0].disp.pos = limit_mvstep(mvstep);
        Bg_mv_tw(ideal_w.iw[0].cal, 0);
        clamp_bg_x_window();
    }

    bg_w.bg2_sp_x = bgw_ptr->xy[0].disp.pos - bgw_ptr->pos_x_work;
    bg_w.bg2_sp_x2 = bgw_ptr->wxy[0].disp.pos - bgw_ptr->pos_x_work;

    if (!(bg_w.chase_flag & 0xF)) {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->wxy[0].disp.pos;
    }
}

s16 remake_x_mvstep(s16 mvstep) {
    return mvstep * 0x50 / 100;
}

void Bg_Y_Sitei(u8 on_off, s16 pos) {
    y_sitei_flag = on_off;

    if (on_off == 0) {
        y_sitei_pos = 0;
        return;
    }

    y_sitei_pos = pos;
}

// Record the y screen-move delta once, shared by both exits of the check.
static void finish_bg2_sp_y(void) {
    bg_w.bg2_sp_y = bgw_ptr->xy[1].disp.pos - bgw_ptr->pos_y_work;
}

// Higher of the two players' y screen-move deltas.
static s16 higher_scr_mv_y(void) {
    if (plw[0].wu.scr_mv_y > plw[1].wu.scr_mv_y) {
        return plw[0].wu.scr_mv_y;
    }
    return plw[1].wu.scr_mv_y;
}

// Fold the y target into the accumulators and clamp to the upper y limit.
static void bg_base_y_move_target(s16 hi_pos) {
    s32 pos_w, kake;
    kake = 0x1C000;
    pos_w = kake * hi_pos;
    bgw_ptr->xy[1].cal = 0;
    bgw_ptr->wxy[1].cal = 0;
    bgw_ptr->xy[1].cal += pos_w;
    bgw_ptr->wxy[1].cal += pos_w;
    if (bgw_ptr->xy[1].disp.pos > bgw_ptr->y_limit2) {
        bgw_ptr->xy[1].disp.pos = bgw_ptr->y_limit2;
        bgw_ptr->xy[1].disp.low = 0;
        bgw_ptr->wxy[1].disp.pos = bgw_ptr->y_limit2;
        bgw_ptr->wxy[1].disp.low = 0;
        bg_w.scr_stop &= 0x7FFF;
    }
}

void bg_base_y_move_check() {
    s16 hi_pos;
    if (y_sitei_flag == 1) {
        hi_pos = y_sitei_pos;
    } else if (bg_stop || bg_app_stop) {
        finish_bg2_sp_y();
        return;
    } else {
        hi_pos = higher_scr_mv_y();
    }
    hi_pos -= 0x58;
    if (hi_pos <= 0) {
        bgw_ptr->wxy[1].cal = 0;
        bgw_ptr->xy[1].cal = 0;
    } else {
        bg_base_y_move_target(hi_pos);
    }
    finish_bg2_sp_y();
}

void bg_x_move_check() {
    if (bg_w.chase_flag & 0xF) {
        bgw_ptr->old_pos_x = bgw_ptr->chase_xy[0].disp.pos;
    } else {
        bgw_ptr->old_pos_x = bgw_ptr->wxy[0].disp.pos;
    }

    if (bg_w.chase_flag & 0xF) {
        bgw_ptr->chase_xy[0].cal = bgw_ptr->speed_x * bg_w.bg2_sp_x2;
        bgw_ptr->chase_xy[0].disp.pos += bgw_ptr->pos_x_work;
    } else {
        bgw_ptr->wxy[0].cal = bgw_ptr->xy[0].cal = bgw_ptr->speed_x * bg_w.bg2_sp_x2;
        bgw_ptr->xy[0].disp.pos += bgw_ptr->pos_x_work;
        bgw_ptr->wxy[0].disp.pos = bgw_ptr->xy[0].disp.pos;
    }

    if (!(bg_w.chase_flag & 0xF)) {
        bgw_ptr->chase_xy[0].disp.pos = bgw_ptr->wxy[0].disp.pos;
    }
}

void bg_y_move_check() {
    if (bg_w.chase_flag & 0xF0) {
        bgw_ptr->chase_xy[1].cal = bgw_ptr->speed_y * bg_w.bg2_sp_y;

        if (bgw_ptr->y_limit2 < bgw_ptr->chase_xy[1].disp.pos) {
            bgw_ptr->chase_xy[1].disp.pos = bgw_ptr->y_limit2;
            bgw_ptr->chase_xy[1].disp.low = 0;
        }

        bgw_ptr->chase_xy[1].disp.pos += bgw_ptr->pos_y_work;

        return;
    }

    bgw_ptr->xy[1].cal = bgw_ptr->speed_y * bg_w.bg2_sp_y;

    if (bgw_ptr->y_limit2 < bgw_ptr->xy[1].disp.pos) {
        bgw_ptr->xy[1].disp.pos = bgw_ptr->y_limit2;
        bgw_ptr->xy[1].disp.low = 0;
    }

    bgw_ptr->xy[1].disp.pos += bgw_ptr->pos_y_work;
    bgw_ptr->wxy[1].cal = bgw_ptr->xy[1].cal;
}

// Centre the zoom frame on scr_req_x, folded through the bg slot's own offset.
static void zoom_frame_center_offset(void) {
    s16 pos_w;

    if (bg_w.bgw[1].zuubun != 0) {
        bg_w.center_x = scr_req_x + 512;
        pos_w = bg_w.bgw[1].wxy[0].disp.pos + 512;
    } else {
        bg_w.center_x = scr_req_x;
        pos_w = bg_w.bgw[1].wxy[0].disp.pos;
    }

    pos_w -= bg_w.pos_offset;
    bg_w.center_x -= pos_w;
}

// One Frame_Down step of the zoom frame, with the completion bookkeeping.
static void zoom_frame_down_step(void) {
    Frame_Down((u16)bg_w.center_x, (u16)bg_w.center_y, 1);
    bg_w.bg_f_x++;
    bg_w.bg_f_y++;

    if (bg_w.bg_f_x == 64) {
        bg_w.frame_flag = 0;
        Zoomf_Init();
    }
}

// The zoom frame holds at its end position while the stage is stopped there.
static bool zoom_frame_held(void) {
    return bg_app_stop && bg_w.bg_f_x == 64;
}

// Start a fresh zoom frame: latch the flags and centre the view on the
// requested screen position, clamped to the visible window.
static void zoom_frame_start(void) {
    bg_w.frame_flag = 1;
    bg_w.old_frame_flag = 1;
    bg_w.center_y = 224 - scr_req_y;
    if (bg_w.center_y < 0) {
        bg_w.center_y = 0;
    }
    if (scr_req_x < bg_w.bgw[1].l_limit2 || bg_w.bgw[1].r_limit2 < scr_req_x) {
        zoom_frame_center_offset();
    } else {
        bg_w.center_x = 192;
        bg_w.center_y = 224;
    }
}

// Advance or hold the zoom frame while a zoom request is active.
static void zoom_frame_request_step(void) {
    if (bg_w.bg_f_x > bg_w.frame_deff) {
        Frame_Up((u16)bg_w.center_x, (u16)bg_w.center_y, 1);
        bg_w.bg_f_x--;
        bg_w.bg_f_y--;
        return;
    }
    if (bg_w.bg_f_x < bg_w.frame_deff) {
        zoom_frame_down_step();
    }
}

void zoom_ud_check() {
    s16 work, work2;
    if (bg_app) {
        return;
    }
    if (Bonus_Game_Flag) {
        return;
    }
    if (zoom_frame_held()) {
        return;
    }
    work2 = zoom_request_flag & 0xFF;
    bg_w.frame_deff = 64 - zoom_request_level;
    work = (~(zoom_req_flag_old) & (zoom_request_flag) & 0xFF);
    if (work && !bg_w.frame_flag) {
        zoom_frame_start();
    }
    if (work2) {
        zoom_frame_request_step();
    } else if (bg_w.bg_f_x < 64) {
        zoom_frame_down_step();
    }
}

void suzi_offset_set(WORK_Other* ewk) {
    if (ewk->wu.sync_suzi == 1) {
        suzi_offset_set_sub(ewk);
    }
}

static s32 suzi_offset_set_sub(WORK_Other* ewk) {
    s16 work, work2;

    work = ewk->wu.xyz[1].disp.pos & 0x300;
    work = 0x300 - work;

    work2 = ewk->wu.xyz[1].disp.pos & 0xFF;
    work2 = 0x100 - work2;

    work += work2;

    return 0;
}

void suzi_sync_pos_set(WORK_Other* ewk) {
    s16 work;

    if (ewk->wu.sync_suzi) {
        if (ewk->wu.sync_suzi == 2) {
            suzi_offset_set_sub(ewk);
        }

        work = bg_suzi_line_scroll(ewk->wu.my_family - 1, ewk->wu.suzi_offset); /* vehicle-only: main's value-semantics suzi_offset via line-scroll (main's own expression; #444 replaced the pin's pointer indirection) */
        work -= 0x200;
    } else {
        work = 0;
    }

    ewk->wu.position_x = ewk->wu.xyz[0].disp.pos - work & 0xFFFF;
    ewk->wu.position_y = ewk->wu.xyz[1].disp.pos & 0xFFFF;
}

// Mirror one bg slot into its screen-move position and family coordinates.
static void bg_family_set_one(s32 num_of_bg, s16 y_extra) {
    s16 x, y;

    x = bg_w.bgw[num_of_bg].position_x;
    y = bg_w.bgw[num_of_bg].position_y;
    y += y_extra;
    Scrn_Move_Set(num_of_bg, x, y);
    x = -x & 0xFFFF;
    y = (768 - (y & 0xFFFF)) & 0xFFFF;
    Family_Set_W(num_of_bg + 1, x, y);
}

void Bg_Family_Set() {
    s8 i;

    for (i = 0; i < bg_w.scno; i++) {
        bg_family_set_one(i, 0);
    }
}

void Bg_Family_Set_appoint(s32 num_of_bg) {
    bg_family_set_one(num_of_bg, 0);
}

void Bg_Family_Set_2() {
    s8 i;

    for (i = 0; i < bg_w.scno; i++) {
        bg_family_set_one(i, 8);
    }
}

void Bg_Family_Set_2_appoint(s32 num_of_bg) {
    bg_family_set_one(num_of_bg, 8);
}

void ake_Family_Set2() {
    s16 x = bg_w.bgw[3].position_x;
    s16 y = bg_w.bgw[3].position_y;

    Scrn_Move_Set(3, x, y);
    x = 512 - bg_w.pos_offset;
    y = 0;
    x = -x & 0xFFFF;
    y = (768 - (y & 0xFFFF)) & 0xFFFF;
    Family_Set_W(4, x, y);
}

void bg_pos_hosei_sub2(s16 bg_no) {
    u16 pos;
    s16 pos2;

    pos2 = bg_w.bgw[bg_no].wxy[0].disp.pos;
    pos = pos2 & 0xFFFF;

    pos -= bg_w.pos_offset;
    pos2 -= bg_w.pos_offset;
    pos += quake_x_tbl[bg_w.quake_x_index];
    pos2 += quake_x_tbl[bg_w.quake_x_index];

    bg_w.bgw[bg_no].position_x = pos & 0xFFFF;
    bg_w.bgw[bg_no].abs_x = pos2;

    pos2 = bg_w.bgw[bg_no].xy[1].disp.pos;
    pos = pos2 & 0xFFFF;

    pos += quake_y_tbl[bg_w.quake_y_index];
    pos2 += quake_y_tbl[bg_w.quake_y_index];

    bg_w.bgw[bg_no].position_y = pos & 0xFFFF;
    bg_w.bgw[bg_no].abs_y = pos2;
}

void bg_pos_hosei_sub3(s16 bg_no) {
    u16 pos;
    s16 pos2;

    pos2 = bg_w.bgw[bg_no].wxy[0].disp.pos;
    pos = pos2 & 0xFFFF;

    pos -= bg_w.pos_offset;
    pos2 -= bg_w.pos_offset;

    bg_w.bgw[bg_no].position_x = pos & 0xFFFF;
    bg_w.bgw[bg_no].abs_x = pos2;

    pos2 = bg_w.bgw[bg_no].xy[1].disp.pos;
    pos = pos2 & 0xFFFF;

    bg_w.bgw[bg_no].position_y = pos & 0xFFFF;
    bg_w.bgw[bg_no].abs_y = pos2;
}

void bg_pos_hosei2() {
    s16 bg_no = 0;
    u16 pos;
    u16 pos2;

    while (bg_no < bg_w.scno) {
        if ((bg_w.chase_flag & 0xF) != 0) {
            pos2 = bg_w.bgw[bg_no].chase_xy[0].disp.pos;
        } else {
            pos2 = bg_w.bgw[bg_no].wxy[0].disp.pos;
        }

        pos = pos2 & 0xFFFF;
        pos -= bg_w.pos_offset;
        pos += quake_x_tbl[bg_w.quake_x_index];

        bg_w.bgw[bg_no].position_x = pos & 0xFFFF;

        pos2 -= bg_w.pos_offset;
        pos2 += quake_x_tbl[bg_w.quake_x_index];

        bg_w.bgw[bg_no].abs_x = pos2;

        if ((bg_w.chase_flag & 0xF0) != 0) {
            pos2 = bg_w.bgw[bg_no].chase_xy[1].disp.pos;
        } else {
            pos2 = bg_w.bgw[bg_no].xy[1].disp.pos;
        }

        pos = pos2 & 0xFFFF;
        pos += quake_y_tbl[bg_w.quake_y_index];
        pos2 += quake_y_tbl[bg_w.quake_y_index];

        bg_w.bgw[bg_no].position_y = pos & 0xFFFF;
        bg_w.bgw[bg_no].abs_y = pos2;

        bg_no++;
    }
}

s16 get_center_position() {
    if (Bonus_Game_Flag == 0x15) {
        return 0x200;
    }

    return bg_w.bgw[1].wxy[0].disp.pos;
}

s16 get_height_position() {
    return bg_w.bgw[1].xy[1].disp.pos;
}

void bg_work_clear() {
    s16 i;

    bg_w.bg_routine = 0;
    bg_w.bg_r_1 = 0;
    bg_w.bg_r_2 = 0;
    bg_w.compel_flag = 0;
    win_sp_flag = 0;
    bg_stop = 0;
    akebono_flag = 0;
    aku_flag = 0;
    sa_pa_flag = 0;
    bg_app = 0;
    bg_app_stop = 0;

    for (i = 0; i < 7; i++) {
        bg_w.bgw[i].r_no_0 = 0;
        bg_w.bgw[i].r_no_1 = 0;
        bg_w.bgw[i].r_no_2 = 0;
    }
}

void compel_bg_init_position() {
    s16 i;

    bg_w.compel_flag = 0;
    Zoomf_Init();
    bg_w.bg_f_x = 0x40;
    bg_w.bg_f_y = 0x40;
    bg_w.scr_stop = 0;
    bg_w.frame_flag = 0;
    bg_w.bg2_sp_x2 = bg_w.bg2_sp_x = 0;

    for (i = 0; i < 7; i++) {
        bg_w.bgw[(i)].xy[0].disp.pos = bg_w.bgw[(i)].wxy[0].disp.pos = bg_w.bgw[(i)].pos_x_work;
        bg_w.bgw[(i)].xy[1].disp.pos = bg_w.bgw[(i)].wxy[1].disp.pos = bg_w.bgw[(i)].pos_y_work;
        bg_w.bgw[(i)].xy[0].disp.low = bg_w.bgw[(i)].wxy[0].disp.low = 0;
        bg_w.bgw[(i)].xy[0].disp.low = bg_w.bgw[(i)].wxy[0].disp.low = 0;
        bg_w.bgw[(i)].old_pos_x = bg_w.bgw[(i)].wxy[0].disp.pos;
    }
}

void bg_base_move_common() {
    bg_base_x_move_check();
    bg_base_y_move_check();
    bg_chase_move();
}

void bg_move_common() {
    bg_x_move_check();
    bg_y_move_check();
}

// Stage textures are re-loaded unless all three character slots hold the
// default (#2). The loop keeps the condition trivial.
static bool stage_textures_needed(void) {
    u8 i;

    for (i = 0; i < 3; i++) {
        if (G_No[i] != 2) {
            return true;
        }
    }

    return false;
}

// Zero the per-bg work fields that both initialization paths reset. Every
// field is stored exactly once per slot, so store order within a slot is
// unobservable.
static void bg_work_zero_slots(void) {
    u8 i;

    for (i = 0; i < 7; i++) {
        bg_w.bgw[i].pos_x_work = bg_w.bgw[i].pos_y_work = 0;
        bg_w.bgw[i].zuubun = 0;
        bg_w.bgw[i].xy[0].cal = bg_w.bgw[i].xy[1].cal = 0;
        bg_w.bgw[i].wxy[0].cal = bg_w.bgw[i].wxy[1].cal = 0;
        bg_w.bgw[i].hos_xy[0].cal = bg_w.bgw[i].hos_xy[1].cal = 0;
        bg_w.bgw[i].speed_x = bg_w.bgw[i].speed_y = 0;
        bg_w.bgw[i].rewrite_flag = 0;
        bg_w.bgw[i].fam_no = i;
        bg_w.bgw[i].r_no_1 = bg_w.bgw[i].r_no_2 = 0;
    }
}

// Reset the bg run-state scalars shared by both initialization paths.
static void bg_run_state_reset(void) {
    bg_w.scr_stop = 0;
    bg_w.frame_flag = 0;
    bg_w.bg_f_x = 0x40;
    bg_w.bg_f_y = 0x40;
    bg_w.bg2_sp_x2 = bg_w.bg2_sp_x = 0;
    bg_w.max_x = 8;
    bg_w.old_chase_flag = bg_w.chase_flag = 0;
    bg_w.quake_x_index = 0;
    bg_w.quake_y_index = 0;
}

void bg_initialize() {
    const s16* ptr;
    u8 i;

    Bg_Off_R(7);
    Family_Init();
    Scrn_Pos_Init();
    Zoomf_Init();
    bg_w.bg_opaque = stage_opaque[bg_w.stage];
    Screen_Switch = 0;
    Screen_Switch_Buffer = 0;
    bg_disp_off = 0;
    bg_w.bg_index = bg_index_tbl[bg_w.stage][bg_w.area];
    bg_w.scno = use_scr[bg_w.bg_index];
    bg_w.scrno = use_real_scr[bg_w.bg_index];
    y_sitei_flag = 0;
    y_sitei_pos = 0;

    if (stage_textures_needed()) {
        Bg_Texture_Load_EX();
    }

    Bg_Kakikae_Set();
    bg_w.pos_offset = 0xC0;

    bg_work_zero_slots();
    bg_run_state_reset();
    bg_w.frame_deff = 0x40;

    for (i = 0; i < bg_w.scno; i++) {
        bg_w.bgw[i].speed_x = *msp[bg_w.bg_index][i];
        bg_w.bgw[i].speed_y = msp[bg_w.bg_index][i][1];
        bg_w.bgw[i].rewrite_flag = 0;
        bg_w.bgw[i].xy[1].disp.pos = bg_w.bgw[i].wxy[1].disp.pos = bg_w.bgw[i].pos_y_work = 0;
        ptr = limit_tbl3[bg_w.bg_index][i];
        bg_w.bgw[i].l_limit2 = *ptr++;
        bg_w.bgw[i].r_limit2 = *ptr++;
        bg_w.bgw[i].y_limit = *ptr++;
        bg_w.bgw[i].y_limit2 = *ptr++;
        bg_w.bgw[i].frame_deff = 0;
        bg_w.bgw[i].max_x_limit = bg_w.bgw[i].speed_x * bg_w.max_x;
    }

    if (bg_w.stage != 4) {
        base_y_pos = 0x28;
    } else {
        base_y_pos = 0x30;
    }

    if (bg_w.stage > 19) {
        bg_pos_hosei_sub3(2);
        Bg_Family_Set_appoint(2);
    }

    bg_pos_hosei2();
    Bg_Family_Set();
}

void akebono_initialize() {
    bg_w.bgw[3].xy[0].cal = bg_w.bgw[3].wxy[0].cal = 0x100000;
    bg_w.bgw[3].xy[1].cal = bg_w.bgw[3].wxy[1].cal = 0;
    bg_w.bgw[3].position_x = 0xC0 - bg_w.pos_offset;
    bg_w.bgw[3].position_y = 0;
    Bg_Family_Set_appoint(3);
    bg_w.bgw[3].r_no_1 = bg_w.bgw[3].r_no_2 = 0;
    bg_w.bgw[3].fam_no = 3;
    Bg_Off_R(8);
}

void bg_etc_write(s16 type) {
    u8 i;

    Family_Init();
    Scrn_Pos_Init();
    Zoomf_Init();
    bg_w.bg_opaque = 224;
    Screen_Switch = 0;
    Screen_Switch_Buffer = 0;
    bg_disp_off = 0;
    bg_w.scno = bg_w.scrno = use_scr2[type];
    bg_w.pos_offset = 192;

    Bg_Texture_Load2((u8)type);

    bg_work_zero_slots();
    bg_run_state_reset();

    for (i = 0; i < bg_w.scno; i++) {
        bg_w.bgw[i].hos_xy[0].cal = bg_w.bgw[i].wxy[0].cal = bg_w.bgw[i].xy[0].cal = bg_pos_tbl2[type][i][0];
        bg_w.bgw[i].hos_xy[1].cal = bg_w.bgw[i].wxy[1].cal = bg_w.bgw[i].xy[1].cal = bg_pos_tbl2[type][i][1];
        bg_w.bgw[i].pos_y_work = bg_w.bgw[i].xy[1].disp.pos;
        bg_w.bgw[i].old_pos_x = bg_w.bgw[i].pos_x_work = bg_w.bgw[i].xy[0].disp.pos;
        bg_w.bgw[i].speed_x = msp2[type][i][0];
        bg_w.bgw[i].speed_y = msp2[type][i][1];
        bg_w.bgw[i].rewrite_flag = 0;
        bg_w.bgw[i].zuubun = 0;
        bg_w.bgw[i].frame_deff = 64;
        bg_w.bgw[i].max_x_limit = bg_w.bgw[i].speed_x * bg_w.max_x;
    }

    base_y_pos = 40;
}

s32 Ck_Range_Out_S(WORK_Other* ewk, s16 BG_No, s16 R) {
    s16 x;

    x = ewk->wu.xyz[0].disp.pos - bg_w.bgw[BG_No].wxy[0].disp.pos;

    if (x < 0) {
        x = -x;
    }

    if (x - R > 192) {
        return 1;
    }

    return 0;
}

/* ---- ported verbatim from bench/main (vehicle-only link completion) ---- */

/// How much a line's scroll moves per 16.16 unit of `zuubun * (pos - pos_x_work)`
static s32 bg_suzi_line_weight(const BGW* bgw, s16 line) {
    s16 rel;

    if ((line >= 512) && (line < bgw->no_suzi_line)) {
        line = bgw->start_suzi;
    }

    rel = line - bgw->start_suzi;

    if (rel < 0) {
        return 0;
    }

    if (rel < bgw->u_line) {
        return rel - bgw->u_line;
    }

    rel -= bgw->u_line;

    if (rel < bgw->d_line) {
        return rel;
    }

    // Lines after the fan repeat its last line
    return bgw->d_line - 1;
}

s16 bg_suzi_line_scroll(s16 bgnm, s16 line) {
    const BGW* bgw = &bg_w.bgw[bgnm];
    s16 pos;
    u32 scroll;

    if (bg_line_scroll_tbl[bg_w.bg_index] != NULL) {
        return bg_line_scroll_tbl[bg_w.bg_index](bgnm, line);
    }

    if (bg_w.chase_flag & 0xF) {
        pos = bgw->chase_xy[0].disp.pos;
    } else {
        pos = bgw->wxy[0].disp.pos;
    }

    scroll = (u32)bgw->zuubun * (u32)bg_suzi_line_weight(bgw, line) * (u32)(pos - bgw->pos_x_work);
    scroll += LINE_SCROLL_BASE << 16;
    return scroll >> 16;
}

/// @return Whether the area changes. If so, call `bg_next_area_finish` once the resources are loaded.
bool bg_next_area_begin() {
    const s16 next_area = SDL_min(bg_w.area + 1, 2);

    if (bg_index_tbl[bg_w.stage][next_area] == bg_index_tbl[bg_w.stage][bg_w.area]) {
        return false;
    }

    effect_work_quick_init();
    purge_texcash_work(7); // Stage objects
    Bg_Close();
    Purge_memory_of_kind_of_key(18); // Stage PPG
    Purge_memory_of_kind_of_key(19); // Stage textures

    bg_w.area = next_area;
    Push_LDREQ_Queue_Area(bg_index_tbl[bg_w.stage][bg_w.area]);
    return true;
}

void bg_next_area_finish() {
    bg_work_clear();
    make_texcash_work(7); // Stage objects
}
