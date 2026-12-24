#include "common.h"

#define BUBBLE_OWNER 0x37u
#define BUBBLE_PALETTE 0x39u
#define OWNER_BUBBLES 0x30u
#define BUBBLES_OUT (WRAM_BOSS_VARS + 64u)
#define BUBBLES_BURST (WRAM_BOSS_VARS + 65u)

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static uint16_t join_owner(Game *g, uint8_t palette) {
    g->x = obj16(g, BUBBLE_OWNER);
    set_state(g, 2u);
    set_obj8(g, OBJ_TILE_BASE, peek8(g, (uint32_t)g->x + OBJ_TILE_BASE));
    set_obj8(g, OBJ_ATTR, (uint8_t)((peek8(g, (uint32_t)g->x + OBJ_ATTR) & 0xF1u) | palette));
    return g->x;
}

static void go_to_owner(Game *g) {
    set_obj16(g, OBJ_X, peek16(g, (uint32_t)g->x + OBJ_X));
    set_obj16(g, OBJ_Y, peek16(g, (uint32_t)g->x + OBJ_Y));
}

static void show(Game *g, uint32_t hitbox, uint8_t anim) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    set_obj8(g, OBJ_SPRITE_SET, 0x33u);
    start_anim(g, anim);
}

static void set_stats(Game *g, uint8_t health, uint8_t layer) {
    set_obj8(g, OBJ_HEALTH, health);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, layer);
}

ROUTINE(update_crab_bubble) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: crab_big_bubble(g); break;
    case 4u: crab_bouncing_bubble(g); break;
    case 6u: small_crab_bubble(g); break;
    default: break;
    }
}

ROUTINE(crab_big_bubble) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crab_big_bubble_start(g); break;
    case 2u: crab_big_bubble_run(g); break;
    case 4u: crab_big_bubble_pop(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(crab_big_bubble_start) {
    uint16_t offset;
    join_owner(g, 0x0Au);
    set_stats(g, 0x0Cu, 2u);
    offset = facing_right(g) ? 0x000Eu : 0xFFF2u;
    set_obj16(g, OBJ_X, (uint16_t)(peek16(g, (uint32_t)g->x + OBJ_X) + offset));
    set_obj16(g, OBJ_Y, peek16(g, (uint32_t)g->x + OBJ_Y));
    show(g, CRAB_BIG_BUBBLE_START_HITBOX, 0x18u);
    crab_big_bubble_run(g);
}

ROUTINE(crab_big_bubble_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crab_big_bubble_swell(g); break;
    case 2u: crab_big_bubble_float(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(crab_big_bubble_swell) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        bool right = facing_right(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
        add_obj16(g, OBJ_X, right ? 0x0E : -0x0E);
        add_obj16(g, OBJ_Y, -6);
        set_obj16(g, OBJ_X_SPEED, right ? 0x0300u : 0xFD00u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        start_anim(g, 0x19u);
    }
    step_anim(g);
}

ROUTINE(crab_big_bubble_float) {
    move_rise(g);
    hurt_player_on_touch(g);
    if (!g->z) {
        set_state(g, 4u);
    }
    if (far_off_screen(g)) {
        remove_enemy(g);
    }
    step_anim(g);
}

ROUTINE(crab_big_bubble_pop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crab_big_bubble_pop_begin(g); break;
    case 2u: crab_big_bubble_pop_wait(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(crab_big_bubble_pop_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 0x17u);
    crab_big_bubble_pop_wait(g);
}

ROUTINE(crab_big_bubble_pop_wait) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crab_bouncing_bubble) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crab_bouncing_bubble_start(g); break;
    case 2u: crab_bouncing_bubble_run(g); break;
    case 4u: crab_bouncing_bubble_pop(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(crab_bouncing_bubble_start) {
    join_owner(g, 0x0Cu);
    set_obj8(g, BUBBLE_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_stats(g, 3u, 6u);
    go_to_owner(g);
    show(g, CRAB_BOUNCING_BUBBLE_START_HITBOX, 0x13u);
    crab_bouncing_bubble_run(g);
}

ROUTINE(crab_bouncing_bubble_run) {
    bool burst;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BUBBLE_PALETTE)));
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        set_obj16(g, OBJ_Y_SPEED, negate16(obj16(g, OBJ_Y_SPEED)));
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    }
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    burst = (ram8(g, BUBBLES_BURST) & 0x80u) != 0u;
    if (!burst) {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            burst = (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
        }
    }
    if (burst) {
        set_state(g, 4u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(crab_bouncing_bubble_pop) {
    spawn_explosion(g);
    remove_enemy(g);
}

ROUTINE(small_crab_bubble) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: small_crab_bubble_start(g); break;
    case 2u: small_crab_bubble_run(g); break;
    case 4u: small_crab_bubble_remove(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(small_crab_bubble_start) {
    uint16_t owner = obj16(g, BUBBLE_OWNER);
    set_ram8(g, (uint32_t)owner + OWNER_BUBBLES, (uint8_t)(peek8(g, (uint32_t)owner + OWNER_BUBBLES) + 1u));
    join_owner(g, 0x0Au);
    set_stats(g, 3u, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    go_to_owner(g);
    show(g, SMALL_CRAB_BUBBLE_START_HITBOX, 0x14u);
    small_crab_bubble_run(g);
}

ROUTINE(small_crab_bubble_run) {
    bool burst;
    g->x = obj16(g, BUBBLE_OWNER);
    go_to_owner(g);
    g->x &= 0xFFu;
    burst = ram8(g, BUBBLES_BURST) != 0u;
    if (!burst) {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        burst = !g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
    }
    if (burst) {
        g->x = obj16(g, BUBBLE_OWNER);
        set_ram8(g, (uint32_t)g->x + OWNER_BUBBLES, 0u);
        g->x &= 0xFFu;
        small_crab_bubble_remove(g);
        return;
    }
    if (far_off_screen(g)) {
        small_crab_bubble_remove(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(small_crab_bubble_remove) {
    set_ram8(g, BUBBLES_OUT, (uint8_t)(ram8(g, BUBBLES_OUT) - 1u));
    remove_enemy(g);
}
