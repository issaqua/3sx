/**
 * @file pls01.c
 * Player Utility and Common Mechanics Library
 */

#include "sf33rd/Source/Game/engine/pls01.h"
#include "arcade/arcade_balance.h"
#include "common.h"
#include "constants.h"
#include "sf33rd/Source/Game/engine/caldir.h"
#include "sf33rd/Source/Game/engine/charset.h"
#include "sf33rd/Source/Game/engine/grade.h"
#include "sf33rd/Source/Game/engine/hitcheck.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/stage/bg_sub.h"
#include "sf33rd/Source/Game/system/sysdir.h"

const u8 about_rno[6] = { 0, 1, 2, 1, 2, 0 };

const s16 sel_hd_fg_hos[20][2] = { { 0, 92 }, { 24, 76 }, { 8, 76 },   { 20, 64 }, { 0, 84 }, { 4, 80 }, { 8, 88 },
                                   { 4, 68 }, { 0, 72 },  { -16, 64 }, { 20, 64 }, { 8, 76 }, { 8, 76 }, { 0, 92 },
                                   { 8, 76 }, { 0, 76 },  { 14, 58 },  { 0, 104 }, { 4, 80 }, { 4, 87 } };

const s16 dir32_rl_conv[32] = { 0,  31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17,
                                16, 15, 14, 13, 12, 11, 10, 9,  8,  7,  6,  5,  4,  3,  2,  1 };

const s16 dir32_sel_tbl[2][32] = {
    { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0 }
};

const s16 chcgp_hos[20] = { 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1 };

s32 sa_stop_check() { // 🟢
    if (plw[0].sa_stop_flag != 0) {
        return 1;
    }

    if (plw[1].sa_stop_flag != 0) {
        return 1;
    }

    return 0;
}

void check_my_tk_power_off(PLW* wk, PLW* /* unused */) { // 🟢
    if (wk->wu.old_rno[1] != 1) {
        return;
    }

    if (wk->wu.old_rno[2] < 8 && wk->wu.old_rno[2] > 3) {
        return;
    }

    wk->tk_dageki = 0;
    wk->tk_nage = 0;
    wk->tk_kizetsu = 0;
}

void check_em_tk_power_off(PLW* wk, PLW* tk) { // 🟢
    if (about_rno[wk->wu.old_rno[1]] != 1) {
        return;
    }

    tk->tk_dageki -= wk->utk_dageki;
    tk->tk_nage -= wk->utk_nage;
    tk->tk_kizetsu -= wk->utk_kizetsu;
    wk->utk_dageki = wk->utk_nage = wk->utk_kizetsu = 0;

    if (tk->tk_dageki < 0) {
        tk->tk_dageki = 0;
    }

    if (tk->tk_nage < 0) {
        tk->tk_nage = 0;
    }

    if (tk->tk_kizetsu < 0) {
        tk->tk_kizetsu = 0;
    }
}

s16 check_ukemi_flag(PLW* wk) { // 🟢
    return wk->cp->waza_flag[7];
}

s32 check_rl_flag(WORK* wk) { // 🟢
    return wk->rl_flag == wk->rl_waza;
}

// True when a screen position lies within an inclusive bounds pair.
static bool pos_in_range(s16 pos, const s16* bounds) {
    if (pos < bounds[0]) {
        return false;
    }

    return pos <= bounds[1];
}

// Rail waza from the side of the target: leading determines the waza, a tie
// alternates from the target's current waza.
static void set_rl_waza_by_side(PLW* wk) {
    WORK* em = (WORK*)wk->wu.target_adrs;
    s16 result = wk->wu.xyz[0].disp.pos - em->xyz[0].disp.pos;

    if (result > 0) {
        wk->wu.rl_waza = 0;
    } else if (result < 0) {
        wk->wu.rl_waza = 1;
    } else {
        wk->wu.rl_waza = (em->rl_waza + 1) & 1;
    }
}

