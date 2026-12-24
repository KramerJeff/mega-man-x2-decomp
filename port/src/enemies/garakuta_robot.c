#include "helpers.h"

#define ROBOT_REPAIR_DELAY 0x33u
#define ROBOT_SCRAP_CALLED 0x34u
#define ROBOT_ATTR 0x35u
#define ROBOT_LAYERS_LOST 0x36u
#define ROBOT_SHIELDED 0x37u
#define ROBOT_WALK_SPEED 0x38u
#define ROBOT_DIRECTION 0x3Au
#define ROBOT_DEBRIS_LEFT 0x3Bu
#define ROBOT_SCRAP 0x3Cu
#define ROBOT_OTHER_SCRAP 0x3Eu
#define SCRAP_ARRIVED 0x39u
#define SCRAP_OWNER 0x37u

static uint32_t scrap_field(uint16_t scrap, uint32_t field) {
    return 0x060000u + scrap + field;
}

static void set_scrap_state(Game *g, uint16_t scrap) {
    reg_write8(g, scrap_field(scrap, OBJ_STATE), 4u);
}

static void set_layer(Game *g, uint8_t lost) {
    set_obj16(g, OBJ_HITBOX, lost == 2u ? (uint16_t)GARAKUTA_ROBOT_REGAIN_LAYER_DATA : (uint16_t)GARAKUTA_ROBOT_START_HITBOX);
    set_obj8(g, OBJ_HEALTH, rom8(g, GARAKUTA_ROBOT_START_HEALTH + lost));
}

static void look_for_player(Game *g) {
    set_obj8(g, ROBOT_DIRECTION, 1u);
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        set_obj8(g, ROBOT_DIRECTION, 0xFFu);
    }
}

ROUTINE(update_garakuta_robot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: garakuta_robot_start(g); break;
    case 2u: garakuta_robot_run(g); break;
    case 4u: garakuta_robot_destroyed(g); break;
    default: break;
    }
}

ROUTINE(garakuta_robot_start) {
    init_object(g);
    set_obj8(g, ROBOT_DIRECTION, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GARAKUTA_ROBOT_START_HITBOX);
    set_obj16(g, ROBOT_SCRAP, 0u);
    set_obj16(g, ROBOT_OTHER_SCRAP, 0u);
    set_obj16(g, ROBOT_WALK_SPEED, 0x0080u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        set_obj8(g, ROBOT_DIRECTION, 0xFFu);
    }
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, ROBOT_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, rom8(g, GARAKUTA_ROBOT_START_HEALTH));
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, ROBOT_LAYERS_LOST, 0u);
    set_obj8(g, ROBOT_SHIELDED, 0u);
    start_anim(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(garakuta_robot_run) {
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, ROBOT_ATTR)));
        garakuta_robot_repair(g);
        garakuta_robot_chase(g);
        move_brake_both(g);
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
            set_obj8(g, OBJ_Y_ACCEL, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        } else {
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        }
        step_anim(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            hurt_player_on_touch(g);
            if (obj8(g, ROBOT_SHIELDED) == 0u || !(ram8(g, WRAM_FRAME_COUNTER) & 0x01u)) {
                draw_on_screen(g);
            }
            return;
        }
        garakuta_robot_lose_layer(g);
        if (obj8(g, ROBOT_LAYERS_LOST) < 3u) {
            garakuta_robot_spawn_debris(g);
            return;
        }
        set_a8(g, 3u);
        drop_random_item(g);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(garakuta_robot_repair) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: garakuta_robot_repair_wait(g); break;
    case 2u: garakuta_robot_call_scrap(g); break;
    case 4u: garakuta_robot_wait_scrap(g); break;
    case 6u: garakuta_robot_regain_layer(g); break;
    default: break;
    }
}

ROUTINE(garakuta_robot_repair_wait) {
    if (obj8(g, ROBOT_LAYERS_LOST) == 0u) {
        return;
    }
    if (obj8(g, ROBOT_REPAIR_DELAY) != 0u) {
        add_obj8(g, ROBOT_REPAIR_DELAY, -1);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, ROBOT_SCRAP_CALLED, 0u);
}

