#include "common.h"

#define BALL_ORDER 0x37u
#define BALL_TIMER 0x38u
#define CLAW_X 0x3Au
#define CLAW_Y 0x3Cu
#define BALL_TURN (WRAM_SCENE_VARS + 13u)

static void leave(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void launch_along(Game *g, uint16_t index) {
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + index) * 2u));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + index) * 2u));
}

static bool player_alive(Game *g) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    return (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u;
}

static void drag(Game *g, uint16_t pull) {
    set_ram16(g, 0x0000u, pull);
    sigma_claw_drag_player(g);
}

ROUTINE(update_sigma_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: sigma_claw(g); break;
    case 2u: sigma_big_ball(g); break;
    case 4u: sigma_electric_ball(g); break;
    default: break;
    }
}

ROUTINE(sigma_claw) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_claw_start(g); break;
    case 2u: sigma_claw_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_claw_start) {
    sigma_shot_set_defaults(g);
    start_anim(g, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_CLAW_START_HITBOX);
    draw_on_screen(g);
}

ROUTINE(sigma_claw_run) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        draw_on_screen(g);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_claw_reach(g); break;
    case 2u: sigma_claw_lift(g); break;
    case 4u: sigma_claw_lift_back(g); break;
    default: break;
    }
}

ROUTINE(sigma_claw_reach) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        leave(g);
        return;
    }
    if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        return;
    }
    g->x = 0x09D8u;
    check_overlap(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (g->c) {
        player_freeze_hurt(g);
        set_obj16(g, CLAW_X, ram16(g, WRAM_PLAYER_X));
        set_obj16(g, CLAW_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 0x10u));
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(sigma_claw_lift) {
    if (!player_alive(g)) {
        leave(g);
        return;
    }
    sigma_claw_check_wall(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    drag(g, 0x0008u);
}

ROUTINE(sigma_claw_lift_back) {
    if (player_alive(g)) {
        sigma_claw_check_wall(g);
        if (g->z) {
            drag(g, 0xFFF8u);
            return;
        }
    }
    leave(g);
}

ROUTINE(sigma_claw_drag_player) {
    uint16_t pull = ram16(g, 0x0000u);
    if (!facing_right(g)) {
        pull = negate16(pull);
    }
    add_obj16(g, CLAW_X, pull);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, CLAW_X));
    add_obj16(g, CLAW_Y, -4);
    g->a = obj16(g, CLAW_Y);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

ROUTINE(sigma_claw_check_wall) {
    uint8_t sides = ram8(g, WRAM_PLAYER_SOLID_SIDES);
    set_a8(g, sides);
    g->z = sides == 0u;
    g->n = (sides & 0x80u) != 0u;
    if (sides != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 2u);
        damage_player_knockback(g);
        set_a8(g, 0x1Eu);
        start_shake_x(g);
        set_a8(g, 1u);
        g->z = false;
        g->n = false;
    }
}

ROUTINE(sigma_big_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_big_ball_start(g); break;
    case 2u: sigma_big_ball_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_big_ball_start) {
    bool right;
    sigma_ball_set_defaults(g);
    set_obj8(g, OBJ_DAMAGE, 6u);
    right = facing_right(g);
    add_obj16(g, OBJ_X, right ? 0x34 : -0x34);
    add_obj16(g, OBJ_Y, -8);
    set_obj16(g, OBJ_X_SPEED, right ? 0x0480u : 0xFB80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_BIG_BALL_START_HITBOX);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sigma_big_ball_run) {
    if (far_off_screen(g)) {
        leave(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_big_ball_form(g); break;
    case 2u: sigma_big_ball_grow(g); break;
    case 4u: sigma_big_ball_fly(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

static void grow_when_done(Game *g, uint8_t anim, uint8_t next) {
    move_object(g);
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, anim);
        set_obj8(g, OBJ_SUB_STATE, next);
    }
}

ROUTINE(sigma_big_ball_form) {
    grow_when_done(g, 0x0Du, 2u);
}

ROUTINE(sigma_big_ball_grow) {
    grow_when_done(g, 0x0Eu, 4u);
    sigma_shot_set_hitbox(g);
}

ROUTINE(sigma_big_ball_fly) {
    move_object(g);
    step_anim(g);
}

ROUTINE(sigma_electric_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_electric_ball_start(g); break;
    case 2u: sigma_electric_ball_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_electric_ball_start) {
    sigma_ball_set_defaults(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, BALL_TIMER, 0x0Au);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_BIG_BALL_START_HITBOX);
    g->x = rom16(g, SIGMA_ELECTRIC_BALL_START_DATA + obj8(g, BALL_ORDER) * 2u);
    launch_along(g, g->x);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sigma_electric_ball_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_electric_ball_spread(g); break;
    case 2u: sigma_electric_ball_pause(g); break;
    case 4u: sigma_electric_ball_wait_turn(g); break;
    case 6u: sigma_electric_ball_fly(g); break;
    default: break;
    }
    step_anim(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

static bool timer_done(Game *g) {
    add_obj8(g, BALL_TIMER, -1);
    return obj8(g, BALL_TIMER) == 0u;
}

ROUTINE(sigma_electric_ball_spread) {
    move_object(g);
    if (timer_done(g)) {
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, BALL_TIMER, 8u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(sigma_electric_ball_pause) {
    if (timer_done(g)) {
        set_obj8(g, BALL_TIMER, 0x10u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(sigma_electric_ball_wait_turn) {
    if (ram8(g, BALL_TURN) != obj8(g, BALL_ORDER) || !timer_done(g)) {
        return;
    }
    set_ram8(g, BALL_TURN, (uint8_t)(ram8(g, BALL_TURN) + 1u));
    direction_to_player(g);
    g->x = (uint8_t)(g->a * 4u);
    launch_along(g, g->x);
    play_sound_here(g, 0x71u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(sigma_electric_ball_fly) {
    if (far_off_screen(g)) {
        leave(g);
    }
    move_object(g);
}

ROUTINE(sigma_shot_set_hitbox) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)((obj16(g, OBJ_FRAME_FLAGS) & 0x007Fu) + 0xE236u));
}

ROUTINE(sigma_ball_set_defaults) {
    sigma_shot_set_defaults(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    start_anim(g, 0x0Cu);
}