void set_rl_waza(PLW* wk) { // 🟢
    s16 result;

    if (Bonus_Game_Flag != 20) {
        set_rl_waza_by_side(wk);
        return;
    }

    if (wk->wu.operator == 0) {
        wk->wu.rl_waza = wk->wu.rl_flag;
        return;
    }

    if (!pos_in_range(wk->wu.xyz[0].disp.pos, bs2_hosei)) {
        set_rl_waza_by_side(wk);
        return;
    }

    result = wk->cp->sw_lvbt & 0xF;

    if (result != 0 && !(result & 3)) {
        wk->wu.rl_waza = (result & 8) != 0;
    } else {
        wk->wu.rl_waza = wk->wu.rl_flag;
    }
}

s16 check_rl_on_car(PLW* wk) { // 🟢
    s16 rnum = 0;

    if (Bonus_Game_Flag != 20) {
        return 0;
    }

    if (wk->wu.operator == 0) {
        return 0;
    }

    if (bs2_floor[2] == 0) {
        return 0;
    }

    wk->bs2_area_car = 0;
    wk->bs2_over_car = 0;

    if (pos_in_range(wk->wu.xyz[0].disp.pos, bs2_floor)) {
        wk->bs2_area_car = 1;
    }

    if (pos_in_range(wk->wu.xyz[0].disp.pos, bs2_hosei)) {
        rnum = 1;
    }

    if (wk->wu.xyz[1].disp.pos + wk->wu.cg_jphos >= bs2_floor[2]) {
        wk->bs2_over_car = 1;
    }

    return rnum;
}

// Refresh the bonus-stage car-zone flags for the current position.
static void refresh_car_zone_flags(PLW* wk) {
    wk->bs2_area_car2 = 0;
    wk->bs2_over_car2 = 0;

    if (pos_in_range(wk->wu.xyz[0].disp.pos, bs2_floor)) {
        wk->bs2_area_car2 = 1;
    }

    if (wk->wu.xyz[1].disp.pos + wk->wu.cg_jphos > bs2_floor[2]) {
        wk->bs2_over_car2 = 1;
    }
}

s32 saishin_bs2_area_car(PLW* wk) { // 🟡
    refresh_car_zone_flags(wk);

    if (pcon_dp_flag) {
        return 1;
    }

    // Balance mode gates on riding the car; classic mode grants the zone
    // while hopping high enough.
    if (ArcadeBalance_IsEnabled()) {
        if (!wk->bs2_over_car) {
            return 0;
        }
    } else if (wk->wu.mvxy.a[1].sp >= 2) {
        return 1;
    }

    if (wk->bs2_over_car2 || !wk->bs2_area_car2) {
        return 1;
    }

    return 0;
}

s8 saishin_bs2_on_car(PLW* wk) { // 🟢
    if (wk->bs2_on_car && (wk->wu.xyz[1].disp.pos > (bs2_floor[2] + 2))) {
        wk->bs2_on_car = 0;
    }

    return wk->bs2_on_car;
}

// Triangle-jump stances: the pat statuses that allow the wall jump.
static const s16 SANKAKU_PAT_STATUS[4] = { 20, 24, 26, 30 };

// True when a pat status is one of the triangle-jump stances.
static bool is_sankaku_pat(u8 pat) {
    s8 i;

    for (i = 0; i < 4; i++) {
        if (SANKAKU_PAT_STATUS[i] == pat) {
            return true;
        }
    }

    return false;
}

// Start a graded jump routine: reset the routine slots, neutralise the jump
// direction, and credit the command waza to the grade.
static s32 start_jump_waza(PLW* wk, s16 routine) {
    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[2] = routine;
    wk->wu.routine_no[3] = 0;
    wk->jpdir = 0;
    grade_add_command_waza(wk->wu.id);
    return 1;
}

s32 check_air_jump(PLW* wk) { // 🟢
    if (wk->spmv_ng_flag & DIP_AIR_JUMP_DISABLED) {
        return 0;
    }

    if (wk->extra_jump) {
        return 0;
    }

    if (wk->air_jump_ok_time) {
        return 0;
    }

    if (wk->wu.pat_status < 20 || wk->wu.pat_status > 30) {
        return 0;
    }

    if (wk->wu.position_y < 48) {
        return 0;
    }

    if (!(wk->cp->sw_now & 1)) {
        return 0;
    }

    return start_jump_waza(wk, 53);
}