ROUTINE(garakuta_robot_call_scrap) {
    uint16_t scrap;
    uint8_t lost;
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    scrap = g->x;
    set_ram8(g, scrap + OBJ_ACTIVE, 1u);
    set_ram8(g, scrap + OBJ_TYPE, 4u);
    lost = (uint8_t)(obj8(g, ROBOT_LAYERS_LOST) - 1u);
    set_ram8(g, scrap + OBJ_PARAM, (uint8_t)((uint8_t)(lost << 1) + obj8(g, ROBOT_SCRAP_CALLED) + (lost >> 7)));
    set_ram8(g, scrap + OBJ_STATE, 0u);
    set_ram8(g, scrap + OBJ_SUB_STATE, 0u);
    set_ram8(g, scrap + OBJ_STEP, 0u);
    set_ram8(g, scrap + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, scrap + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, scrap + SCRAP_ARRIVED, 0u);
    set_ram16(g, scrap + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, scrap + OBJ_Y, obj16(g, OBJ_Y));
    set_ram16(g, scrap + SCRAP_OWNER, g->dp);
    g->y = (uint8_t)(obj8(g, ROBOT_SCRAP_CALLED) << 1);
    set_obj16(g, ROBOT_SCRAP + g->y, scrap);
    add_obj8(g, ROBOT_SCRAP_CALLED, 1);
    if (obj8(g, ROBOT_SCRAP_CALLED) < 2u) {
        return;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, ROBOT_SHIELDED, 1u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(garakuta_robot_wait_scrap) {
    if (mem8(g, scrap_field(obj16(g, ROBOT_SCRAP), SCRAP_ARRIVED)) != 0u && mem8(g, scrap_field(obj16(g, ROBOT_OTHER_SCRAP), SCRAP_ARRIVED)) != 0u) {
        set_scrap_state(g, obj16(g, ROBOT_SCRAP));
        set_scrap_state(g, obj16(g, ROBOT_OTHER_SCRAP));
        set_obj16(g, ROBOT_SCRAP, 0u);
        set_obj16(g, ROBOT_OTHER_SCRAP, 0u);
        set_obj8(g, OBJ_STEP, 6u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(garakuta_robot_regain_layer) {
    uint8_t lost = (uint8_t)(obj8(g, ROBOT_LAYERS_LOST) - 1u);
    set_obj8(g, ROBOT_LAYERS_LOST, lost);
    set_layer(g, lost);
    g->x = lost;
    g->y &= 0xFFu;
    start_anim(g, rom8(g, GARAKUTA_ROBOT_REGAIN_LAYER_DATA_2 + lost));
    set_obj8(g, ROBOT_REPAIR_DELAY, 0x5Au);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, ROBOT_SHIELDED, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(garakuta_robot_destroyed) {
    if (obj16(g, ROBOT_SCRAP) != 0u) {
        set_scrap_state(g, obj16(g, ROBOT_SCRAP));
    }
    if (obj16(g, ROBOT_OTHER_SCRAP) != 0u) {
        set_scrap_state(g, obj16(g, ROBOT_OTHER_SCRAP));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    remove_and_respawn(g);
}

ROUTINE(garakuta_robot_chase) {
    uint16_t speed;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) == 0u) {
        look_for_player(g);
    }
    speed = obj16(g, ROBOT_WALK_SPEED);
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    if (obj8(g, ROBOT_DIRECTION) & 0x80u) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-speed);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xBFu));
    }
}

ROUTINE(garakuta_robot_lose_layer) {
    uint16_t x = g->x;
    uint16_t y = g->y;
    uint8_t lost;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    spawn_explosion(g);
    lost = (uint8_t)(obj8(g, ROBOT_LAYERS_LOST) + 1u);
    set_obj8(g, ROBOT_LAYERS_LOST, lost);
    set_layer(g, lost);
    set_obj8(g, ROBOT_REPAIR_DELAY, rom8(g, GARAKUTA_ROBOT_LOSE_LAYER_DATA + lost));
    start_anim(g, rom8(g, GARAKUTA_ROBOT_REGAIN_LAYER_DATA_2 + lost));
    g->x = x;
    g->y = y;
}

ROUTINE(garakuta_robot_spawn_debris) {
    uint16_t x = g->x;
    uint16_t y = g->y;
    uint16_t slot;
    set_obj8(g, ROBOT_DEBRIS_LEFT, 2u);
    for (;;) {
        add_obj8(g, ROBOT_DEBRIS_LEFT, -1);
        if (obj8(g, ROBOT_DEBRIS_LEFT) & 0x80u) {
            break;
        }
        find_effect_slot(g);
        if (!g->z) {
            continue;
        }
        slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x2Bu);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
        set_ram8(g, slot + OBJ_PARAM, (uint8_t)((uint8_t)((obj8(g, ROBOT_LAYERS_LOST) << 1) + obj8(g, ROBOT_DEBRIS_LEFT) + 0x25u) | 0x80u));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, slot + OBJ_SPAWN_FLAG, 0u);
    }
    g->x = x;
    g->y = y;
}
