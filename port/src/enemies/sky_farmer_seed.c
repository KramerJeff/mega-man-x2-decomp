#include "helpers.h"

#define SEED_PALETTE 0x33u
#define SPROUTS (WRAM_SCENE_VARS + 10u)
#define MOST_SPROUTS 4u

ROUTINE(update_sky_farmer_seed) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sky_farmer_seed_start(g); break;
    case 2u: sky_farmer_seed_run(g); break;
    case 4u: sky_farmer_seed_remove(g); break;
    default: break;
    }
}

ROUTINE(sky_farmer_seed_start) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, SEED_PALETTE, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    start_anim(g, (uint8_t)(obj8(g, OBJ_PARAM) + 8u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SKY_FARMER_SEED_START_HITBOX);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sky_farmer_seed_run) {
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SEED_PALETTE)));
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: sky_farmer_seed_carried(g); break;
        case 2u: sky_farmer_seed_fall(g); break;
        default: break;
        }
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            draw_on_screen(g);
            return;
        }
        spawn_explosion(g);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(sky_farmer_seed_carried) {
    (void)g;
}

static void burst_open(Game *g) {
    play_sound_here(g, 0x2Cu);
    set_a8(g, (uint8_t)(obj8(g, OBJ_PARAM) + 0x42u));
    spawn_fragment_2b(g);
    for (int i = 0; i < 4; i++) {
        set_a8(g, 0x41u);
        spawn_fragment_2b(g);
    }
}

static void sprout(Game *g) {
    if (ram8(g, SPROUTS) != MOST_SPROUTS) {
        add_ram8(g, SPROUTS, 1);
        find_enemy_slot(g);
        if (g->z) {
            uint16_t plant = g->x;
            add_ram8(g, plant + OBJ_ACTIVE, 1);
            set_ram8(g, plant + OBJ_TYPE, (uint8_t)(obj8(g, OBJ_PARAM) + 0x27u));
            set_ram16(g, plant + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, plant + OBJ_Y, obj16(g, OBJ_Y));
            g->x &= 0xFFu;
            return;
        }
        g->x &= 0xFFu;
        add_ram8(g, SPROUTS, -1);
    }
    spawn_explosion(g);
}

ROUTINE(sky_farmer_seed_fall) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    }
    move_fall(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 4u)) {
        return;
    }
    burst_open(g);
    sprout(g);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(sky_farmer_seed_remove) {
    remove_object(g);
}

static void spawn_fragment(Game *g) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_effect_slot(g);
    if (g->z) {
        uint16_t piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, ram8(g, 0x0001u));
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(ram8(g, 0x0000u) | 0x80u));
        set_ram8(g, piece + OBJ_ATTR, (uint8_t)((random8(g) & 0x40u) ^ obj8(g, OBJ_ATTR)));
        set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(spawn_fragment_37) {
    set_ram8(g, 0x0001u, 0x37u);
    spawn_fragment(g);
}

ROUTINE(spawn_fragment_2b) {
    set_ram8(g, 0x0001u, 0x2Bu);
    spawn_fragment(g);
}
