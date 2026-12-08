/**
 * @file active14.c
 * COM Active: Akuma/Gouki
 */

#include "sf33rd/Source/Game/com/active/active14.h"
#include "common.h"
#include "sf33rd/Source/Game/com/com_sub.h"
#include "sf33rd/Source/Game/engine/workuser.h"

/* ===================== Lane C: table-driven pattern dispatch =====================
 * The 151 Pattern14_XXXX switch-dispatch functions (near-identical shapes,
 * Code Duplication x150 at baseline) collapse into one data table plus one
 * dispatcher. Behaviour-preserving:
 * - each (pattern, CP_Index) action reproduces the exact call and literal
 *   arguments of the original switch case;
 * - unlisted CP indexes and out-of-range cases still fall to End_Pattern,
 *   matching the original default;
 * - Computer14 keeps its header signature and the same (s16)Pattern_Index
 *   table index expression.
 * The 151 former extern functions and Pattern14_Tbl had zero references
 * outside this translation unit (grep-verified), so their removal is free
 * under the lane API gate's static-promotion clause.
 */

#define PATTERN14_COUNT 151
#define PATTERN14_MAX_CP 11

typedef enum {
    /* P14_NONE: unlisted action -> End_Pattern (matches the original default) */
    P14_NONE = 0,
    P14_APPROACH_WALK = 1,
    P14_BRANCH_UNIT_AREA = 2,
    P14_CHECK_SA_FULL = 3,
    P14_COM_RANDOM_SELECT = 4,
    P14_COMMAND_ATTACK = 5,
    P14_EM_TERM = 6,
    P14_ETC_TERM = 7,
    P14_HI_JUMP_ATTACK_TERM = 8,
    P14_J_COMMAND_ATTACK = 9,
    P14_JUMP_ATTACK_TERM = 10,
    P14_JUMP_COMMAND_ATTACK_TERM = 11,
    P14_KEEP_AWAY = 12,
    P14_LEVER_ATTACK = 13,
    P14_LEVER_OFF = 14,
    P14_LEVER_ON = 15,
    P14_LOOK = 16,
    P14_NORMAL_ATTACK = 17,
    P14_ONLY_SHOT = 18,
    P14_PIERCE_ON = 19,
    P14_SA_TERM = 20,
    P14_SEARCH_BACK_TERM = 21,
    P14_TURN_OVER_ON = 22,
    P14_WAIT = 23,
} Pattern14_Op;

/* Action: op id + up to 10 integer arguments (all call sites are literals). */
typedef struct {
    s16 op;
    s32 args[10];
} Pattern14_Action;

/* Op wrappers: one per distinct operation, forwarding table args to the real call. */
static void Pattern14_OpApproach_Walk(PLW* wk, const s32* a) { Approach_Walk(wk, a[0], a[1]); }
static void Pattern14_OpBranch_Unit_Area(PLW* wk, const s32* a) { Branch_Unit_Area(wk, a[0], a[1], a[2], a[3], a[4]); }
static void Pattern14_OpCheck_SA_Full(PLW* wk, const s32* a) { Check_SA_Full(wk, a[0], a[1]); }
static void Pattern14_OpCom_Random_Select(PLW* wk, const s32* a) { Com_Random_Select(wk, a[0], a[1], a[2], a[3], a[4], a[5]); }
static void Pattern14_OpCommand_Attack(PLW* wk, const s32* a) { Command_Attack(wk, a[0], a[1], a[2], a[3]); }
static void Pattern14_OpEM_Term(PLW* wk, const s32* a) { EM_Term(wk, a[0], a[1], a[2], a[3], a[4]); }
static void Pattern14_OpETC_Term(PLW* wk, const s32* a) { ETC_Term(wk, a[0], a[1], a[2]); }
static void Pattern14_OpHi_Jump_Attack_Term(PLW* wk, const s32* a) { Hi_Jump_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); }
static void Pattern14_OpJ_Command_Attack(PLW* wk, const s32* a) { J_Command_Attack(wk, a[0], a[1], a[2], a[3]); }
static void Pattern14_OpJump_Attack_Term(PLW* wk, const s32* a) { Jump_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); }
static void Pattern14_OpJump_Command_Attack_Term(PLW* wk, const s32* a) { Jump_Command_Attack_Term(wk, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]); }
static void Pattern14_OpKeep_Away(PLW* wk, const s32* a) { Keep_Away(wk, a[0], a[1]); }
static void Pattern14_OpLever_Attack(PLW* wk, const s32* a) { Lever_Attack(wk, a[0], a[1], a[2]); }
static void Pattern14_OpLever_Off(PLW* wk, const s32* a) { Lever_Off(wk); }
static void Pattern14_OpLever_On(PLW* wk, const s32* a) { Lever_On(wk, a[0], a[1]); }
static void Pattern14_OpLook(PLW* wk, const s32* a) { Look(wk, a[0]); }
static void Pattern14_OpNormal_Attack(PLW* wk, const s32* a) { Normal_Attack(wk, a[0], a[1]); }
static void Pattern14_OpOnly_Shot(PLW* wk, const s32* a) { Only_Shot(wk, a[0]); }
static void Pattern14_OpPierce_On(PLW* wk, const s32* a) { Pierce_On(wk); }
static void Pattern14_OpSA_Term(PLW* wk, const s32* a) { SA_Term(wk, a[0], a[1], a[2], a[3]); }
static void Pattern14_OpSearch_Back_Term(PLW* wk, const s32* a) { Search_Back_Term(wk, a[0], a[1], a[2]); }
static void Pattern14_OpTurn_Over_On(PLW* wk, const s32* a) { Turn_Over_On(wk); }
static void Pattern14_OpWait(PLW* wk, const s32* a) { Wait(wk, a[0]); }

