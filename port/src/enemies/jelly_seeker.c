#include "helpers.h"

#define JELLY_ATTR 0x33u
#define JELLY_PLAYER_NEAR 0x34u
#define JELLY_TIMER 0x35u
#define JELLY_FRESH 0x36u
#define JELLY_FLICKER 0x37u
#define JELLY_PARTNER 0x38u
#define JELLY_HOME_X 0x3Au
#define JELLY_HOME_Y 0x3Cu
#define JELLY_SWIM_ATTR 0x3Eu
#define PARTNER_TYPE 0x23u

static uint32_t partner_field(const Game *g, uint32_t field) {
    return 0x060000u + obj16(g, JELLY_PARTNER) + field;
}

static void set_partner_mode(Game *g, uint8_t mode) {
    reg_write8(g, partner_field(g, 0x0Bu), mode);
    reg_write8(g, partner_field(g, 0x02u), 0u);
}

static void drift(Game *g, uint8_t halvings) {
    uint16_t direction;
    direction_to_player(g);
    direction = (uint8_t)(g->a << 2);
    g->x = direction;
    g->a = rom16(g, SINE_TABLE + direction);
    for (uint8_t i = 0u; i < halvings; i++) {
        halve_signed_word(g);
    }
    set_obj16(g, OBJ_X_SPEED, g->a);
    g->a = rom16(g, COSINE_TABLE + direction);
    for (uint8_t i = 0u; i < halvings; i++) {
        halve_signed_word(g);
    }
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

static void charge(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, JELLY_FRESH, 4u);
    start_anim(g, 4u);
    set_partner_mode(g, 1u);
}

ROUTINE(update_jelly_seeker) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: jelly_seeker_start(g); break;
    case 2u: jelly_seeker_run(g); break;
    case 4u: jelly_seeker_remove(g); break;
    default: break;
    }
}

