/**
 * @file pass14.c
 * COM Passive: Akuma/Gouki
 */

#include "sf33rd/Source/Game/com/passive/pass14.h"
#include "common.h"
#include "sf33rd/Source/Game/com/com_sub.h"
#include "sf33rd/Source/Game/engine/workuser.h"

/* ===================== Lane B: table-driven pattern dispatch =====================
 * The 253 Passive14_XXXX switch-dispatch functions (near-identical shapes,
 * Code Duplication x252 at baseline) collapse into one data table plus one
 * dispatcher. Behaviour-preserving:
 * - each (pattern, CP_Index) action reproduces the exact call and literal
 *   arguments of the original switch case (generator round-trip verified: the
 *   emitted table is data-identical to the original switches, per the lane-B
 *   card clause 'pattern-table contents stay data-identical');
 * - the single non-literal call site (Passive14_0000 case 0:
 *   Normal_Attack(wk, 0xD, M_Lv[wk->wu.id])) is reproduced verbatim by the
 *   PAS14_NORMAL_ATTACK_M_LV wrapper;
 * - unlisted CP indexes and out-of-range cases still fall to End_Pattern,
 *   matching the original default;
 * - Passive14 keeps its header signature and the same (s16)Pattern_Index
 *   table index expression; the identity Passive14_Tbl (entry i = Passive14_i)
 *   is subsumed by the direct pattern index.
 * The 253 former extern functions and Passive14_Tbl had zero references
 * outside this translation unit (grep-verified at base rev 17d47de7), so their
 * removal is free under the lane API gate's static-promotion clause.
 */

#define PASSIVE14_COUNT 253
#define PASSIVE14_MAX_CP 10

typedef enum {
    /* PAS14_NONE: unlisted action -> End_Pattern (matches the original default) */
    PAS14_NONE = 0,
    PAS14_APPROACH_WALK = 1,
    PAS14_BRANCH_WAIT_AREA = 2,
    PAS14_CHECK_SA = 3,
    PAS14_CHECK_SA_FULL = 4,
    PAS14_COM_RANDOM_SELECT = 5,
    PAS14_COMMAND_ATTACK = 6,
    PAS14_EM_TERM = 7,
    PAS14_ETC_TERM = 8,
    PAS14_FORCED_GUARD = 9,
    PAS14_HI_JUMP_ATTACK_TERM = 10,
    PAS14_J_COMMAND_ATTACK = 11,
    PAS14_JUMP = 12,
    PAS14_JUMP_ATTACK_TERM = 13,
    PAS14_JUMP_COMMAND_ATTACK_TERM = 14,
    PAS14_KEEP_AWAY = 15,
    PAS14_LEVER_ATTACK = 16,
    PAS14_LEVER_OFF = 17,
    PAS14_LEVER_ON = 18,
    PAS14_LOOK = 19,
    PAS14_NEXT_ANOTHER_MENU = 20,
    PAS14_NORMAL_ATTACK = 21,
    PAS14_ONLY_SHOT = 22,
    PAS14_PIERCE_ON = 23,
    PAS14_PROVOKE = 24,
    PAS14_SA_TERM = 25,
    PAS14_SEARCH_BACK_TERM = 26,
    PAS14_TURN_OVER_ON = 27,
    PAS14_WAIT = 28,
    PAS14_WAIT_ATTACK_COMPLETE = 29,
    PAS14_WAIT_GET_UP = 30,
    PAS14_NORMAL_ATTACK_M_LV = 31,
} Passive14_Op;

/* Action: op id + up to 10 integer arguments (all call sites are literals
 * except the PAS14_NORMAL_ATTACK_M_LV wrapper, which appends M_Lv[wk->wu.id]). */
typedef struct {
    s16 op;
    s32 args[10];
} Passive14_Action;

