#include "common.h"

#define BALL_OWNER 0x37u
#define BALL_TIMER 0x39u
#define OWNER_BALL_COUNT 0x3Bu

static void start_exploding(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(update_cannon_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cannon_ball_start(g); break;
    case 2u: cannon_ball_run(g); break;
    case 4u: cannon_ball_remove(g); break;
    default: break;
    }
}

ROUTINE(cannon_ball_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)CANNON_BALL_START_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    start_anim(g, 5u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(cannon_ball_run) {
    set_obj8(g, OBJ_WEAKNESS, 0x14u);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cannon_ball_smoke(g); break;
    case 2u: cannon_ball_fly(g); break;
    case 4u: cannon_ball_explode(g); break;
    default: break;
    }
    step_anim(g);
    take_shot_hits(g);
    if (g->z) {
        hurt_player_on_touch(g);
    }
    if (!g->z) {
        set_obj8(g, OBJ_WEAKNESS, 0u);
        start_exploding(g);
        return;
    }
    if (far_off_screen(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
    draw_on_screen(g);
}

ROUTINE(cannon_ball_smoke) {
    find_effect_slot(g);
    if (g->z) {
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_ram8(g, g->x + OBJ_ACTIVE, 1u);
        set_ram8(g, g->x + OBJ_TYPE, 0x0Du);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, g->x + OBJ_STATE, 0u);
        set_ram8(g, g->x + OBJ_SUB_STATE, 0u);
        set_ram8(g, g->x + OBJ_STEP, 0u);
        set_obj8(g, BALL_TIMER, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(cannon_ball_fly) {
    move_object_x(g);
    probe_terrain_long(g);
    if ((uint8_t)g->a < 0x33u) {
        add_obj8(g, BALL_TIMER, -1);
        if (obj8(g, BALL_TIMER) != 0u) {
            return;
        }
    }
    start_exploding(g);
}

ROUTINE(cannon_ball_explode) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)CANNON_BALL_EXPLODE_HITBOX);
        set_ram16(g, 0x0000u, obj16(g, OBJ_X));
        set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + 8u));
        set_ram16(g, 0x0004u, 0x0508u);
        g->a = 0x0508u;
        spawn_effect_at(g);
        play_sound_here(g, 0x23u);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, OBJ_ATTR, 0x25u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(cannon_ball_remove) {
    g->x = obj16(g, BALL_OWNER);
    set_ram8(g, g->x + OWNER_BALL_COUNT, (uint8_t)(peek8(g, (uint32_t)g->x + OWNER_BALL_COUNT) - 1u));
    remove_enemy(g);
}
