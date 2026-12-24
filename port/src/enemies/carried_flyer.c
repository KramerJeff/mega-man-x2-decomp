#include "helpers.h"

#define FLYER_CARRIER 0x33u
#define FLYER_PALETTE 0x35u
#define FLYER_INDEX 0x36u
#define FLYER_UNUSED 0x38u
#define FLYER_PIECES 0x39u
#define CARRIER_FLAGS (WRAM_BOSS_VARS + 32u)
#define CLAIM_OWNER (WRAM_BOSS_VARS + 26u)
#define CLAIM_ACTIVE (WRAM_BOSS_VARS + 28u)
#define FLYERS_ALIVE (WRAM_SCENE_VARS + 14u)
#define FLAG_CARRIED 0x02u
#define FLAG_HIT 0x04u
#define FLAG_LAUNCHED 0x08u

static uint8_t carrier8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + obj16(g, FLYER_CARRIER) + field);
}

static uint16_t carrier16(Game *g, uint32_t field) {
    return mem16(g, 0x060000u + obj16(g, FLYER_CARRIER) + field);
}

static void change_flags(Game *g, uint8_t set, uint8_t clear) {
    g->x = obj8(g, FLYER_INDEX);
    set_ram8(g, CARRIER_FLAGS + g->x, (uint8_t)((ram8(g, CARRIER_FLAGS + g->x) | set) & ~clear));
}

ROUTINE(update_carried_flyer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: carried_flyer_start(g); break;
    case 2u: carried_flyer_run(g); break;
    case 4u: carried_flyer_destroyed(g); break;
    default: break;
    }
}

ROUTINE(carried_flyer_start) {
    init_object(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CARRIED_FLYER_START_HITBOX);
    set_obj8(g, FLYER_PALETTE, obj8(g, OBJ_ATTR));
    g->x = obj8(g, FLYER_INDEX);
    set_ram8(g, CARRIER_FLAGS + g->x, FLAG_CARRIED);
    add_ram8(g, FLYERS_ALIVE, 1);
    set_obj8(g, FLYER_UNUSED, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    start_anim(g, 9u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void destroy(Game *g) {
    spawn_explosion(g);
    set_a8(g, 0u);
    drop_random_item(g);
    change_flags(g, 0u, FLAG_CARRIED | FLAG_HIT);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_SUB_STATE) >= 8u ? 0u : 2u);
}

ROUTINE(carried_flyer_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FLYER_PALETTE)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: carried_flyer_ride(g); break;
    case 2u: carried_flyer_take_off(g); break;
    case 4u: carried_flyer_wait_for_grab(g); break;
    case 6u: carried_flyer_held(g); break;
    case 8u: carried_flyer_dropped(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            destroy(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        change_flags(g, FLAG_HIT, 0u);
    }
    g->x = obj16(g, FLYER_CARRIER);
    if (carrier8(g, 0x2Bu) != 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
    if (carrier8(g, 0x2Bu) >= 4u || carrier8(g, OBJ_SUB_STATE) >= 6u) {
        g->x &= 0xFFu;
        hurt_player_on_touch(g);
    }
    draw_on_screen(g);
}

static void be_claimed(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(carried_flyer_ride) {
    uint8_t stage;
    if ((ram16(g, CLAIM_ACTIVE) & 0xFFu) != 0u) {
        set_ram16(g, 0x0000u, ram16(g, CLAIM_OWNER));
        if (ram16(g, 0x0000u) == g->dp) {
            be_claimed(g);
            g->x &= 0xFFu;
            return;
        }
    }
    g->x = obj16(g, FLYER_CARRIER);
    set_obj16(g, OBJ_X, carrier16(g, OBJ_X));
    set_obj16(g, OBJ_Y, (uint16_t)(carrier16(g, OBJ_Y) - 0x1Cu));
    if (carrier8(g, 0x2Au) == 0u) {
        g->x &= 0xFFu;
        return;
    }
    stage = carrier8(g, 0x2Bu);
    set_ram8(g, 0x0000u, stage);
    if (stage < 8u) {
        set_obj8(g, OBJ_HEALTH, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
    }
    if (carrier8(g, 0x26u) != 1u) {
        g->x &= 0xFFu;
        return;
    }
    g->x = carrier16(g, 0x2Bu) & 0xFFu;
    set_obj16(g, OBJ_HITBOX, rom16(g, CARRIED_FLYER_RIDE_HITBOX + g->x));
    if (stage == 0x0Au) {
        change_flags(g, 0u, FLAG_LAUNCHED);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if (stage == 8u) {
        g->x = obj8(g, FLYER_INDEX);
        if (!(ram8(g, CARRIER_FLAGS + g->x) & FLAG_HIT)) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
        }
    }
    g->x &= 0xFFu;
}

ROUTINE(carried_flyer_take_off) {
    set_obj8(g, OBJ_TYPE, 0x0Au);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    change_flags(g, FLAG_LAUNCHED, FLAG_CARRIED | FLAG_HIT);
    set_obj8(g, OBJ_PARAM, 1u);
}

ROUTINE(carried_flyer_wait_for_grab) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    set_ram16(g, 0x0000u, ram16(g, CLAIM_OWNER));
    if (ram16(g, 0x0000u) == g->dp) {
        change_flags(g, 0u, FLAG_CARRIED | FLAG_HIT);
        be_claimed(g);
    }
}

ROUTINE(carried_flyer_held) {
    set_ram16(g, 0x0000u, ram16(g, CLAIM_OWNER));
    if (ram16(g, 0x0000u) == g->dp) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(carried_flyer_dropped) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0u) {
        move_brake_both(g);
        return;
    }
    set_obj8(g, FLYER_PIECES, 0x0Au);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void throw_piece(Game *g) {
    uint16_t piece;
    uint8_t number;
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    piece = g->x;
    add_ram8(g, piece + OBJ_ACTIVE, 1);
    set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
    number = (uint8_t)(obj8(g, FLYER_PIECES) - 1u);
    set_obj8(g, FLYER_PIECES, number);
    set_ram8(g, piece + OBJ_PARAM, (uint8_t)((number >> 2) | 0x80u));
    set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
    set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    set_ram8(g, piece + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | rom8(g, CARRIED_FLYER_DESTROYED_DATA + number)));
    g->y = piece;
}

ROUTINE(carried_flyer_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        if (obj8(g, FLYER_PIECES) == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            spawn_explosion(g);
            play_sound_here(g, 0x23u);
            return;
        }
        throw_piece(g);
        return;
    }
    if (ram8(g, FLYERS_ALIVE) != 0u) {
        add_ram8(g, FLYERS_ALIVE, -1);
    }
    remove_object(g);
}