/* Op wrappers: one per distinct operation, forwarding table args to the real call. */
static void Passive14_OpApproach_Walk(PLW* wk, const s32* a) { Approach_Walk(wk, a[0], a[1]); }
static void Passive14_OpBranch_Wait_Area(PLW* wk, const s32* a) { Branch_Wait_Area(wk, a[0], a[1], a[2], a[3]); }
static void Passive14_OpCheck_SA(PLW* wk, const s32* a) { Check_SA(wk, a[0], a[1]); }
static void Passive14_OpCheck_SA_Full(PLW* wk, const s32* a) { Check_SA_Full(wk, a[0], a[1]); }
static void Passive14_OpCom_Random_Select(PLW* wk, const s32* a) { Com_Random_Select(wk, a[0], a[1], a[2], a[3], a[4], a[5]); }
static void Passive14_OpCommand_Attack(PLW* wk, const s32* a) { Command_Attack(wk, a[0], a[1], a[2], a[3]); }
static void Passive14_OpEM_Term(PLW* wk, const s32* a) { EM_Term(wk, a[0], a[1], a[2], a[3], a[4]); }
static void Passive14_OpETC_Term(PLW* wk, const s32* a) { ETC_Term(wk, a[0], a[1], a[2]); }
static void Passive14_OpForced_Guard(PLW* wk, const s32* a) { Forced_Guard(wk, a[0]); }
static void Passive14_OpHi_Jump_Attack_Term(PLW* wk, const s32* a) { Hi_Jump_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); }
static void Passive14_OpJ_Command_Attack(PLW* wk, const s32* a) { J_Command_Attack(wk, a[0], a[1], a[2], a[3]); }
static void Passive14_OpJump(PLW* wk, const s32* a) { Jump(wk, a[0]); }
static void Passive14_OpJump_Attack_Term(PLW* wk, const s32* a) { Jump_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); }
static void Passive14_OpJump_Command_Attack_Term(PLW* wk, const s32* a) { Jump_Command_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]); }
static void Passive14_OpKeep_Away(PLW* wk, const s32* a) { Keep_Away(wk, a[0], a[1]); }
static void Passive14_OpLever_Attack(PLW* wk, const s32* a) { Lever_Attack(wk, a[0], a[1], a[2]); }
static void Passive14_OpLever_Off(PLW* wk, const s32* a) { Lever_Off(wk); }
static void Passive14_OpLever_On(PLW* wk, const s32* a) { Lever_On(wk, a[0], a[1]); }
static void Passive14_OpLook(PLW* wk, const s32* a) { Look(wk, a[0]); }
static void Passive14_OpNext_Another_Menu(PLW* wk, const s32* a) { Next_Another_Menu(wk, a[0], a[1]); }
static void Passive14_OpNormal_Attack(PLW* wk, const s32* a) { Normal_Attack(wk, a[0], a[1]); }
static void Passive14_OpOnly_Shot(PLW* wk, const s32* a) { Only_Shot(wk, a[0]); }
static void Passive14_OpPierce_On(PLW* wk, const s32* a) { Pierce_On(wk); }
static void Passive14_OpProvoke(PLW* wk, const s32* a) { Provoke(wk, a[0]); }
static void Passive14_OpSA_Term(PLW* wk, const s32* a) { SA_Term(wk, a[0], a[1], a[2], a[3]); }
static void Passive14_OpSearch_Back_Term(PLW* wk, const s32* a) { Search_Back_Term(wk, a[0], a[1], a[2]); }
static void Passive14_OpTurn_Over_On(PLW* wk, const s32* a) { Turn_Over_On(wk); }
static void Passive14_OpWait(PLW* wk, const s32* a) { Wait(wk, a[0]); }
static void Passive14_OpWait_Attack_Complete(PLW* wk, const s32* a) { Wait_Attack_Complete(wk, a[0], a[1]); }
static void Passive14_OpWait_Get_Up(PLW* wk, const s32* a) { Wait_Get_Up(wk, a[0], a[1]); }
/* Verbatim reproduction of the single non-literal call site (pattern 0, cp 0). */
static void Passive14_OpNORMAL_ATTACK_M_LV(PLW* wk, const s32* a) { Normal_Attack(wk, 0xD, M_Lv[wk->wu.id]); }