s32 check_sankaku_tobi(PLW* wk) { // 🟢
    if (wk->spmv_ng_flag & DIP_WALL_JUMP_DISABLED) {
        return 0;
    }

    if (wk->extra_jump) {
        return 0;
    }

    if (!is_sankaku_pat(wk->wu.pat_status)) {
        return 0;
    }

    if (wk->micchaku_wall_time == 8 || wk->micchaku_wall_time == 0) {
        return 0;
    }

    if (!(wk->micchaku_flag & wk->cp->sw_lvbt >> 2)) {
        return 0;
    }

    return start_jump_waza(wk, 52);
}

void check_extra_jump_timer(PLW* wk) { // 🟡
    if (wk->air_jump_ok_time) {
        wk->air_jump_ok_time--;
    }

    if (wk->wu.xyz[1].disp.pos > 48 && wk->micchaku_flag) {
        if (!ArcadeBalance_IsEnabled()) {
            if (wk->wu.routine_no[1] == 1) {
                wk->micchaku_wall_time = 0;
            }
        }

        wk->micchaku_wall_time++;

        if (wk->micchaku_wall_time > 8) {
            wk->micchaku_wall_time = 8;
        }
    } else {
        wk->micchaku_wall_time = 0;
    }
}

// Rebuild the triangle-jump launch velocity: mirror the horizontal speed
// positive, scale the vertical hop by the landing state, floor it at 4.
static void remake_jump_velocity(WORK* wk) {
    if (wk->mvxy.a[0].sp < 0) {
        wk->mvxy.a[0].sp = -wk->mvxy.a[0].sp;
        wk->mvxy.d[0].sp = -wk->mvxy.d[0].sp;
    }

    if (wk->mvxy.a[1].real.h <= 0) {
        wk->mvxy.a[1].real.h = 4;
        wk->mvxy.a[0].real.h = wk->mvxy.a[0].real.h * 5 / 4;
    } else {
        wk->mvxy.a[1].real.h = wk->mvxy.a[1].real.h * 4 / 3;
        wk->mvxy.a[0].real.h = wk->mvxy.a[0].real.h * 5 / 4;
        wk->mvxy.a[1].real.h += 2;
    }

    if (wk->mvxy.a[1].real.h < 4) {
        wk->mvxy.a[1].real.h = 4;
    }
}

void remake_sankaku_tobi_mvxy(WORK* wk, u8 kabe) { // 🟡
    if (kabe == 1) {
        wk->rl_flag = 0;
    } else if (kabe == 2) {
        wk->rl_flag = 1;
    } else if (kabe == 0) {
        wk->rl_flag = (wk->position_x > get_center_position()) ? 0 : 1;
    }

    remake_jump_velocity(wk);

    if (!ArcadeBalance_IsEnabled()) {
        wk->mvxy.d[1].sp = -0x8800;
    }
}

// True when the dash is refused: not in bonus stage (or off the car) while airborne.
static bool dash_blocked_off_car(PLW* wk) {
    if (Bonus_Game_Flag == 20 && wk->bs2_on_car) {
        return false;
    }

    return wk->wu.xyz[1].disp.pos > 0;
}

s16 check_F_R_dash(PLW* wk) { // 🟢
    s16 num;

    if (dash_blocked_off_car(wk)) {
        return 0;
    }

    num = (wk->cp->waza_flag[0] != 0) + (wk->cp->waza_flag[1] != 0) * 2;

    // Both dash flags together: the lever direction picks one of them.
    if (num == 3) {
        num = (wk->cp->lever_dir < 2) ? 1 : 2;
    }

    if (num == 1 && !(wk->spmv_ng_flag & DIP_FORWARD_DASH_DISABLED)) {
        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 5;
        wk->wu.routine_no[3] = 0;
        grade_add_command_waza(wk->wu.id);
        return 1;
    }

    if (num == 2 && !(wk->spmv_ng_flag & DIP_BACK_DASH_DISABLED)) {
        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 6;
        wk->wu.routine_no[3] = 0;
        grade_add_command_waza(wk->wu.id);
        return 1;
    }

    return 0;
}

