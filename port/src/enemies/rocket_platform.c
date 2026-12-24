#include "helpers.h"

#define ROCKET_TIMER 0x33u
#define ROCKET_MOVE_INDEX 0x34u
#define ROCKET_LAST_CONTACT 0x35u
#define ROCKET_ROUTE 0x36u
#define ROCKET_MOVE 0x38u
#define ROCKET_FLAMES 0x39u
#define FLAME_SLOTS 6
#define FLAME_COUNT 3u
#define RIDDEN_NONE 0x80u

ROUTINE(update_rocket_platform) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: rocket_platform_start(g); break;
    case 2u: rocket_platform_run(g); break;
    case 4u: rocket_platform_remove(g); break;
    default: break;
    }
}

static void drop_flames(Game *g) {
    for (int i = 4; i >= 0; i -= 2) {
        uint16_t flame = obj16(g, ROCKET_FLAMES + (uint32_t)i);
        g->x = flame;
        if (flame != 0u) {
            set_ram16(g, flame, 0u);
            set_ram16(g, flame + 2u, 0u);
        }
    }
    g->x &= 0xFFu;
    g->y = 0xFEu;
    remove_and_respawn(g);
}

ROUTINE(rocket_platform_start) {
    init_object(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ROCKET_PLATFORM_START_HITBOX);
    for (int i = FLAME_SLOTS - 1; i >= 0; i--) {
        set_obj8(g, ROCKET_FLAMES + (uint32_t)i, 0u);
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj8(g, ROCKET_ROUTE, rom8(g, ROCKET_PLATFORM_START_DATA + g->x));
    set_obj8(g, ROCKET_ROUTE + 1u, rom8(g, ROCKET_PLATFORM_START_DATA + 1u + g->x));
    set_obj8(g, ROCKET_MOVE_INDEX, 0u);
    do {
        uint16_t flame;
        uint8_t number;
        find_effect_slot(g);
        if (!g->z) {
            drop_flames(g);
            return;
        }
        flame = g->x;
        number = obj8(g, ROCKET_MOVE_INDEX);
        add_ram8(g, flame + OBJ_ACTIVE, 1);
        set_ram8(g, flame + OBJ_TYPE, 0x10u);
        set_ram8(g, flame + OBJ_PARAM, (uint8_t)(number + 0x27u));
        set_ram8(g, flame + OBJ_ATTR,
                 (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | (number < 2u ? 0u : 0x40u)));
        set_ram8(g, flame + OBJ_STATE, 0u);
        set_ram8(g, flame + OBJ_SUB_STATE, 0x0Cu);
        set_ram8(g, flame + OBJ_STEP, 0x0Cu);
        set_ram16(g, flame + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, flame + OBJ_Y, obj16(g, OBJ_Y));
        set_obj16(g, ROCKET_FLAMES + obj8(g, ROCKET_MOVE_INDEX) * 2u, flame);
        g->y = flame;
        add_obj8(g, ROCKET_MOVE_INDEX, 1);
    } while (obj8(g, ROCKET_MOVE_INDEX) != FLAME_COUNT);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    start_anim(g, 5u);
    set_obj8(g, OBJ_CONTACT, RIDDEN_NONE);
    set_obj8(g, ROCKET_MOVE_INDEX, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(rocket_platform_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, ROCKET_LAST_CONTACT, obj8(g, OBJ_CONTACT));
    set_obj8(g, OBJ_CONTACT, RIDDEN_NONE);
    push_player_out(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rocket_platform_next_move(g); break;
    case 2u: rocket_platform_fly(g); break;
    case 4u: rocket_platform_dip(g); break;
    case 6u: rocket_platform_rise_back(g); break;
    default: break;
    }
    rocket_platform_update_anim(g);
    rocket_platform_place_flames(g);
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
        if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
            play_sound_here(g, 0x0Bu);
        }
    }
    step_anim(g);
    draw_on_screen(g);
}

static uint8_t route_step(Game *g, uint8_t index) {
    return mem8(g, ((uint32_t)g->db << 16) + obj16(g, ROCKET_ROUTE) + index);
}