static void (*const Passive14_OpFns[])(PLW*, const s32*) = {
    [PAS14_APPROACH_WALK] = Passive14_OpApproach_Walk,
    [PAS14_BRANCH_WAIT_AREA] = Passive14_OpBranch_Wait_Area,
    [PAS14_CHECK_SA] = Passive14_OpCheck_SA,
    [PAS14_CHECK_SA_FULL] = Passive14_OpCheck_SA_Full,
    [PAS14_COM_RANDOM_SELECT] = Passive14_OpCom_Random_Select,
    [PAS14_COMMAND_ATTACK] = Passive14_OpCommand_Attack,
    [PAS14_EM_TERM] = Passive14_OpEM_Term,
    [PAS14_ETC_TERM] = Passive14_OpETC_Term,
    [PAS14_FORCED_GUARD] = Passive14_OpForced_Guard,
    [PAS14_HI_JUMP_ATTACK_TERM] = Passive14_OpHi_Jump_Attack_Term,
    [PAS14_J_COMMAND_ATTACK] = Passive14_OpJ_Command_Attack,
    [PAS14_JUMP] = Passive14_OpJump,
    [PAS14_JUMP_ATTACK_TERM] = Passive14_OpJump_Attack_Term,
    [PAS14_JUMP_COMMAND_ATTACK_TERM] = Passive14_OpJump_Command_Attack_Term,
    [PAS14_KEEP_AWAY] = Passive14_OpKeep_Away,
    [PAS14_LEVER_ATTACK] = Passive14_OpLever_Attack,
    [PAS14_LEVER_OFF] = Passive14_OpLever_Off,
    [PAS14_LEVER_ON] = Passive14_OpLever_On,
    [PAS14_LOOK] = Passive14_OpLook,
    [PAS14_NEXT_ANOTHER_MENU] = Passive14_OpNext_Another_Menu,
    [PAS14_NORMAL_ATTACK] = Passive14_OpNormal_Attack,
    [PAS14_ONLY_SHOT] = Passive14_OpOnly_Shot,
    [PAS14_PIERCE_ON] = Passive14_OpPierce_On,
    [PAS14_PROVOKE] = Passive14_OpProvoke,
    [PAS14_SA_TERM] = Passive14_OpSA_Term,
    [PAS14_SEARCH_BACK_TERM] = Passive14_OpSearch_Back_Term,
    [PAS14_TURN_OVER_ON] = Passive14_OpTurn_Over_On,
    [PAS14_WAIT] = Passive14_OpWait,
    [PAS14_WAIT_ATTACK_COMPLETE] = Passive14_OpWait_Attack_Complete,
    [PAS14_WAIT_GET_UP] = Passive14_OpWait_Get_Up,
    [PAS14_NORMAL_ATTACK_M_LV] = Passive14_OpNORMAL_ATTACK_M_LV,
};

/* [pattern][cp] action table, generated 1:1 from the original switches.
 * Only listed (pattern, cp) cases appear; unlisted entries stay
 * zero-initialised = PAS14_NONE -> End_Pattern. */