s32 check_360_jump(PLW* wk) { // 🔵
    // Original check
    // if (wk->spmv_ng_flag & 0x10000) {
    //     return 0;
    // }

    if (get_arcade_flags(wk->player_number) & 0x10000) {
        return 0;
    }

    if (wk->cp->waza_flag[13] == 0) {
        return 0;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[2] = 19;
    wk->wu.routine_no[3] = 0;
    wk->jpdir = 0;
    return 1;
}

s32 check_jump_ready(PLW* wk) { // 🟢
    if (!(wk->cp->sw_new & 1)) {
        return 0;
    }

    if (!(wk->spmv_ng_flag & DIP_HIGH_JUMP_DISABLED) && wk->cp->waza_flag[2] != 0) {
        wk->wu.routine_no[2] = 17;
        grade_add_command_waza(wk->wu.id);
    } else {
        if (wk->spmv_ng_flag & DIP_JUMP_DISABLED) {
            return 0;
        }

        wk->wu.routine_no[2] = 16;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[3] = 0;
    wk->jpdir = 0;
    return 1;
}

s32 check_hijump_only(PLW* wk) { // 🟢
    if (wk->spmv_ng_flag & DIP_HIGH_JUMP_DISABLED) {
        return 0;
    }

    if (!(wk->cp->sw_new & 1)) {
        return 0;
    }

    if (wk->cp->waza_flag[2] == 0) {
        return 0;
    }

    if (wk->wu.xyz[1].disp.pos > 0) {
        return 0;
    }

    return start_jump_waza(wk, 17);
}

s32 check_bend_myself(PLW* wk) { // 🟢
    if (!(wk->cp->sw_new & 2)) {
        return 0;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[2] = 8;
    wk->wu.routine_no[3] = 0;
    return 1;
}

s16 check_F_R_walk(PLW* wk) { // 🟢
    s16 rnum = 0;

    switch (wk->cp->lever_dir) {
    case 1:
        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 3;
        wk->wu.routine_no[3] = 0;
        rnum = 1;
        break;

    case 2:
        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 4;
        wk->wu.routine_no[3] = 0;
        rnum = 1;
        break;
    }

    return rnum;
}

s16 check_arcade_walk_start(PLW* wk) { // 🔵
    s16 rnum = 0;

    switch (wk->cp->lever_dir) {
    case 1:
        // Original check
        // if (wk->spmv_ng_flag & 1) {
        //     break;
        // }

        if (get_arcade_flags(wk->player_number) & 1) {
            break;
        }

        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 11;
        wk->wu.routine_no[3] = 0;
        rnum = 1;
        break;

    case 2:
        // Original check
        // if (wk->spmv_ng_flag & 2) {
        //     break;
        // }

        if (get_arcade_flags(wk->player_number) & 2) {
            break;
        }

        wk->wu.routine_no[1] = 0;
        wk->wu.routine_no[2] = 12;
        wk->wu.routine_no[3] = 0;
        rnum = 1;
        break;
    }

    return rnum;
}

s32 check_turn_to_back(PLW* wk) { // 🟢
    if (wk->hurimukenai_flag) {
        return 0;
    }

    if (Bonus_Game_Flag == 20) {
        if (check_rl_flag(&wk->wu)) {
            return 0;
        }
    } else if (check_hurimuki(&wk->wu)) {
        return 0;
    }

    if (wk->cp->sw_lvbt & 2) {
        wk->wu.routine_no[2] = 10;
    } else {
        wk->wu.routine_no[2] = 2;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[3] = 0;
    wk->wu.cg_type = 0;
    wk->hurimukenai_flag = 1;
    return 1;
}

s32 check_hurimuki(WORK* wk) { // 🟢
    WORK* em = (WORK*)wk->target_adrs;
    s16 result = wk->xyz[0].disp.pos - em->old_pos[0];

    if (result) {
        if (result > 0) {
            return wk->rl_flag == 0;
        } else {
            return wk->rl_flag;
        }
    }

    return 1;
}

// Restart the walk routine in the neutral or forward walk slot.
static void restart_walk(PLW* wk) {
    if (wk->wu.pat_status < 32) {
        wk->wu.routine_no[2] = 1;
    } else {
        wk->wu.routine_no[2] = 9;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[3] = 0;
}

s16 check_walking_lv_dir(PLW* wk) { // 🟢
    s16 expected_routine;

    if (wk->cp->lever_dir == 1) {
        expected_routine = 3;
    } else if (wk->cp->lever_dir == 2) {
        expected_routine = 4;
    } else {
        restart_walk(wk);
        return 1;
    }

    if (wk->wu.routine_no[2] == expected_routine) {
        return 0;
    }

    restart_walk(wk);
    return 1;
}

s32 check_stand_up(PLW* wk) { // 🟢
    if (wk->cp->sw_new & 2) {
        return 0;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[2] = 7;
    wk->wu.routine_no[3] = 0;
    return 1;
}

s32 check_defense_lever(PLW* wk) { // 🟢
    if (wk->spmv_ng_flag & DIP_GUARD_DISABLED) {
        return 0;
    }

    if (!check_em_catt(wk)) {
        return 0;
    }

    if (wk->cp->sw_new & 2) {
        wk->wu.routine_no[2] = 29;
    } else if (check_attbox_dir(wk)) {
        wk->wu.routine_no[2] = 28;
    } else {
        wk->wu.routine_no[2] = 27;
    }

    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[3] = 0;
    return 1;
}

s32 check_em_catt(PLW* wk) { // 🟢
    PLW* em = (PLW*)wk->wu.target_adrs;
    s16 xd;
    s8 rlf;

    if (em->caution_flag == 0) {
        return 0;
    }

    if ((rlf = (wk->wu.rl_flag + em->wu.rl_flag) & 1) == 0) {
        return 0;
    }

    if (wk->cp->lever_dir != 2 || wk->cp->sw_new & 1) {
        return 0;
    }

    xd = wk->wu.xyz[0].disp.pos - em->wu.xyz[0].disp.pos;

    if (xd < 0) {
        xd = -xd;
    }

    if (xd > guard_distance[omop_guard_distance_ix[wk->wu.id]]) {
        return 0;
    }

    return 1;
}

s16 check_attbox_dir(PLW* wk) { // 🟢
    s16 target_pos_x;
    s16 target_pos_y;
    s16 emdir;
    s16* dttbl;

    get_target_att_position((WORK*)wk->wu.target_adrs, &target_pos_x, &target_pos_y);
    dttbl = (s16*)sel_hd_fg_hos[wk->player_number];

    if (wk->wu.rl_flag) {
        emdir = caldir_pos_032(
            wk->wu.xyz[0].disp.pos - dttbl[0], wk->wu.xyz[1].disp.pos + dttbl[1], target_pos_x, target_pos_y);
    } else {
        emdir = caldir_pos_032(
            wk->wu.xyz[0].disp.pos + dttbl[0], wk->wu.xyz[1].disp.pos + dttbl[1], target_pos_x, target_pos_y);
        emdir = dir32_rl_conv[emdir];
    }

    if ((wk->wu.now_koc == 0) && (wk->wu.char_index == 29)) {
        emdir = dir32_sel_tbl[1][emdir];
    } else {
        emdir = dir32_sel_tbl[0][emdir];
    }

    return emdir;
}

// Defence kind in the guard-stance routines 27/28: the down-switch always
// upgrades to 3; otherwise the chcgp bonus plus the attack-box direction
// picks 2 (box open) or 1 (box closed).
static u16 defense_kind_guard(PLW* wk, bool sw_down, s16 routine) {
    if (sw_down) {
        return 3;
    }

    if (!chcgp_hos[wk->player_number]) {
        return 0;
    }

    if (routine == 27) {
        return check_attbox_dir(wk) ? 2 : 0;
    }

    return check_attbox_dir(wk) == 0 ? 1 : 0;
}

// Defence kind in routine 29: without the down-switch the attack-box
// direction picks 2 or 1.
static u16 defense_kind_reverse(PLW* wk, bool sw_down) {
    if (sw_down) {
        return 0;
    }

    if (check_attbox_dir(wk)) {
        return 2;
    }

    return 1;
}

// Commit a defence-kind transition: retarget the routine and advance the
// character move until it lands.
static void commit_defense(PLW* wk, u16 rnum) {
    wk->wu.routine_no[2] = rnum + 26;
    set_char_move_init(&wk->wu, 0, rnum + 28);

    while (wk->wu.cg_type != 1) {
        char_move_z(&wk->wu);
    }
}

u16 check_defense_kind(PLW* wk) { // 🟢
    u16 rnum = 0;
    s16 routine = wk->wu.routine_no[2];
    bool sw_down = wk->cp->sw_new & 2;

    if (routine == 27 || routine == 28) {
        rnum = defense_kind_guard(wk, sw_down, routine);
    } else if (routine == 29) {
        rnum = defense_kind_reverse(wk, sw_down);
    }

    if (rnum) {
        commit_defense(wk, rnum);
    }

    return rnum;
}

// True while a bonus-stage operator is riding with an inactive car zone below.
static bool riding_bonus_car(WORK* wk) {
    if (Bonus_Game_Flag != 20) {
        return false;
    }

    if (wk->operator != 0) {
        return saishin_bs2_area_car((PLW*)wk) == 0;
    }

    return false;
}

void jumping_union_process(WORK* wk, s16 num) { // 🟢
    add_mvxy_speed(wk);
    cal_mvxy_speed(wk);
    char_move(wk);

    if (riding_bonus_car(wk)) {
        if (wk->xyz[1].disp.pos + wk->cg_jphos <= bs2_floor[2]) {
            wk->position_y = wk->xyz[1].disp.pos = bs2_floor[2];
            wk->mvxy.a[1].sp = 0;
            wk->routine_no[3] = num;
            ((PLW*)wk)->bs2_on_car = 1;
            char_move_cmja(wk);
        }

        return;
    }

    if ((wk->xyz[1].disp.pos + wk->cg_jphos) <= 0) {
        wk->position_y = 0;
        wk->xyz[1].cal = 0;
        wk->mvxy.a[1].sp = 0;
        wk->routine_no[3] = num;
        char_move_cmja(wk);
    }
}

s32 check_floor(PLW* wk) { // 🟢
    if (wk->bs2_on_car == 0) {
        return 0;
    }

    if (wk->bs2_area_car) {
        return 0;
    }

    return 1;
}

// Reset the routine slots for a ground-loss transition.
static void set_ground_loss_routine(PLW* wk, s16 routine) {
    wk->wu.routine_no[1] = 0;
    wk->wu.routine_no[2] = routine;
    wk->wu.routine_no[3] = 0;
}

/// Check if player has lost ground under their feet and force a special transition if needed
s32 check_ashimoto(PLW* wk) { // 🟢
    if (check_floor(wk) == 0) {
        return 0;
    }

    set_ground_loss_routine(wk, 54);
    wk->jpdir = JUMP_DIR_NEUTRAL;
    return 1;
}

s32 check_floor_2(PLW* wk) { // 🟢
    WORK* efw;

    if (wk->bs2_on_car == 0) {
        return 0;
    }

    if (wk->bs2_area_car) {
        return 0;
    }

    efw = (WORK*)((WORK*)wk->wu.target_adrs)->my_effadrs;

    if (hit_check_x_only(&wk->wu, efw, &wk->wu.hosei_adrs[1].hos_box[0], &efw->h_hos->hos_box[0]) != 0) {
        return 0;
    }

    return 1;
}

s32 check_ashimoto_ex(PLW* wk) { // 🟢
    if (check_floor_2(wk) == 0) {
        return 0;
    }

    set_ground_loss_routine(wk, 55);
    return 1;
}