ROUTINE(jelly_seeker_start) {
    uint16_t partner;
    uint8_t attr;
    init_object(g);
    attr = (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, JELLY_ATTR, attr);
    set_obj8(g, JELLY_SWIM_ATTR, (uint8_t)((attr & 0xF1u) | 0x04u));
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 3u);
    set_obj8(g, JELLY_FLICKER, 3u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)JELLY_SEEKER_START_HITBOX);
    set_obj16(g, JELLY_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, JELLY_HOME_Y, obj16(g, OBJ_Y));
    find_effect_slot(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    partner = g->x;
    set_obj16(g, JELLY_PARTNER, partner);
    add_ram8(g, partner + OBJ_ACTIVE, 1);
    set_ram8(g, partner + OBJ_TYPE, PARTNER_TYPE);
    set_ram8(g, partner + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, partner + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_ram8(g, partner + OBJ_ATTR, obj8(g, OBJ_ATTR));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, JELLY_FRESH, 0xFFu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void leave(Game *g) {
    if (mem8(g, partner_field(g, OBJ_TYPE)) == PARTNER_TYPE) {
        reg_write8(g, partner_field(g, OBJ_STATE), 4u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(jelly_seeker_run) {
    check_far_off_screen(g);
    if (g->c) {
        leave(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, JELLY_SWIM_ATTR));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: jelly_seeker_choose(g); break;
    case 2u: jelly_seeker_swim(g); break;
    case 4u: jelly_seeker_electric(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z && g->n) {
        set_obj8(g, OBJ_ATTR, obj8(g, JELLY_ATTR));
        spawn_explosion(g);
        for (uint8_t piece = 6u; piece != 0u; piece--) {
            g->x = (uint8_t)(piece - 1u);
            set_a8(g, rom8(g, JELLY_SEEKER_RUN_DATA + g->x));
            jelly_seeker_spawn_debris(g);
        }
        g->x = 0x00FFu;
        jelly_seeker_spawn_effect_0c(g);
        set_a8(g, 2u);
        drop_random_item(g);
        leave(g);
        return;
    }
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    reg_write16(g, partner_field(g, OBJ_X), obj16(g, OBJ_X));
    reg_write16(g, partner_field(g, OBJ_Y), obj16(g, OBJ_Y));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (obj8(g, JELLY_FLICKER) == 0u || (ram8(g, WRAM_FRAME_COUNTER) & 0x01u)) {
        draw_on_screen(g);
    }
}

ROUTINE(jelly_seeker_choose) {
    bool near;
    jelly_seeker_check_range(g);
    if (g->c) {
        charge(g);
        return;
    }
    jelly_seeker_check_player_near(g);
    near = obj8(g, JELLY_PLAYER_NEAR) != 0u;
    random(g);
    if ((g->a & 0x0Fu) >= (near ? 6u : 0x0Cu)) {
        charge(g);
        return;
    }
    drift(g, near ? 3u : 1u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, JELLY_TIMER, 0x14u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, obj8(g, JELLY_FRESH));
    set_obj8(g, JELLY_FRESH, 0u);
    if ((g->a & 0xFFu) == 0u) {
        step_anim(g);
        return;
    }
    start_anim(g, 3u);
    set_partner_mode(g, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(jelly_seeker_swim) {
    step_anim(g);
    jelly_seeker_check_range(g);
    if (!g->c) {
        move_object(g);
        add_obj8(g, JELLY_TIMER, -1);
        if (obj8(g, JELLY_TIMER) != 0u) {
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(jelly_seeker_electric) {
    if (obj8(g, OBJ_STEP) == 0u) {
        step_anim(g);
        if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
            return;
        }
        set_obj8(g, JELLY_TIMER, 0xB4u);
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, JELLY_FLICKER, 0u);
        start_anim(g, 2u);
        set_obj8(g, OBJ_ATTR, obj8(g, JELLY_ATTR));
        set_obj16(g, OBJ_HITBOX, (uint16_t)JELLY_SEEKER_ELECTRIC_HITBOX);
        reg_write8(g, partner_field(g, 0x02u), 4u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, JELLY_ATTR));
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        play_sound_here(g, 0x74u);
    }
    add_obj8(g, JELLY_TIMER, -1);
    if (obj8(g, JELLY_TIMER) == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)JELLY_SEEKER_START_HITBOX);
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, JELLY_FLICKER, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(jelly_seeker_remove) {
    remove_and_respawn(g);
}

ROUTINE(jelly_seeker_check_player_near) {
    uint16_t gap = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    set_obj8(g, JELLY_PLAYER_NEAR, 0u);
    if (gap & 0x8000u) {
        gap = (uint16_t)-gap;
    }
    if (gap < 0x20u) {
        set_obj8(g, JELLY_PLAYER_NEAR, 1u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(halve_signed_word) {
    set_ram16(g, 0x0000u, g->a);
    set_ram16(g, 0x0002u, g->a & 0x8000u);
    g->a = (uint16_t)((g->a >> 1) | (g->a & 0x8000u));
}

ROUTINE(jelly_seeker_spawn_effect_0c) {
    uint16_t effect;
    find_effect_slot(g);
    if (g->z) {
        effect = g->x;
        add_ram8(g, effect + OBJ_ACTIVE, 1);
        set_ram8(g, effect + OBJ_TYPE, 0x0Cu);
        set_ram8(g, effect + OBJ_PARAM, 3u);
        set_ram16(g, effect + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, effect + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(jelly_seeker_spawn_debris) {
    uint16_t piece;
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_effect_slot(g);
    if (g->z) {
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
        set_ram8(g, piece + OBJ_PARAM, ram8(g, 0x0000u));
        random(g);
        set_ram8(g, piece + OBJ_ATTR, (uint8_t)((g->a & 0x40u) ^ obj8(g, OBJ_ATTR)));
        set_ram8(g, piece + 0x1Fu, 0u);
        set_ram8(g, piece + 0x1Eu, 0x20u);
        set_ram16(g, piece + 0x0Cu, 0u);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
        random(g);
        g->y = g->a & 0x000Eu;
        set_ram16(g, piece + OBJ_X_SPEED, rom16(g, JELLY_SEEKER_SPAWN_DEBRIS_DATA + g->y));
        random(g);
        g->y = g->a & 0x000Eu;
        set_ram16(g, piece + OBJ_Y_SPEED, rom16(g, JELLY_SEEKER_SPAWN_DEBRIS_DATA_2 + g->y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(jelly_seeker_check_range) {
    set_ram16(g, 0x0000u, 0x0080u);
    set_ram16(g, 0x0002u, 0x0064u);
    set_ram16(g, 0x0004u, obj16(g, JELLY_HOME_X));
    set_ram16(g, 0x0006u, obj16(g, JELLY_HOME_Y));
    check_in_range(g);
}
