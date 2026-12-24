#include "common.h"

#define FLAME_OWNER 0x37u
#define OWNER_PHASE OBJ_SUB_STATE
#define FIREBALLS_PUT_OUT (WRAM_BOSS_VARS + 66u)
#define FIREBALLS_OUT (WRAM_BOSS_VARS + 67u)
#define STAG_ENRAGED (WRAM_BOSS_VARS + 65u)
#define OWNER_GRABBING 0x0Cu

static void set_palette(Game *g, uint32_t set) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + set)) + 2u));
    set_a8(g, ram8(g, STAG_ENRAGED));
    if (ram8(g, STAG_ENRAGED) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
        set_a8(g, obj8(g, OBJ_ATTR));
    }
}

static void start_flame(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    stag_set_aura_palette(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, 0x5Du);
    set_power(g, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

static void show_flame(Game *g, uint32_t hitbox, uint8_t anim) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    set_obj8(g, OBJ_SPRITE_SET, 0x58u);
    start_anim(g, anim);
}

static uint16_t follow_owner(Game *g) {
    g->x = obj16(g, FLAME_OWNER);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~0x40u) | (peek8(g, (uint32_t)g->x + OBJ_ATTR) & 0x40u)));
    set_obj16(g, OBJ_X, peek16(g, (uint32_t)g->x + OBJ_X));
    set_obj16(g, OBJ_Y, peek16(g, (uint32_t)g->x + OBJ_Y));
    return peek16(g, (uint32_t)g->x + OWNER_PHASE);
}

static bool owner_stopped_grabbing(Game *g) {
    g->x = obj16(g, FLAME_OWNER);
    return peek8(g, (uint32_t)g->x + OWNER_PHASE) != OWNER_GRABBING;
}

static void burn_on(Game *g) {
    step_anim(g);
    g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    if (!g->c) {
        draw_on_screen(g);
    }
}

static void end_flame(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void wait_for_owner(Game *g, uint16_t phase) {
    if (follow_owner(g) != phase) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 9u);
    }
    end_flame(g);
    step_anim(g);
    draw_on_screen(g);
}

static void put_out(Game *g) {
    set_ram8(g, FIREBALLS_OUT, (uint8_t)(ram8(g, FIREBALLS_OUT) - 1u));
    remove_enemy(g);
}

static void put_out_when_told(Game *g) {
    if (ram8(g, FIREBALLS_PUT_OUT) != 0u) {
        put_out(g);
    }
}

static void fly_until_gone(Game *g) {
    hurt_player_on_touch(g);
    step_anim(g);
    if (far_off_screen(g)) {
        put_out(g);
    }
}

static void start_fireball(Game *g, uint8_t anim) {
    set_ram8(g, FIREBALLS_OUT, (uint8_t)(ram8(g, FIREBALLS_OUT) + 1u));
    set_obj8(g, OBJ_STATE, 2u);
    stag_set_fireball_palette(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x5Eu);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)STAG_FLAME_TRAIL_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x59u);
    start_anim(g, anim);
}

static void show_fireball(Game *g) {
    if (obj8(g, OBJ_ACTIVE) != 0u) {
        load_frame_tiles(g);
        draw_on_screen(g);
    }
}

ROUTINE(update_stag_flame) {
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    switch (g->x) {
    case 0u: stag_dash_flame(g); break;
    case 2u: stag_dive_flame(g); break;
    case 4u: stag_low_fireball(g); break;
    case 6u: stag_high_fireball(g); break;
    case 8u: stag_grab_flame(g); break;
    default: break;
    }
}

ROUTINE(stag_dash_flame) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_dash_flame_start(g); break;
    case 2u: stag_dash_flame_charge(g); break;
    case 4u: stag_dash_flame_run(g); break;
    default: break;
    }
}

ROUTINE(stag_dash_flame_start) {
    start_flame(g);
    show_flame(g, STAG_DASH_FLAME_START_HITBOX, 3u);
    stag_dash_flame_charge(g);
}

ROUTINE(stag_dash_flame_charge) {
    wait_for_owner(g, 0x0206u);
}

ROUTINE(stag_dash_flame_run) {
    if (follow_owner(g) != 0x0406u) {
        g->x &= 0xFFu;
        remove_enemy(g);
        return;
    }
    end_flame(g);
    hurt_player_on_touch(g);
    burn_on(g);
}

ROUTINE(stag_dive_flame) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_dive_flame_start(g); break;
    case 2u: stag_dive_flame_run(g); break;
    default: break;
    }
}

ROUTINE(stag_dive_flame_start) {
    start_flame(g);
    show_flame(g, STAG_DIVE_FLAME_START_HITBOX, 0x0Au);
    stag_dive_flame_run(g);
}

