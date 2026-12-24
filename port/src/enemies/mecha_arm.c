#include "helpers.h"

#define ARM_PIECES 0x36u
#define ARM_LAST_PIECE 0x37u
#define ARM_CAN_DROP 0x39u
#define ARM_PULL (WRAM_BOSS_VARS + 16u)
#define ARM_PULL_HIGH (WRAM_BOSS_VARS + 18u)
#define ARM_PHASE (WRAM_BOSS_VARS + 19u)
#define ARM_HOME_X (WRAM_BOSS_VARS + 21u)
#define ARM_WAIT (WRAM_BOSS_VARS + 25u)
#define ARM_TARGET (WRAM_BOSS_VARS + 26u)
#define ARM_LINKS 6u
#define LINK_REACH 0x2000u

static void follow(Game *g, uint16_t target) {
    uint16_t pull = (uint16_t)((uint16_t)(target - obj16(g, OBJ_X)) << 3);
    uint16_t reach = LINK_REACH;
    if (!(pull & 0x8000u)) {
        if (pull >= 0x0300u) {
            pull = 0x0300u;
        }
    } else if (pull < 0xFD00u) {
        pull = 0xFD00u;
    }
    set_ram16(g, ARM_PULL, pull);
    for (uint32_t link = 0u; link < ARM_LINKS; link++) {
        reach = (uint16_t)(reach - ram16(g, ARM_PULL));
        set_ram16(g, WRAM_BOSS_VARS + link * 2u, reach);
    }
}

ROUTINE(update_mecha_arm) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mecha_arm_start(g); break;
    case 2u: mecha_arm_run(g); break;
    case 4u: mecha_arm_destroyed(g); break;
    default: break;
    }
}

ROUTINE(mecha_arm_start) {
    init_object(g);
    set_ram16(g, 0x0000u, obj8(g, OBJ_PARAM) != 0u ? 0xFFB0u : 0x0050u);
    set_ram16(g, ARM_HOME_X, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0000u)));
    set_obj16(g, ARM_LAST_PIECE, g->dp);
    set_ram16(g, ARM_PULL, 0u);
    set_ram16(g, ARM_PULL_HIGH, 0u);
    set_ram8(g, ARM_WAIT, 0u);
    set_obj8(g, ARM_CAN_DROP, 2u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, ARM_PIECES, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, ARM_PHASE, 0u);
}

ROUTINE(mecha_arm_run) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (obj8(g, OBJ_Y_SPEED + 1u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (ram8(g, ARM_WAIT) != 0u) {
        add_ram8(g, ARM_WAIT, -1);
        return;
    }
    g->x = ram8(g, ARM_PHASE);
    switch (g->x) {
    case 0u: mecha_arm_build_chain(g); break;
    case 2u: mecha_arm_hang(g); break;
    case 4u: mecha_arm_reach(g); break;
    case 6u: mecha_arm_carry(g); break;
    default: break;
    }
}

ROUTINE(mecha_arm_nothing) {
    (void)g;
}

static void add_piece(Game *g) {
    uint16_t piece = g->x;
    uint8_t number;
    set_ram8(g, piece + OBJ_ACTIVE, 1u);
    set_ram8(g, piece + OBJ_TYPE, 4u);
    set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, piece + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, piece + OBJ_STATE, 0u);
    set_ram8(g, piece + OBJ_SUB_STATE, 0u);
    set_ram8(g, piece + OBJ_STEP, 0u);
    set_ram16(g, piece + OBJ_X_SPEED, obj8(g, ARM_PIECES) == 0u ? g->dp : obj16(g, ARM_LAST_PIECE));
    set_obj16(g, ARM_LAST_PIECE, piece);
    set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    number = (uint8_t)(obj8(g, ARM_PIECES) + 1u);
    set_obj8(g, ARM_PIECES, number);
    set_ram8(g, piece + OBJ_Y_SPEED, (uint8_t)(number << 1));
    set_ram8(g, piece + OBJ_PARAM, number & 0x7Fu);
}

static void add_claw(Game *g) {
    uint16_t claw;
    find_enemy_slot(g);
    claw = g->x;
    set_ram16(g, claw + 0x33u, obj16(g, ARM_LAST_PIECE));
    set_ram16(g, claw + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, claw + OBJ_Y, obj16(g, OBJ_Y));
    set_ram8(g, claw + OBJ_TYPE, 7u);
    set_ram8(g, claw + OBJ_PARAM, 0u);
    set_ram8(g, claw + OBJ_ACTIVE, 1u);
    set_ram8(g, claw + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, claw + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, claw + 0x1Du, 0u);
    set_ram8(g, claw + OBJ_STATE, 0u);
    set_ram8(g, claw + OBJ_SUB_STATE, 0u);
    set_ram8(g, claw + OBJ_STEP, 0u);
}

ROUTINE(mecha_arm_build_chain) {
    for (;;) {
        set_obj8(g, OBJ_TYPE, 4u);
        list_same_effects(g);
        set_obj8(g, OBJ_TYPE, 5u);
        if ((uint8_t)g->y == 0x0Au) {
            break;
        }
        find_effect_slot(g);
        if (!g->z) {
            g->x &= 0xFFu;
            return;
        }
        add_piece(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_TYPE, 7u);
    list_same_enemies(g);
    set_obj8(g, OBJ_TYPE, 5u);
    if ((uint8_t)g->y == 0u) {
        add_claw(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, ARM_PHASE, 2u);
}

ROUTINE(mecha_arm_hang) {
    follow(g, obj16(g, OBJ_X));
}

ROUTINE(mecha_arm_reach) {
    follow(g, mem16(g, 0x060000u + ram16(g, ARM_TARGET) + OBJ_X));
}

ROUTINE(mecha_arm_carry) {
    follow(g, ram16(g, ARM_HOME_X));
}

ROUTINE(mecha_arm_destroyed) {
    uint8_t drop = obj8(g, OBJ_Y_SPEED + 1u);
    if (!(drop & 0x80u)) {
        set_a8(g, drop);
        drop_random_item(g);
    }
    remove_and_respawn(g);
}
