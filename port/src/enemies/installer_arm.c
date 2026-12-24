#include "helpers.h"

#define ARM_OWNER 0x33u
#define ARM_HOME_X 0x35u
#define ARM_DETACHED 0x37u
#define ARM_BROKEN_TIME 0x38u
#define ARM_ATTR 0x39u
#define ARM_PIECES_GONE 0x3Au
#define ARM_EXTENDED 0x3Bu
#define ARM_BLOCKS_LEFT 0x3Cu
#define ARM_TARGET_X 0x3Du
#define OWNER_ARRIVALS 0x3Eu
#define BLOCK_SPRITE_SET 2u
#define WALL_TERRAIN 0x3Bu

static uint8_t owner8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + obj16(g, ARM_OWNER) + field);
}

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
}

ROUTINE(update_installer_arm) {
    set_obj8(g, OBJ_ATTR, obj8(g, ARM_ATTR));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: installer_arm_start(g); break;
    case 0x02u: installer_arm_extend(g); break;
    case 0x04u: installer_arm_grip(g); break;
    case 0x06u: installer_arm_carry(g); break;
    case 0x08u: installer_arm_let_go(g); break;
    case 0x0Au: installer_arm_lost(g); break;
    case 0x0Cu: installer_arm_end(g); break;
    default: break;
    }
    if (obj8(g, OBJ_ACTIVE) == 0u || obj8(g, OBJ_STATE) == 0x0Cu) {
        return;
    }
    bool broken = obj8(g, ARM_BROKEN_TIME) != 0u;
    if (!broken) {
        set_obj8(g, ARM_ATTR, obj8(g, OBJ_ATTR));
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (owner8(g, OBJ_ATTR) & 0x0Eu)));
        broken = owner8(g, 0u) == 0u || owner8(g, OBJ_STATE) >= 0x0Au;
    }
    if (broken) {
        add_obj8(g, ARM_BROKEN_TIME, 1);
        set_state(g, 0x0Au);
        if ((obj8(g, ARM_BROKEN_TIME) & 0x03u) == 0u) {
            if (obj8(g, ARM_PIECES_GONE) == obj8(g, OBJ_STEP)) {
                set_obj8(g, ARM_BROKEN_TIME, (uint8_t)(obj8(g, ARM_BROKEN_TIME) | 0x80u));
                spawn_explosion(g);
                g->y = 7u;
                spawn_debris(g);
                set_state(g, 0x0Cu);
            }
            add_obj8(g, ARM_PIECES_GONE, 1);
        }
    } else if (obj8(g, OBJ_ACTIVE) == 0u) {
        return;
    }
    uint8_t owner = owner8(g, OBJ_STATE);
    if (owner == 6u || owner == 0x0Au) {
        draw_on_screen(g);
    }
}

ROUTINE(installer_arm_start) {
    uint16_t arm;
    uint32_t sum;
    uint16_t entry;
    init_object(g);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, ARM_DETACHED, 0u);
    set_obj8(g, ARM_BROKEN_TIME, 0u);
    set_obj8(g, ARM_PIECES_GONE, 0u);
    arm = obj16(g, ARM_OWNER);
    sum = (uint32_t)(uint16_t)(mem16(g, 0x060000u + arm + OBJ_PARAM) << 2) + obj16(g, OBJ_PARAM);
    entry = (uint16_t)(sum & 0x00FFu);
    set_obj16(g, ARM_TARGET_X, (uint16_t)(rom16(g, INSTALLER_ARM_START_DATA + entry) + mem16(g, 0x060000u + arm + OBJ_X) + (sum >> 16)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)INSTALLER_ARM_START_HITBOX);
    g->x = obj8(g, OBJ_PARAM);
    g->y = entry & 0xFFu;
    set_obj16(g, OBJ_X_SPEED, rom16(g, INSTALLER_ARM_START_X_SPEED + g->x));
    if (g->x != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    }
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, BLOCK_SPRITE_SET);
    start_anim(g, 5u);
    set_obj16(g, ARM_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_PROBE_X, 0u);
    set_obj16(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_SUB_STATE, 3u);
    set_obj8(g, OBJ_STEP, 0u);
    installer_arm_extend(g);
}

static void reach_wall(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_state(g, 4u);
    start_anim(g, 6u);
    set_obj8(g, ARM_EXTENDED, (uint8_t)(obj8(g, OBJ_SUB_STATE) + 1u));
    set_obj8(g, OBJ_SUB_STATE, 0x28u);
    step_anim(g);
}