static void (*const Pattern14_OpFns[])(PLW*, const s32*) = {
    [P14_APPROACH_WALK] = Pattern14_OpApproach_Walk,
    [P14_BRANCH_UNIT_AREA] = Pattern14_OpBranch_Unit_Area,
    [P14_CHECK_SA_FULL] = Pattern14_OpCheck_SA_Full,
    [P14_COM_RANDOM_SELECT] = Pattern14_OpCom_Random_Select,
    [P14_COMMAND_ATTACK] = Pattern14_OpCommand_Attack,
    [P14_EM_TERM] = Pattern14_OpEM_Term,
    [P14_ETC_TERM] = Pattern14_OpETC_Term,
    [P14_HI_JUMP_ATTACK_TERM] = Pattern14_OpHi_Jump_Attack_Term,
    [P14_J_COMMAND_ATTACK] = Pattern14_OpJ_Command_Attack,
    [P14_JUMP_ATTACK_TERM] = Pattern14_OpJump_Attack_Term,
    [P14_JUMP_COMMAND_ATTACK_TERM] = Pattern14_OpJump_Command_Attack_Term,
    [P14_KEEP_AWAY] = Pattern14_OpKeep_Away,
    [P14_LEVER_ATTACK] = Pattern14_OpLever_Attack,
    [P14_LEVER_OFF] = Pattern14_OpLever_Off,
    [P14_LEVER_ON] = Pattern14_OpLever_On,
    [P14_LOOK] = Pattern14_OpLook,
    [P14_NORMAL_ATTACK] = Pattern14_OpNormal_Attack,
    [P14_ONLY_SHOT] = Pattern14_OpOnly_Shot,
    [P14_PIERCE_ON] = Pattern14_OpPierce_On,
    [P14_SA_TERM] = Pattern14_OpSA_Term,
    [P14_SEARCH_BACK_TERM] = Pattern14_OpSearch_Back_Term,
    [P14_TURN_OVER_ON] = Pattern14_OpTurn_Over_On,
    [P14_WAIT] = Pattern14_OpWait,
};

/* [pattern][cp] action table, generated 1:1 from the original switches.
 * Only listed (pattern, cp) cases appear; unlisted entries stay
 * zero-initialised = P14_NONE -> End_Pattern. */