static const Passive14_Action Passive14_Actions[PASSIVE14_COUNT][PASSIVE14_MAX_CP] = {
    [0] = { /* Passive14_0000 */
        [0] = { PAS14_NORMAL_ATTACK_M_LV, { 0xD, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [1] = { /* Passive14_0001 */
        [0] = { PAS14_LEVER_OFF, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LOOK, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [2] = { /* Passive14_0002 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [3] = { /* Passive14_0003 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FDC, 0, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [4] = { /* Passive14_0004 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FE0, 0, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [5] = { /* Passive14_0005 */
        [0] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_LEVER_ATTACK, { 8, 0, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [6] = { /* Passive14_0006 */
        [0] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_LEVER_ATTACK, { 8, 1, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [7] = { /* Passive14_0007 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xD, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [8] = { /* Passive14_0008 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [9] = { /* Passive14_0009 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [10] = { /* Passive14_0010 */
        [0] = { PAS14_APPROACH_WALK, { 0x3F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [11] = { /* Passive14_0011 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [12] = { /* Passive14_0012 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [13] = { /* Passive14_0013 */
        [0] = { PAS14_EM_TERM, { -1, -0x7F00, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [14] = { /* Passive14_0014 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FC8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [15] = { /* Passive14_0015 */
        [0] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FD0, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [16] = { /* Passive14_0016 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 9, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [8] = { PAS14_SA_TERM, { 0xFFFF, 0xFFFF, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [17] = { /* Passive14_0017 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 4, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [18] = { /* Passive14_0018 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [19] = { /* Passive14_0019 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x42, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [20] = { /* Passive14_0020 */
        [0] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF0, 0, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [21] = { /* Passive14_0021 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7F80, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [22] = { /* Passive14_0022 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FB0, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [23] = { /* Passive14_0023 */
        [0] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -1, 0x30, 0, -1, -1, 0xFFFF } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [24] = { /* Passive14_0024 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [25] = { /* Passive14_0025 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_LEVER_ATTACK, { 8, 0, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [26] = { /* Passive14_0026 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_LEVER_ATTACK, { 8, 1, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [27] = { /* Passive14_0027 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xD, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [28] = { /* Passive14_0028 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 4, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [29] = { /* Passive14_0029 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF0, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [30] = { /* Passive14_0030 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_J_COMMAND_ATTACK, { 0xB, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [31] = { /* Passive14_0031 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [32] = { /* Passive14_0032 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FD0, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [33] = { /* Passive14_0033 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [34] = { /* Passive14_0034 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x3F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [35] = { /* Passive14_0035 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 0xB, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [8] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [9] = { PAS14_SA_TERM, { 0xFFFF, 0xFFFF, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [36] = { /* Passive14_0036 */
        [0] = { PAS14_SA_TERM, { 0xFFFF, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [37] = { /* Passive14_0037 */
        [0] = { PAS14_EM_TERM, { -0x7FA0, -0x7FA0, 6, 6, 0x35, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0xFFFF, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [38] = { /* Passive14_0038 */
        [0] = { PAS14_SA_TERM, { 0xFFFF, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [39] = { /* Passive14_0039 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FB0, 6, 6, 0x35, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0xFFFF, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [40] = { /* Passive14_0040 */
        [0] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -0x7FC0, -0x7FC8, 6, 6, 0x35, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [41] = { /* Passive14_0041 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FD0, 6, 6, 0x35, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [42] = { /* Passive14_0042 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [43] = { /* Passive14_0043 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA0, 0x38, 8, 0x200, 2, -0x7FA0, -1, 0x200, 0, 0 } },
    },
    [44] = { /* Passive14_0044 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA0, 0x38, 8, 0x400, 2, -0x7FA0, -1, 0x400, 0, 0 } },
    },
    [45] = { /* Passive14_0045 */
        [0] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -1, 0x10, 2, -1, -1, 0xFFFF } },
        [2] = { PAS14_SA_TERM, { 0xFFFF, 0xFFFF, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [46] = { /* Passive14_0046 */
        [0] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF0, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [47] = { /* Passive14_0047 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF0, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [48] = { /* Passive14_0048 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7F80, 0x20, 8, 0x400, 1, -0x7F80, -1, 0x400, 0, 0 } },
    },
    [49] = { /* Passive14_0049 */
        [0] = { PAS14_EM_TERM, { -0x7FB0, -0x7FB0, 6, 6, -1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [50] = { /* Passive14_0050 */
        [0] = { PAS14_EM_TERM, { -0x7FC0, -0x7FF0, 6, 1, -1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x100, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [51] = { /* Passive14_0051 */
        [0] = { PAS14_EM_TERM, { -0x7FB0, -0x7FC0, 0, 1, -1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xB, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [52] = { /* Passive14_0052 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xB, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [53] = { /* Passive14_0053 */
        [0] = { PAS14_FORCED_GUARD, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [54] = { /* Passive14_0054 */
        [0] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [55] = { /* Passive14_0055 */
        [0] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [56] = { /* Passive14_0056 */
        [0] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [57] = { /* Passive14_0057 */
        [0] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [58] = { /* Passive14_0058 */
        [0] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [59] = { /* Passive14_0059 */
        [0] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [60] = { /* Passive14_0060 */
        [0] = { PAS14_KEEP_AWAY, { 0xBF, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [61] = { /* Passive14_0061 */
        [0] = { PAS14_KEEP_AWAY, { 0xBF, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [62] = { /* Passive14_0062 */
        [0] = { PAS14_KEEP_AWAY, { 0xBF, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [63] = { /* Passive14_0063 */
        [0] = { PAS14_ETC_TERM, { 4, 6, 0x37, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_PROVOKE, { -1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NEXT_ANOTHER_MENU, { 6, 0x39, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [64] = { /* Passive14_0064 */
        [0] = { PAS14_KEEP_AWAY, { 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [65] = { /* Passive14_0065 */
        [0] = { PAS14_KEEP_AWAY, { 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [66] = { /* Passive14_0066 */
        [0] = { PAS14_KEEP_AWAY, { 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [67] = { /* Passive14_0067 */
        [0] = { PAS14_WAIT_GET_UP, { 3, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [68] = { /* Passive14_0068 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SEARCH_BACK_TERM, { 0xE0, 6, 0x45, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FD0, 0xB, 0x200, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [69] = { /* Passive14_0069 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 0x14, 0xF, 5, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [70] = { /* Passive14_0070 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 0x14, 0xF, 5, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [71] = { /* Passive14_0071 */
        [0] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [72] = { /* Passive14_0072 */
        [0] = { PAS14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [73] = { /* Passive14_0073 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 10, 7, 3, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [74] = { /* Passive14_0074 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 10, 7, 3, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [75] = { /* Passive14_0075 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 10, 7, 3, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [76] = { /* Passive14_0076 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_BRANCH_WAIT_AREA, { 0xF, 10, 5, 1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [77] = { /* Passive14_0077 */
        [0] = { PAS14_WAIT_GET_UP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SEARCH_BACK_TERM, { 0xE0, 6, 0x45, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FE0, 0xB, 0x200, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [78] = { /* Passive14_0078 */
        [0] = { PAS14_ETC_TERM, { 4, 6, 0x37, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_PROVOKE, { -1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NEXT_ANOTHER_MENU, { 6, 0x46, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [79] = { /* Passive14_0079 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [80] = { /* Passive14_0080 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [81] = { /* Passive14_0081 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x300, 6, 0xE3, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [82] = { /* Passive14_0082 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x80, 6, 0xE3, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [83] = { /* Passive14_0083 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x200, 6, 0xE4, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [84] = { /* Passive14_0084 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x100, 6, 0xE4, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [85] = { /* Passive14_0085 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [86] = { /* Passive14_0086 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [87] = { /* Passive14_0087 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xB, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [88] = { /* Passive14_0088 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xB, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [89] = { /* Passive14_0089 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xB, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [90] = { /* Passive14_0090 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [91] = { /* Passive14_0091 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [92] = { /* Passive14_0092 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [93] = { /* Passive14_0093 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [94] = { /* Passive14_0094 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [95] = { /* Passive14_0095 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [96] = { /* Passive14_0096 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 0xC, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [97] = { /* Passive14_0097 */
        [0] = { PAS14_KEEP_AWAY, { 0xBF, 1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x15, 0x1D, 0x1E, 0x1F, 0, 0, 0, 0, 0 } },
    },
    [98] = { /* Passive14_0098 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [99] = { /* Passive14_0099 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [100] = { /* Passive14_0100 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [101] = { /* Passive14_0101 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 10, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [102] = { /* Passive14_0102 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 10, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [103] = { /* Passive14_0103 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 10, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [104] = { /* Passive14_0104 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 10, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [105] = { /* Passive14_0105 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [106] = { /* Passive14_0106 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [107] = { /* Passive14_0107 */
        [0] = { PAS14_WAIT, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [108] = { /* Passive14_0108 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [109] = { /* Passive14_0109 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [110] = { /* Passive14_0110 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [111] = { /* Passive14_0111 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [112] = { /* Passive14_0112 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [113] = { /* Passive14_0113 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x20, 2, -0x7F80, -1, 0x400 } },
    },
    [114] = { /* Passive14_0114 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 9, -1, -1, 0x20, 2, -0x7F80, -1, 0x400 } },
    },
    [115] = { /* Passive14_0115 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 0xA, -1, -1, 0x20, 2, -0x7F80, -1, 0x400 } },
    },
    [116] = { /* Passive14_0116 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x20, 0, -0x7F80, -1, 0x400 } },
    },
    [117] = { /* Passive14_0117 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 9, -1, -1, 0x20, 0, -0x7F80, -1, 0x400 } },
    },
    [118] = { /* Passive14_0118 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 0xA, -1, -1, 0x20, 0, -0x7F80, -1, 0x400 } },
    },
    [119] = { /* Passive14_0119 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x20, 1, -0x7F80, -1, 0x400 } },
    },
    [120] = { /* Passive14_0120 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 9, -1, -1, 0x20, 1, -0x7F80, -1, 0x400 } },
    },
    [121] = { /* Passive14_0121 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 0xA, -1, -1, 0x20, 1, -0x7F80, -1, 0x400 } },
    },
    [122] = { /* Passive14_0122 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x71, 0x71, 0x72, 0x73, 2, 0, 0, 0, 0 } },
    },
    [123] = { /* Passive14_0123 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x74, 0x74, 0x75, 0x76, 2, 0, 0, 0, 0 } },
    },
    [124] = { /* Passive14_0124 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [125] = { /* Passive14_0125 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x57, 0x57, 0x58, 0x59, 2, 0, 0, 0, 0 } },
    },
    [126] = { /* Passive14_0126 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x5A, 0x5B, 0x5C, 0x5D, 2, 0, 0, 0, 0 } },
    },
    [127] = { /* Passive14_0127 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x57, 0x57, 0x58, 0x59, 2, 0, 0, 0, 0 } },
    },
    [128] = { /* Passive14_0128 */
        [0] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x5A, 0x5B, 0x5C, 0x5D, 2, 0, 0, 0, 0 } },
    },
    [129] = { /* Passive14_0129 */
        [0] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LEVER_ATTACK, { 8, 0, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [130] = { /* Passive14_0130 */
        [0] = { PAS14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LEVER_ATTACK, { 8, 1, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [131] = { /* Passive14_0131 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x81, 0x81, 0x82, 0x82, 0, 0, 0, 0, 0 } },
    },
    [132] = { /* Passive14_0132 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [133] = { /* Passive14_0133 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [134] = { /* Passive14_0134 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [135] = { /* Passive14_0135 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [136] = { /* Passive14_0136 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [137] = { /* Passive14_0137 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x21, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [138] = { /* Passive14_0138 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x84, 0x84, 0x85, 0x86, 2, 0, 0, 0, 0 } },
    },
    [139] = { /* Passive14_0139 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x87, 0x87, 0x88, 0x89, 2, 0, 0, 0, 0 } },
    },
    [140] = { /* Passive14_0140 */
        [0] = { PAS14_J_COMMAND_ATTACK, { 9, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [141] = { /* Passive14_0141 */
        [0] = { PAS14_J_COMMAND_ATTACK, { 9, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [142] = { /* Passive14_0142 */
        [0] = { PAS14_J_COMMAND_ATTACK, { 9, 0x20, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [143] = { /* Passive14_0143 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x8C, 0x8C, 0x8D, 0x8E, 2, 0, 0, 0, 0 } },
    },
    [144] = { /* Passive14_0144 */
        [0] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [145] = { /* Passive14_0145 */
        [0] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x90, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0 } },
    },
    [146] = { /* Passive14_0146 */
        [0] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 0xC, 0x2E, 8, -1, -1, 0x34, 0, -1, -1, 0xFFFF } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
    },
    [147] = { /* Passive14_0147 */
        [0] = { PAS14_CHECK_SA_FULL, { 6, 0x76, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_ONLY_SHOT, { 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_ONLY_SHOT, { 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_LEVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_ONLY_SHOT, { 0x100, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [8] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [9] = { PAS14_ONLY_SHOT, { 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [148] = { /* Passive14_0148 */
        [0] = { PAS14_CHECK_SA, { 6, 0x76, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x8014, 10, -1, -1, 0x20, 0, -1, -1, 0xFFFF } },
    },
    [149] = { /* Passive14_0149 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x92, 0x92, 0x93, 0x94, 2, 0, 0, 0, 0 } },
    },
    [150] = { /* Passive14_0150 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x81, 0x82, 0x81, 0x82, 0, 0, 0, 0, 0 } },
    },
    [151] = { /* Passive14_0151 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { 8, 0x49, 0xB, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [152] = { /* Passive14_0152 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 0xB, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [153] = { /* Passive14_0153 */
        [0] = { PAS14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [154] = { /* Passive14_0154 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xD, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [155] = { /* Passive14_0155 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [156] = { /* Passive14_0156 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [157] = { /* Passive14_0157 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [158] = { /* Passive14_0158 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [159] = { /* Passive14_0159 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [160] = { /* Passive14_0160 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [161] = { /* Passive14_0161 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [162] = { /* Passive14_0162 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [163] = { /* Passive14_0163 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [164] = { /* Passive14_0164 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x71, 0x71, 0x72, 0x73, 2, 0, 0, 0, 0 } },
    },
    [165] = { /* Passive14_0165 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x74, 0x74, 0x75, 0x76, 2, 0, 0, 0, 0 } },
    },
    [166] = { /* Passive14_0166 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x84, 0x84, 0x85, 0x86, 2, 0, 0, 0, 0 } },
    },
    [167] = { /* Passive14_0167 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [168] = { /* Passive14_0168 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [169] = { /* Passive14_0169 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [170] = { /* Passive14_0170 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 9, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [171] = { /* Passive14_0171 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [172] = { /* Passive14_0172 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [173] = { /* Passive14_0173 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [174] = { /* Passive14_0174 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [175] = { /* Passive14_0175 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 9, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [176] = { /* Passive14_0176 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [177] = { /* Passive14_0177 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 2, 0x3F, 0x40, 0x41, 0x42, 0, 0, 0, 0, 0 } },
    },
    [178] = { /* Passive14_0178 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [179] = { /* Passive14_0179 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [180] = { /* Passive14_0180 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [181] = { /* Passive14_0181 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 9, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x32, -1, -1, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [182] = { /* Passive14_0182 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [183] = { /* Passive14_0183 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 9, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [184] = { /* Passive14_0184 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x2F, 0xFFFF, 0xFFFF, 0xFFFF, 0, 0, 0, 0, 0, 0 } },
    },
    [185] = { /* Passive14_0185 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xB, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [186] = { /* Passive14_0186 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB2, 0xB3, 0xB4, 0xB6, 0, 0, 0, 0, 0 } },
    },
    [187] = { /* Passive14_0187 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [188] = { /* Passive14_0188 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [189] = { /* Passive14_0189 */
        [0] = { PAS14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [190] = { /* Passive14_0190 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB9, 0xBB, 0xBC, 0xBD, 0, 0, 0, 0, 0 } },
    },
    [191] = { /* Passive14_0191 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 0xB, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x2F, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [192] = { /* Passive14_0192 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 0xB, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 0xB, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [193] = { /* Passive14_0193 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB5, 0xB7, 0xBF, 0xC0, 0, 0, 0, 0, 0 } },
    },
    [194] = { /* Passive14_0194 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB2, 0xB3, 0xB4, 0xB6, 0, 0, 0, 0, 0 } },
    },
    [195] = { /* Passive14_0195 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB9, 0xBB, 0xBC, 0xBD, 0, 0, 0, 0, 0 } },
    },
    [196] = { /* Passive14_0196 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0xB5, 0xB7, 0xBF, 0xC0, 0, 0, 0, 0, 0 } },
    },
    [197] = { /* Passive14_0197 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_APPROACH_WALK, { 0x47, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 0x7C, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [8] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [198] = { /* Passive14_0198 */
        [0] = { PAS14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [199] = { /* Passive14_0199 */
        [0] = { PAS14_WAIT_ATTACK_COMPLETE, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [200] = { /* Passive14_0200 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [201] = { /* Passive14_0201 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [202] = { /* Passive14_0202 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [203] = { /* Passive14_0203 */
        [0] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [204] = { /* Passive14_0204 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [205] = { /* Passive14_0205 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [206] = { /* Passive14_0206 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [207] = { /* Passive14_0207 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [208] = { /* Passive14_0208 */
        [0] = { PAS14_APPROACH_WALK, { 0xB5, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [209] = { /* Passive14_0209 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [210] = { /* Passive14_0210 */
        [0] = { PAS14_APPROACH_WALK, { 0xAD, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [211] = { /* Passive14_0211 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 10, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [212] = { /* Passive14_0212 */
        [0] = { PAS14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 6, 0x71, 0x71, 0x72, 0x73, 2, 0, 0, 0, 0 } },
    },
    [213] = { /* Passive14_0213 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [214] = { /* Passive14_0214 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [215] = { /* Passive14_0215 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [216] = { /* Passive14_0216 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [217] = { /* Passive14_0217 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [218] = { /* Passive14_0218 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [219] = { /* Passive14_0219 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [220] = { /* Passive14_0220 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [221] = { /* Passive14_0221 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x300, 6, 0xE1, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [222] = { /* Passive14_0222 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x80, 6, 0xE1, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [223] = { /* Passive14_0223 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x200, 6, 0xE2, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [224] = { /* Passive14_0224 */
        [0] = { PAS14_SEARCH_BACK_TERM, { 0x100, 6, 0xE2, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [225] = { /* Passive14_0225 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1C, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [226] = { /* Passive14_0226 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1C, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [227] = { /* Passive14_0227 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1C, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [228] = { /* Passive14_0228 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x1C, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [229] = { /* Passive14_0229 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x22, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [230] = { /* Passive14_0230 */
        [0] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_CHECK_SA_FULL, { 6, 0x11, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [231] = { /* Passive14_0231 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_CHECK_SA_FULL, { 6, 0x11, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_SA_TERM, { 0x34, 0x34, 0x34, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_NORMAL_ATTACK, { 0xC, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [6] = { PAS14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [232] = { /* Passive14_0232 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LOOK, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [233] = { /* Passive14_0233 */
        [0] = { PAS14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_LOOK, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [234] = { /* Passive14_0234 */
        [0] = { PAS14_WAIT_ATTACK_COMPLETE, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [235] = { /* Passive14_0235 */
        [0] = { PAS14_EM_TERM, { -0x7F80, -1, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [236] = { /* Passive14_0236 */
        [0] = { PAS14_EM_TERM, { -0x7F68, -1, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -1, -0x7FF8, 4, 6, 0xEB, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { PAS14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { PAS14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [237] = { /* Passive14_0237 */
        [0] = { PAS14_EM_TERM, { -0x7F80, -1, 6, 6, 1, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 8, 0x1E, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [238] = { /* Passive14_0238 */
        [0] = { PAS14_NORMAL_ATTACK, { 9, 0x10, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [239] = { /* Passive14_0239 */
        [0] = { PAS14_JUMP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [240] = { /* Passive14_0240 */
        [0] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COM_RANDOM_SELECT, { 2, 0x84, 0x85, 0x86, 0x87, 0, 0, 0, 0, 0 } },
    },
    [241] = { /* Passive14_0241 */
        [0] = { PAS14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [242] = { /* Passive14_0242 */
        [0] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { PAS14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [243] = { /* Passive14_0243 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 2, 0x26, 0x27, 0x28, 0x29, 0, 0, 0, 0, 0 } },
    },
    [244] = { /* Passive14_0244 */
        [0] = { PAS14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [245] = { /* Passive14_0245 */
        [0] = { PAS14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [246] = { /* Passive14_0246 */
        [0] = { PAS14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [247] = { /* Passive14_0247 */
        [0] = { PAS14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_WAIT_GET_UP, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { PAS14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [4] = { PAS14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [248] = { /* Passive14_0248 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [249] = { /* Passive14_0249 */
        [0] = { PAS14_NORMAL_ATTACK, { 0xC, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_COMMAND_ATTACK, { 0xC, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [250] = { /* Passive14_0250 */
        [0] = { PAS14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [251] = { /* Passive14_0251 */
        [0] = { PAS14_COMMAND_ATTACK, { 8, 0x8019, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_J_COMMAND_ATTACK, { 0xB, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [252] = { /* Passive14_0252 */
        [0] = { PAS14_CHECK_SA_FULL, { 6, 0x7C, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { PAS14_EM_TERM, { -0x7F30, -1, 5, 2, 0, 0, 0, 0, 0, 0 } },
        [2] = { PAS14_COMMAND_ATTACK, { 8, 0x8019, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
};

static void Passive14_Run(PLW* wk, s32 pat) {
    u8 cp = CP_Index[wk->wu.id][0];

    if (cp >= PASSIVE14_MAX_CP) {
        End_Pattern(wk);
        return;
    }

    const Passive14_Action* act = &Passive14_Actions[pat][cp];

    if (act->op != PAS14_NONE) {
        Passive14_OpFns[act->op](wk, act->args);
        return;
    }

    End_Pattern(wk);
}

void Passive14(PLW* wk) {
    Passive14_Run(wk, (s16)Pattern_Index[wk->wu.id]);
}