ROUTINE(stag_dive_flame_run) {
    if (follow_owner(g) != 0x0608u) {
        g->x &= 0xFFu;
        remove_enemy(g);
        return;
    }
    end_flame(g);
    hurt_player_on_touch(g);
    burn_on(g);
}

ROUTINE(stag_low_fireball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_low_fireball_start(g); break;
    case 2u: stag_low_fireball_ready(g); break;
    case 4u: stag_low_fireball_fall(g); break;
    case 6u: stag_low_fireball_slide(g); break;
    default: break;
    }
    show_fireball(g);
}

ROUTINE(stag_low_fireball_start) {
    start_fireball(g, 0u);
    stag_low_fireball_ready(g);
}

ROUTINE(stag_low_fireball_ready) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        bool right;
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 1u);
        right = facing_right(g);
        add_obj16(g, OBJ_X, right ? 0x14 : -0x14);
        add_obj16(g, OBJ_Y, 5);
        set_obj16(g, OBJ_X_SPEED, right ? 0x0500u : 0xFB00u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_LOW_FIREBALL_READY_HITBOX);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    }
    step_anim(g);
    put_out_when_told(g);
}

ROUTINE(stag_low_fireball_fall) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        put_out(g);
        return;
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 4u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    fly_until_gone(g);
}

ROUTINE(stag_low_fireball_slide) {
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        put_out(g);
        return;
    }
    fly_until_gone(g);
}

ROUTINE(stag_high_fireball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_high_fireball_start(g); break;
    case 2u: stag_high_fireball_grow(g); break;
    case 4u: stag_high_fireball_throw(g); break;
    case 6u: stag_high_fireball_fly(g); break;
    case 8u: stag_high_fireball_climb(g); break;
    default: break;
    }
    show_fireball(g);
}

ROUTINE(stag_high_fireball_start) {
    start_fireball(g, 2u);
    stag_high_fireball_grow(g);
}

ROUTINE(stag_high_fireball_grow) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 3u);
    }
    step_anim(g);
    put_out_when_told(g);
}

ROUTINE(stag_high_fireball_throw) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        bool right;
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 1u);
        right = facing_right(g);
        add_obj16(g, OBJ_X, right ? 0x1C : -0x1C);
        set_obj16(g, OBJ_X_SPEED, right ? 0x0500u : 0xFB00u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_HIGH_FIREBALL_THROW_HITBOX);
        set_obj8(g, OBJ_Y_ACCEL, 0x28u);
    }
    step_anim(g);
    put_out_when_told(g);
}

ROUTINE(stag_high_fireball_fly) {
    move_rise(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj8(g, OBJ_STATE, 8u);
        start_anim(g, 5u);
        set_obj16(g, OBJ_Y_SPEED, 0x0500u);
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    fly_until_gone(g);
}

ROUTINE(stag_high_fireball_climb) {
    move_object(g);
    collide_terrain(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        put_out(g);
        return;
    }
    fly_until_gone(g);
}

ROUTINE(stag_grab_flame) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_grab_flame_start(g); break;
    case 2u: stag_grab_flame_charge(g); break;
    case 4u: stag_grab_flame_dash(g); break;
    case 6u: stag_grab_flame_rise(g); break;
    case 8u: stag_grab_flame_dive(g); break;
    default: break;
    }
}

ROUTINE(stag_grab_flame_start) {
    start_flame(g);
    show_flame(g, STAG_DASH_FLAME_START_HITBOX, 3u);
    stag_grab_flame_charge(g);
}

ROUTINE(stag_grab_flame_charge) {
    wait_for_owner(g, 0x020Cu);
}

ROUTINE(stag_grab_flame_dash) {
    if (owner_stopped_grabbing(g)) {
        remove_enemy(g);
        return;
    }
    if (follow_owner(g) != 0x040Cu) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 0x0Au);
        return;
    }
    end_flame(g);
    burn_on(g);
}

ROUTINE(stag_grab_flame_rise) {
    if (owner_stopped_grabbing(g)) {
        remove_enemy(g);
        return;
    }
    if (follow_owner(g) == 0x0E0Cu) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 8u);
        start_anim(g, 0x13u);
        return;
    }
    end_flame(g);
    burn_on(g);
}

ROUTINE(stag_grab_flame_dive) {
    if (owner_stopped_grabbing(g)) {
        remove_enemy(g);
        return;
    }
    if (follow_owner(g) != 0x0E0Cu) {
        g->x &= 0xFFu;
        remove_enemy(g);
        return;
    }
    end_flame(g);
    burn_on(g);
}

ROUTINE(stag_set_aura_palette) {
    set_palette(g, 93u);
}

ROUTINE(stag_set_fireball_palette) {
    set_palette(g, 94u);
}