static const Pattern14_Action Pattern14_Actions[PATTERN14_COUNT][PATTERN14_MAX_CP] = {
    [0] = { /* Pattern14_0000 */
        [0] = { P14_LEVER_OFF, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_LOOK, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [1] = { /* Pattern14_0001 */
        [0] = { P14_WAIT, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [2] = { /* Pattern14_0002 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [3] = { /* Pattern14_0003 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [4] = { /* Pattern14_0004 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [5] = { /* Pattern14_0005 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x100, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [6] = { /* Pattern14_0006 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [7] = { /* Pattern14_0007 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [8] = { /* Pattern14_0008 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x12, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [9] = { /* Pattern14_0009 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x22, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [10] = { /* Pattern14_0010 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x42, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [11] = { /* Pattern14_0011 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [12] = { /* Pattern14_0012 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [13] = { /* Pattern14_0013 */
        [0] = { P14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [14] = { /* Pattern14_0014 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1F, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [15] = { /* Pattern14_0015 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1F, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [16] = { /* Pattern14_0016 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [17] = { /* Pattern14_0017 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1F, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [18] = { /* Pattern14_0018 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [19] = { /* Pattern14_0019 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [20] = { /* Pattern14_0020 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [21] = { /* Pattern14_0021 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [22] = { /* Pattern14_0022 */
        [0] = { P14_J_COMMAND_ATTACK, { 9, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [23] = { /* Pattern14_0023 */
        [0] = { P14_J_COMMAND_ATTACK, { 9, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [24] = { /* Pattern14_0024 */
        [0] = { P14_KEEP_AWAY, { 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [25] = { /* Pattern14_0025 */
        [0] = { P14_KEEP_AWAY, { 0xBF, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [26] = { /* Pattern14_0026 */
        [0] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_APPROACH_WALK, { 0xbf, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x30, 0, -0x7F80, -1, 0x400 } },
        [3] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 0xb, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_WAIT, { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_SA_TERM, { 0x2f, 0xffff, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [27] = { /* Pattern14_0027 */
        [0] = { P14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [28] = { /* Pattern14_0028 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x30, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_LEVER_ATTACK, { 8, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [29] = { /* Pattern14_0029 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 0xC, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [30] = { /* Pattern14_0030 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { 0x8058, 0x8038, 0xb, 0x400, 0, 0x8080, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [31] = { /* Pattern14_0031 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 0xB, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 0xC, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [32] = { /* Pattern14_0032 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { 0x8058, 0x8038, 0xb, 0x400, 0, 0x8080, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [33] = { /* Pattern14_0033 */
        [0] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2e, 8, -1, -1, 0x30, 0, -0x7F80, -1, 0x400 } },
        [3] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [34] = { /* Pattern14_0034 */
        [0] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_COMMAND_ATTACK_TERM, { 0xB, 0x2F, 0xA, -1, -1, 0x30, 0, -1, -1, -1 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [35] = { /* Pattern14_0035 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 8, 0x202, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 8, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [36] = { /* Pattern14_0036 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 8, 0x202, 0, 0x8080, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [37] = { /* Pattern14_0037 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 8, 0x202, 0, 0x8080, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 0xb, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [38] = { /* Pattern14_0038 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [39] = { /* Pattern14_0039 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [40] = { /* Pattern14_0040 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [41] = { /* Pattern14_0041 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 0xB, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [42] = { /* Pattern14_0042 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COMMAND_ATTACK, { 0xC, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_SA_TERM, { 0x2F, 0x30, 0x31, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [43] = { /* Pattern14_0043 */
        [0] = { P14_ETC_TERM, { 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 0xB, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COMMAND_ATTACK, { 8, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [44] = { /* Pattern14_0044 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0x71, 0x71, 0x72, 0x73, 2, 0, 0, 0, 0 } },
    },
    [45] = { /* Pattern14_0045 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0x74, 0x74, 0x75, 0x76, 2, 0, 0, 0, 0 } },
    },
    [46] = { /* Pattern14_0046 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [47] = { /* Pattern14_0047 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x8014, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [48] = { /* Pattern14_0048 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x8015, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [49] = { /* Pattern14_0049 */
        [0] = { P14_J_COMMAND_ATTACK, { 8, 0x8016, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [50] = { /* Pattern14_0050 */
        [0] = { P14_BRANCH_UNIT_AREA, { 2, 0x37, 0x37, 0x36, 0x35, 0, 0, 0, 0, 0 } },
    },
    [51] = { /* Pattern14_0051 */
        [0] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x8016, 0xA, -1, -0x7FB0, -0x7FC0, 0, -1, -1, -1 } },
    },
    [52] = { /* Pattern14_0052 */
        [0] = { P14_CHECK_SA_FULL, { 6, 0x7c, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_EM_TERM, { 0x80d0, -1, 5, 2, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_ONLY_SHOT, { 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_ONLY_SHOT, { 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_LEVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [8] = { P14_ONLY_SHOT, { 0x100, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [9] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [10] = { P14_ONLY_SHOT, { 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [53] = { /* Pattern14_0053 */
        [0] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x8014, 8, -1, -1, 0x20, 0, -1, -1, -1 } },
    },
    [54] = { /* Pattern14_0054 */
        [0] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x8014, 8, -1, -1, 0x20, 2, -1, -1, -1 } },
    },
    [55] = { /* Pattern14_0055 */
        [0] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x8014, 8, -1, -1, 0x20, 1, -1, -1, -1 } },
    },
    [56] = { /* Pattern14_0056 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 6, 0x74, 0x74, 0x75, 0x76, 2, 0, 0, 0, 0 } },
    },
    [57] = { /* Pattern14_0057 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 6, 0x84, 0x84, 0x85, 0x86, 2, 0, 0, 0, 0 } },
    },
    [58] = { /* Pattern14_0058 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 0xC, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_COMMAND_ATTACK, { 0xC, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [59] = { /* Pattern14_0059 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { 0x8058, 0x8038, 9, 0x400, 0, 0x8080, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [60] = { /* Pattern14_0060 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_SA_TERM, { 0x32, 0xFFFF, 0xFFFF, 0xBF, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [61] = { /* Pattern14_0061 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_HI_JUMP_ATTACK_TERM, { -1, 0x61, 9, 0x202, 0, 0x8080, -1, 0x400, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_SA_TERM, { 0x32, 0xffff, 0xffff, 0xbf, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [62] = { /* Pattern14_0062 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -0x7FA8, -0x7FC8, 9, 0x400, 0, -0x7F80, -1, 0x400, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [63] = { /* Pattern14_0063 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2e, 8, -1, -1, 0x34, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [64] = { /* Pattern14_0064 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x34, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_LEVER_ATTACK, { 9, 0, 0x20, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_COMMAND_ATTACK, { 0xc, 0x1f, 10, -1, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_WAIT, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [8] = { P14_SA_TERM, { 0x2f, 0x30, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
    },
    [65] = { /* Pattern14_0065 */
        [0] = { P14_APPROACH_WALK, { 0xbf, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2e, 8, -1, -1, 0x34, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_SA_TERM, { 0x32, -1, -1, 0xbf, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [66] = { /* Pattern14_0066 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2E, 8, -1, -1, 0x34, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 6, 0x77, 0x77, 0x78, 0x79, 2, 0, 0, 0, 0 } },
    },
    [67] = { /* Pattern14_0067 */
        [0] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_COMMAND_ATTACK_TERM, { 0xB, 0x2F, 0xA, -1, -1, 0x40, 0, -1, -1, -1 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [68] = { /* Pattern14_0068 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [69] = { /* Pattern14_0069 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 6, 0xB2, 0xB3, 0xB4, 0xB6, 0, 0, 0, 0, 0 } },
    },
    [70] = { /* Pattern14_0070 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 6, 0xB9, 0xBB, 0xBC, 0xBD, 0, 0, 0, 0, 0 } },
    },
    [71] = { /* Pattern14_0071 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 6, 0xB5, 0xB7, 0xBF, 0xC0, 0, 0, 0, 0, 0 } },
    },
    [72] = { /* Pattern14_0072 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0xB2, 0xB3, 0xB4, 0xB6, 0, 0, 0, 0, 0 } },
    },
    [73] = { /* Pattern14_0073 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0xB9, 0xBB, 0xBC, 0xBD, 0, 0, 0, 0, 0 } },
    },
    [74] = { /* Pattern14_0074 */
        [0] = { P14_COM_RANDOM_SELECT, { 6, 0xB5, 0xB7, 0xBF, 0xC0, 0, 0, 0, 0, 0 } },
    },
    [75] = { /* Pattern14_0075 */
        [0] = { P14_APPROACH_WALK, { 0x7F, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [76] = { /* Pattern14_0076 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
    },
    [77] = { /* Pattern14_0077 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x12, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [78] = { /* Pattern14_0078 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_COMMAND_ATTACK, { 8, 0x1F, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [79] = { /* Pattern14_0079 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [80] = { /* Pattern14_0080 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [81] = { /* Pattern14_0081 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [82] = { /* Pattern14_0082 */
        [0] = { P14_NORMAL_ATTACK, { 0xD, 0x20, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [83] = { /* Pattern14_0083 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [84] = { /* Pattern14_0084 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [85] = { /* Pattern14_0085 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 8, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [86] = { /* Pattern14_0086 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x12, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [87] = { /* Pattern14_0087 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x220, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_LEVER_ON, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_WAIT, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [88] = { /* Pattern14_0088 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_LEVER_ATTACK, { 8, 0, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [89] = { /* Pattern14_0089 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x100, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7F, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_LEVER_ATTACK, { 8, 1, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [90] = { /* Pattern14_0090 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x100, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7f, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_LEVER_ATTACK, { 8, 0, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [91] = { /* Pattern14_0091 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x100, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_NORMAL_ATTACK, { 9, 0x102, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x7f, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_APPROACH_WALK, { 0x10, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [7] = { P14_LEVER_ATTACK, { 8, 1, 0x110, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [92] = { /* Pattern14_0092 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [93] = { /* Pattern14_0093 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [94] = { /* Pattern14_0094 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [95] = { /* Pattern14_0095 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [96] = { /* Pattern14_0096 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [97] = { /* Pattern14_0097 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [98] = { /* Pattern14_0098 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [99] = { /* Pattern14_0099 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [100] = { /* Pattern14_0100 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 0xA, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [101] = { /* Pattern14_0101 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 0xA, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [102] = { /* Pattern14_0102 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 0xA, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [103] = { /* Pattern14_0103 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_COMMAND_ATTACK_TERM, { 8, 0x2F, 0xA, -1, -0x7F60, 0x50, 0, -0x7F80, -1, 0x400 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [104] = { /* Pattern14_0104 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [105] = { /* Pattern14_0105 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [106] = { /* Pattern14_0106 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [107] = { /* Pattern14_0107 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [108] = { /* Pattern14_0108 */
        [0] = { P14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [109] = { /* Pattern14_0109 */
        [0] = { P14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [110] = { /* Pattern14_0110 */
        [0] = { P14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [111] = { /* Pattern14_0111 */
        [0] = { P14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [112] = { /* Pattern14_0112 */
        [0] = { P14_COMMAND_ATTACK, { 8, 1, -1, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [113] = { /* Pattern14_0113 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x22, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [114] = { /* Pattern14_0114 */
        [0] = { P14_SEARCH_BACK_TERM, { 0x300, 2, 0x76, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COMMAND_ATTACK, { 8, 0x1D, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [115] = { /* Pattern14_0115 */
        [0] = { P14_SEARCH_BACK_TERM, { 0x80, 2, 0x76, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COMMAND_ATTACK, { 8, 0x1D, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [116] = { /* Pattern14_0116 */
        [0] = { P14_SEARCH_BACK_TERM, { 0x200, 2, 0x77, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [117] = { /* Pattern14_0117 */
        [0] = { P14_SEARCH_BACK_TERM, { 0x100, 2, 0x77, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COMMAND_ATTACK, { 8, 0x1D, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [4] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [118] = { /* Pattern14_0118 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1C, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [119] = { /* Pattern14_0119 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x1C, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_SA_TERM, { 0x34, 0x34, 0x34, 0x47, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_EM_TERM, { -0x7FB0, -1, 5, 6, 1, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 8, 0x1E, 8, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [120] = { /* Pattern14_0120 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_LOOK, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [121] = { /* Pattern14_0121 */
        [0] = { P14_APPROACH_WALK, { 0x72, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [122] = { /* Pattern14_0122 */
        [0] = { P14_APPROACH_WALK, { 0x72, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [123] = { /* Pattern14_0123 */
        [0] = { P14_APPROACH_WALK, { 0x72, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [124] = { /* Pattern14_0124 */
        [0] = { P14_APPROACH_WALK, { 0x72, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [125] = { /* Pattern14_0125 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x21, 0x3F, 0x40, 0x41, 0, 0, 0, 0, 0 } },
    },
    [126] = { /* Pattern14_0126 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x23, 0x24, 0x25, 0x3D, 0, 0, 0, 0, 0 } },
    },
    [127] = { /* Pattern14_0127 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x22, 0x43, 0x3C, 0x3E, 0, 0, 0, 0, 0 } },
    },
    [128] = { /* Pattern14_0128 */
        [0] = { P14_APPROACH_WALK, { 0xBF, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_LOOK, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [129] = { /* Pattern14_0129 */
        [0] = { P14_APPROACH_WALK, { 0x72, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_LOOK, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [130] = { /* Pattern14_0130 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x71, 0x72, 0x71, 0x72, 0, 0, 0, 0, 0 } },
    },
    [131] = { /* Pattern14_0131 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x1A, 0x1C, 0x1D, 0x1E, 0, 0, 0, 0, 0 } },
    },
    [132] = { /* Pattern14_0132 */
        [0] = { P14_APPROACH_WALK, { 0x78, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [133] = { /* Pattern14_0133 */
        [0] = { P14_APPROACH_WALK, { 0x86, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x402, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [134] = { /* Pattern14_0134 */
        [0] = { P14_APPROACH_WALK, { 0x77, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [135] = { /* Pattern14_0135 */
        [0] = { P14_APPROACH_WALK, { 0x84, 2, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 8, 0x400, 0, 0, 0, 0, 0, 0, 0, 0 } },
    },
    [136] = { /* Pattern14_0136 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x84, 0x85, 0x86, 0x87, 0, 0, 0, 0, 0 } },
    },
    [137] = { /* Pattern14_0137 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 0xb, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x2f, -1, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [138] = { /* Pattern14_0138 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 0xb, 0x20, 8, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_SA_TERM, { 0x2f, -1, 0x31, 0x7f, 0, 0, 0, 0, 0, 0 } },
        [6] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 10, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [139] = { /* Pattern14_0139 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 0xc, 0x202, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 0xb, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [140] = { /* Pattern14_0140 */
        [0] = { P14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_NORMAL_ATTACK, { 9, 0x200, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_PIERCE_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [3] = { P14_J_COMMAND_ATTACK, { 0xb, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
        [4] = { P14_WAIT, { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [5] = { P14_J_COMMAND_ATTACK, { 8, 0x1e, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [141] = { /* Pattern14_0141 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [142] = { /* Pattern14_0142 */
        [0] = { P14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [143] = { /* Pattern14_0143 */
        [0] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [2] = { P14_COM_RANDOM_SELECT, { 2, 0x89, 0x8A, 0x8B, 0x8C, 0, 0, 0, 0, 0 } },
    },
    [144] = { /* Pattern14_0144 */
        [0] = { P14_COM_RANDOM_SELECT, { 2, 0x26, 0x27, 0x28, 0x29, 0, 0, 0, 0, 0 } },
    },
    [145] = { /* Pattern14_0145 */
        [0] = { P14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x4C, 0x4D, 0x4E, 0x4F, 0, 0, 0, 0, 0 } },
    },
    [146] = { /* Pattern14_0146 */
        [0] = { P14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x50, 0x51, 0x52, 0x53, 0, 0, 0, 0, 0 } },
    },
    [147] = { /* Pattern14_0147 */
        [0] = { P14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x54, 0x55, 0x56, 0x57, 0, 0, 0, 0, 0 } },
    },
    [148] = { /* Pattern14_0148 */
        [0] = { P14_APPROACH_WALK, { 0x57, 3, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_TURN_OVER_ON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_JUMP_ATTACK_TERM, { -1, 0x49, 9, 0x202, 0, -0x7F80, -1, 0x40, 0, 0 } },
        [3] = { P14_COM_RANDOM_SELECT, { 2, 0x58, 0x59, 0x5A, 0x5B, 0, 0, 0, 0, 0 } },
    },
    [149] = { /* Pattern14_0149 */
        [0] = { P14_COMMAND_ATTACK, { 8, 0x8019, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_J_COMMAND_ATTACK, { 0xB, 0x20, 9, -1, 0, 0, 0, 0, 0, 0 } },
    },
    [150] = { /* Pattern14_0150 */
        [0] = { P14_CHECK_SA_FULL, { 6, 0x7C, 0, 0, 0, 0, 0, 0, 0, 0 } },
        [1] = { P14_EM_TERM, { -0x7F30, -1, 5, 2, 0, 0, 0, 0, 0, 0 } },
        [2] = { P14_COMMAND_ATTACK, { 8, 0x8019, 0xA, -1, 0, 0, 0, 0, 0, 0 } },
    },
};

static void Pattern14_Run(PLW* wk, s32 pat) {
    u8 cp = CP_Index[wk->wu.id][0];

    if (cp >= PATTERN14_MAX_CP) {
        End_Pattern(wk);
        return;
    }

    const Pattern14_Action* act = &Pattern14_Actions[pat][cp];

    if (act->op != P14_NONE) {
        Pattern14_OpFns[act->op](wk, act->args);
        return;
    }

    End_Pattern(wk);
}

void Computer14(PLW* wk) {
    Pattern14_Run(wk, (s16)Pattern_Index[wk->wu.id]);
}