ROUTINE(rocket_platform_next_move) {
    set_obj8(g, ROCKET_LAST_CONTACT, 0xFFu);
    g->y = obj8(g, ROCKET_MOVE_INDEX);
    set_obj8(g, ROCKET_MOVE, route_step(g, (uint8_t)g->y));
    g->x = (uint8_t)((uint8_t)(obj8(g, ROCKET_MOVE) - 1u) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, ROCKET_PLATFORM_NEXT_MOVE_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, ROCKET_PLATFORM_NEXT_MOVE_Y_SPEED + g->x));
    rocket_platform_set_flames(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static void drift(Game *g) {
    move_object(g);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    collide_terrain(g);
}

static void stop_speed(Game *g, uint32_t speed) {
    set_obj8(g, speed, 0u);
    set_obj8(g, speed + 1u, 0u);
}

ROUTINE(rocket_platform_fly) {
    uint8_t contact;
    uint8_t index;
    uint8_t move;
    drift(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x06u) {
        stop_speed(g, OBJ_X_SPEED);
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        stop_speed(g, OBJ_Y_SPEED);
    }
    contact = obj8(g, OBJ_CONTACT);
    if (contact == obj8(g, ROCKET_LAST_CONTACT) || contact == RIDDEN_NONE) {
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0xFEC0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    index = (uint8_t)(obj8(g, ROCKET_MOVE_INDEX) + 1u);
    g->y = index;
    move = route_step(g, index);
    if (move == 0u) {
        set_obj8(g, ROCKET_MOVE_INDEX, 0u);
        move = route_step(g, 0u);
    } else {
        set_obj8(g, ROCKET_MOVE_INDEX, index);
    }
    set_obj8(g, ROCKET_MOVE, move);
    set_obj8(g, ROCKET_TIMER, 8u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(rocket_platform_dip) {
    drift(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        stop_speed(g, OBJ_Y_SPEED);
    }
    add_obj8(g, ROCKET_TIMER, -1);
    if (obj8(g, ROCKET_TIMER) != 0u) {
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0140u);
    set_obj8(g, ROCKET_TIMER, 8u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, ROCKET_MOVE) == 3u ? 0u : 6u);
}

ROUTINE(rocket_platform_rise_back) {
    drift(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) {
        stop_speed(g, OBJ_Y_SPEED);
    }
    add_obj8(g, ROCKET_TIMER, -1);
    if (obj8(g, ROCKET_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(rocket_platform_remove) {
    drop_flames(g);
}

ROUTINE(rocket_platform_place_flames) {
    for (int i = 4; i >= 0; i -= 2) {
        uint16_t flame = obj16(g, ROCKET_FLAMES + (uint32_t)i);
        g->y = flame;
        set_ram16(g, (uint16_t)(flame + OBJ_X), obj16(g, OBJ_X));
        set_ram16(g, (uint16_t)(flame + OBJ_Y), obj16(g, OBJ_Y));
    }
    g->x = 0xFEu;
    g->y &= 0xFFu;
}

ROUTINE(rocket_platform_update_anim) {
    uint8_t contact = obj8(g, OBJ_CONTACT);
    uint8_t index;
    if (contact == obj8(g, ROCKET_LAST_CONTACT)) {
        return;
    }
    index = (uint8_t)((uint8_t)(obj8(g, ROCKET_MOVE) - 1u) * 4u);
    if (contact != RIDDEN_NONE) {
        index = (uint8_t)(index + 2u);
    }
    g->x = index;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0xC0u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | rom8(g, ROCKET_PLATFORM_UPDATE_ANIM_DATA + index)));
    start_anim(g, rom8(g, ROCKET_PLATFORM_UPDATE_ANIM_DATA_2 + index));
}

ROUTINE(rocket_platform_set_flames) {
    g->y = (uint8_t)((uint8_t)(obj8(g, ROCKET_MOVE) - 1u) * 8u);
    for (uint32_t i = 0u; i < FLAME_COUNT; i++) {
        g->x = obj16(g, ROCKET_FLAMES + i * 2u);
        rocket_platform_set_flame(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(rocket_platform_set_flame) {
    set_ram8(g, (uint16_t)(g->x + OBJ_PARAM),
             (uint8_t)(rom8(g, ROCKET_PLATFORM_SET_FLAME_DATA + g->y) | 0x80u));
    set_ram8(g, (uint16_t)(g->x + OBJ_STEP), rom8(g, ROCKET_PLATFORM_SET_FLAME_DATA_2 + g->y));
    g->y = (uint16_t)(g->y + 2u);
}
