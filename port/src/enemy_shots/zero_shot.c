#include "common.h"

#define BEAMS_LEFT 0x37u
#define VISITOR_TIMER 0x38u
#define VISITOR_START_Y 0x39u
#define VISITOR_LEAVE_DELAY 0x3Bu
#define VISITOR_LAST_CUE 0x3Du

static void sound(Game *g, uint8_t which) {
    set_a8(g, which);
    sound_queue_at_object_long(g);
}

static void start_shot(Game *g, uint8_t damage, uint8_t health) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 57u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 4u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x39u);
    set_obj8(g, OBJ_DAMAGE, damage);
    set_obj8(g, OBJ_HEALTH, health);
}

static void fire_shot(Game *g, uint32_t hitbox, uint16_t speed, uint8_t anim, uint8_t noise) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? negate16(speed) : speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
    start_anim(g, anim);
    sound(g, noise);
    zero_shot_fly(g);
}

static void fly_on_unless_gone(Game *g) {
    hurt_player_on_touch(g);
    if (g->z && far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(update_zero_shot) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    switch (g->x) {
    case 0u: zero_small_shot(g); break;
    case 2u: zero_medium_shot(g); break;
    case 4u: zero_large_shot(g); break;
    case 6u: zero_rock(g); break;
    case 8u: sigma_visitor(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(zero_small_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_small_shot_start(g); break;
    case 2u: zero_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(zero_small_shot_start) {
    start_shot(g, 2u, 6u);
    fire_shot(g, ZERO_SMALL_SHOT_START_HITBOX, 0xFA80u, 0x0Fu, 4u);
}

ROUTINE(zero_shot_fly) {
    bool spent = false;
    move_object(g);
    take_shot_hits(g);
    if (!g->z) {
        spent = ((uint8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 2u) & 0x80u) != 0u;
    }
    if (spent) {
        remove_enemy(g);
        return;
    }
    fly_on_unless_gone(g);
}

ROUTINE(zero_medium_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_medium_shot_start(g); break;
    case 2u: zero_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(zero_medium_shot_start) {
    start_shot(g, 4u, 9u);
    fire_shot(g, ZERO_MEDIUM_SHOT_START_HITBOX, 0xFA00u, 0x10u, 0x75u);
}

ROUTINE(zero_large_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_large_shot_start(g); break;
    case 2u: zero_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(zero_large_shot_start) {
    start_shot(g, 3u, 0x0Bu);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    fire_shot(g, ZERO_LARGE_SHOT_START_HITBOX, 0xF980u, 0x11u, 0x76u);
}

ROUTINE(zero_rock) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_rock_start(g); break;
    case 2u: zero_rock_fly(g); break;
    default: break;
    }
}

ROUTINE(zero_rock_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0x48u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x08u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x85u);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ZERO_ROCK_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x08E0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SPRITE_SET, 0x7Fu);
    start_anim(g, 0u);
    zero_rock_fly(g);
}

ROUTINE(zero_rock_fly) {
    move_fall(g);
    fly_on_unless_gone(g);
}

ROUTINE(sigma_visitor) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_visitor_start(g); break;
    case 2u: sigma_visitor_run(g); break;
    default: break;
    }
}

ROUTINE(sigma_visitor_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 155u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 155u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, 0x9Bu);
    set_obj8(g, BEAMS_LEFT, 7u);
    set_obj8(g, VISITOR_LAST_CUE, 0u);
    set_obj16(g, OBJ_X, 0x0EC8u);
    set_obj16(g, OBJ_Y, 0x00E0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    set_obj16(g, OBJ_X_SPEED, 0xFA00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_VISITOR_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x94u);
    start_anim(g, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x10u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x90u);
    set_ram8(g, WRAM_FIXED_RED, 0x0Fu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x0Fu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x0Fu);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    set_a8(g, 0x20u);
    sigma_visitor_run(g);
}

ROUTINE(sigma_visitor_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_visitor_beam_in(g); break;
    case 2u: sigma_visitor_beam_in_again(g); break;
    case 4u: sigma_visitor_wait_text(g); break;
    case 6u: sigma_visitor_talk(g); break;
    case 8u: sigma_visitor_leave(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_visitor_beam_in) {
    move_object_y(g);
    if ((uint16_t)(obj16(g, OBJ_Y) - 0x0150u) & 0x8000u) {
        return;
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
        return;
    }
    add_obj8(g, BEAMS_LEFT, -1);
    if (obj8(g, BEAMS_LEFT) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, VISITOR_TIMER, 0x0Au);
}

static void fade(Game *g, uint32_t colour) {
    set_ram8(g, colour, (uint8_t)(ram8(g, colour) - 2u));
}

ROUTINE(sigma_visitor_beam_in_again) {
    uint16_t speed;
    add_obj8(g, VISITOR_TIMER, -1);
    if (obj8(g, VISITOR_TIMER) == 0u) {
        return;
    }
    set_obj16(g, OBJ_Y, 0x00E0u);
    speed = (uint16_t)(obj16(g, OBJ_X_SPEED) - 0x0180u);
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, speed);
    fade(g, WRAM_FIXED_RED);
    fade(g, WRAM_FIXED_GREEN);
    fade(g, WRAM_FIXED_BLUE);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(sigma_visitor_wait_text) {
    if (ram8(g, WRAM_MESSAGE_STATE) == 0u) {
        sigma_visitor_animate_talk(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(sigma_visitor_talk) {
    if (ram8(g, WRAM_MESSAGE_STATE) & 0x80u) {
        sigma_visitor_animate_talk(g);
        return;
    }
    if (ram8(g, WRAM_SCENE_VARS + 4u) != 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, VISITOR_START_Y, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj8(g, VISITOR_TIMER, 0u);
    set_obj8(g, VISITOR_LEAVE_DELAY, 0x0Au);
}

ROUTINE(sigma_visitor_leave) {
    add_obj8(g, VISITOR_LEAVE_DELAY, -1);
    if ((obj8(g, VISITOR_LEAVE_DELAY) & 0x80u) == 0u) {
        return;
    }
    if (obj8(g, VISITOR_TIMER) == 0u) {
        set_obj8(g, VISITOR_TIMER, 6u);
        set_ram8(g, 0x0000u, 8u);
        set_ram16(g, 0x0002u, 0u);
        set_ram16(g, 0x0004u, 0u);
        set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
        set_a8(g, obj8(g, OBJ_ATTR));
        zero_spawn_effect(g);
    }
    add_obj8(g, VISITOR_TIMER, -1);
    move_rise(g);
    if (far_off_screen(g)) {
        remove_enemy(g);
    }
}

ROUTINE(sigma_visitor_animate_talk) {
    uint8_t cue = ram8(g, WRAM_MESSAGE_CUE);
    if (cue != obj8(g, VISITOR_LAST_CUE)) {
        start_anim(g, cue == 2u ? 0x11u : 0u);
    }
    if (ram8(g, WRAM_MESSAGE_PAUSED) == 0u) {
        step_anim(g);
    }
    set_obj8(g, VISITOR_LAST_CUE, ram8(g, WRAM_MESSAGE_CUE));
    set_a8(g, ram8(g, WRAM_MESSAGE_CUE));
}