static void add_link(Game *g) {
    uint16_t link = g->x;
    add_obj8(g, OBJ_STEP, 1);
    add_ram8(g, link + OBJ_ACTIVE, 1);
    set_ram8(g, link + OBJ_TYPE, 7u);
    set_ram8(g, link + OBJ_PARAM, obj8(g, OBJ_PARAM));
    set_ram8(g, link + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, link + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, link + OBJ_STEP, obj8(g, OBJ_STEP));
    set_ram16(g, link + OBJ_Y_ACCEL, g->dp);
    set_ram16(g, link + OBJ_X_SUB, 0u);
    g->y = obj8(g, OBJ_PARAM);
    set_ram16(g, link + OBJ_X, (uint16_t)(rom16(g, INSTALLER_ARM_EXTEND_DATA + g->y) + obj16(g, OBJ_X)));
    set_ram16(g, link + OBJ_Y_SUB, 0u);
    set_ram16(g, link + OBJ_Y, obj16(g, OBJ_Y));
    set_ram16(g, link + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
    set_ram16(g, link + OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED));
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(installer_arm_extend) {
    probe_terrain_long(g);
    if ((uint8_t)g->a == WALL_TERRAIN) {
        reach_wall(g);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    add_obj8(g, OBJ_SUB_STATE, 1);
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        find_effect_slot(g);
        if (!g->z) {
            add_obj8(g, ARM_DETACHED, 1);
            reach_wall(g);
            return;
        }
        add_link(g);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(installer_arm_grip) {
    uint8_t arrived = owner8(g, OWNER_ARRIVALS);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (arrived != 0u) {
        add_obj8(g, OBJ_SUB_STATE, -1);
        if (obj8(g, OBJ_SUB_STATE) == 0u) {
            set_state(g, 6u);
            start_anim(g, 7u);
            g->x = obj8(g, OBJ_PARAM);
            set_obj8(g, OBJ_X_SPEED, rom8(g, INSTALLER_ARM_GRIP_X_SPEED + g->x));
            set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, INSTALLER_ARM_GRIP_X_SPEED_2 + g->x));
            set_obj8(g, OBJ_SUB_STATE, (uint8_t)((uint8_t)(obj8(g, ARM_EXTENDED) << 2) + 1u));
            installer_arm_spawn_blocks(g);
        }
    }
    step_anim(g);
}

ROUTINE(installer_arm_carry) {
    if (!(obj8(g, ARM_DETACHED) & 0x01u) && (ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, ram8(g, WRAM_STAGE) == 0u ? 0x71u : 0x72u);
    }
    if (obj8(g, OBJ_STEP) == 0u) {
        start_anim(g, 6u);
        set_state(g, 8u);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, -1);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_STEP, -1);
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(installer_arm_let_go) {
    if (owner8(g, OBJ_STATE) == 8u) {
        set_state(g, 0x0Cu);
        return;
    }
    step_anim(g);
}

static void mark_detached(Game *g) {
    if (obj8(g, ARM_DETACHED) & 0x80u) {
        set_obj8(g, ARM_DETACHED, (uint8_t)(obj8(g, ARM_DETACHED) | 0x01u));
    }
}

ROUTINE(installer_arm_lost) {
    mark_detached(g);
    step_anim(g);
}

ROUTINE(installer_arm_end) {
    mark_detached(g);
    if (owner8(g, OBJ_TYPE) == 4u && owner8(g, 0u) != 0u && owner8(g, OBJ_STATE) != 0x0Cu) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    remove_object(g);
}

ROUTINE(installer_arm_spawn_blocks) {
    uint16_t arm;
    uint16_t at;
    uint16_t block;
    uint8_t group;
    set_ram8(g, 0x0000u, obj8(g, OBJ_PARAM) >> 1);
    arm = obj16(g, ARM_OWNER);
    group = (uint8_t)((uint8_t)(mem8(g, 0x060000u + arm + OBJ_PARAM) << 1) + ram8(g, 0x0000u));
    at = rom16(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + (uint16_t)(group << 1));
    set_obj8(g, ARM_BLOCKS_LEFT, rom8(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + at));
    at++;
    if (obj8(g, ARM_DETACHED) != 0u) {
        g->x = arm;
        g->y = at;
        return;
    }
    do {
        find_item_slot(g);
        block = g->x;
        add_ram8(g, block + OBJ_ACTIVE, 1);
        set_ram8(g, block + OBJ_TYPE, 3u);
        set_ram8(g, block + OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + BLOCK_SPRITE_SET));
        set_ram8(g, block + OBJ_PARAM, rom8(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + at));
        at++;
        set_ram8(g, block + OBJ_ATTR, (uint8_t)(rom8(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + at) | ram8(g, WRAM_SPRITE_SET_ATTR + BLOCK_SPRITE_SET)));
        at++;
        set_ram16(g, block + OBJ_X, (uint16_t)(rom16(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + at) + obj16(g, OBJ_X)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, block + OBJ_Y, (uint16_t)(rom16(g, INSTALLER_ARM_SPAWN_BLOCKS_PARAM + at) + obj16(g, OBJ_Y)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, block + OBJ_Y_ACCEL, g->dp);
        set_ram16(g, block + OBJ_PROBE_X, obj16(g, ARM_OWNER));
        g->y = at;
        snap_block_to_grid(g);
        set_ram16(g, block + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
        set_ram16(g, block + OBJ_Y_SPEED, 1u);
        add_obj8(g, ARM_BLOCKS_LEFT, -1);
    } while (obj8(g, ARM_BLOCKS_LEFT) != 0u);
}

ROUTINE(snap_block_to_grid) {
    uint32_t at = g->x + OBJ_X;
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_ram16(g, at, (uint16_t)(ram16(g, at) & 0xFFF0u));
    } else if (ram16(g, at) & 0x000Fu) {
        set_ram16(g, at, (uint16_t)((ram16(g, at) + 0x10u) & 0xFFF0u));
    }
}
