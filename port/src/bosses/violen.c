#include "helpers.h"

#define TIMER 0x33u
#define FACING_ATTR 0x34u
#define FLASH_TIMER 0x35u
#define VOLLEY 0x37u
#define BALL_FLAGS 0x38u
#define CURVE_HEADING 0x39u
#define CURVE_TURN 0x3Au
#define CURVE_PERIOD 0x3Bu
#define WALLS 0x3Cu
#define BALL_PALETTE 0x34u
#define BALL_DONE 0x40u
#define BALL_OUT 0x80u
#define FORTRESS_STAGE 9u
#define BOSS_ATTR (WRAM_SPRITE_SET_ATTR + 78u)

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    violen_set_anim_ball_held(g);
}

static void ball_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    violen_set_anim(g);
}

static void order_ball(Game *g, uint8_t animation, uint8_t order) {
    set_a8(g, animation);
    g->y = order;
    violen_order_ball(g);
}

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void message(Game *g, uint8_t number) {
    set_a8(g, number);
    open_message_window(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 1u));
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void next_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static bool on_floor(const Game *g) {
    return (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u;
}

static bool animation_ended(Game *g) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

static bool message_closed(Game *g) {
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    return ram8(g, WRAM_MESSAGE_STATE) < 0x80u;
}

static void apply_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, FACING_ATTR)));
}

static void set_ball_bits(Game *g, uint8_t bits) {
    set_obj8(g, BALL_FLAGS, (uint8_t)(obj8(g, BALL_FLAGS) | bits));
}

static void clear_ball_bits(Game *g, uint8_t bits) {
    set_obj8(g, BALL_FLAGS, (uint8_t)(obj8(g, BALL_FLAGS) & ~bits));
}

static bool ball_done(const Game *g) {
    return (obj8(g, BALL_FLAGS) & BALL_DONE) != 0u;
}

ROUTINE(violen_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: violen_ball_start(g); break;
    case 2u: violen_ball_run(g); break;
    case 4u: violen_remove(g); break;
    case 6u: violen_ball_fly_off(g); break;
    default: break;
    }
}

ROUTINE(update_violen) {
    set_a8(g, obj8(g, OBJ_PARAM));
    if (obj8(g, OBJ_PARAM) != 0u) {
        violen_ball(g);
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x0u: violen_enter(g); break;
    case 0x2u: violen_fight(g); break;
    case 0x4u: violen_dying(g); break;
    case 0x6u: violen_remove(g); break;
    case 0x8u: violen_explode(g); break;
    case 0xAu: violen_last_words(g); break;
    default: break;
    }
}

ROUTINE(violen_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: violen_enter_start(g); break;
    case 0x2u: violen_enter_drop(g); break;
    case 0x4u: violen_enter_land(g); break;
    case 0x6u: violen_enter_talk(g); break;
    case 0x8u: violen_enter_pose(g); break;
    case 0xAu: violen_fill_health(g); break;
    default: break;
    }
}

ROUTINE(violen_enter_start) {
    init_object(g);
    player_enter_door(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FACING_ATTR, 0u);
    set_obj8(g, BALL_FLAGS, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, WALLS, 0xFFu);
    violen_set_weakness(g);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, TIMER, 0x1Eu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VIOLEN_ENTER_START_HITBOX);
    place_hunter_in_room(g);
    violen_spawn_ball(g);
    violen_spawn_chain(g);
    anim(g, 3u);
    set_a8(g, 0x60u);
    sound_upload_long(g);
    g->x = ram8(g, WRAM_STAGE);
    set_a8(g, g->x == FORTRESS_STAGE ? 0x26u : 0x1Bu);
    sound_play_song_long(g);
}

ROUTINE(violen_enter_drop) {
    move_brake_both(g);
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) != 0u) {
        add_obj8(g, TIMER, -1);
    } else {
        collide_terrain(g);
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        anim(g, 2u);
        set_a8(g, 0x1Eu);
        start_shake_y(g);
    }
    draw_on_screen(g);
}

ROUTINE(violen_enter_land) {
    if (animation_ended(g)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_a8(g, ram8(g, WRAM_STAGE));
        if (ram8(g, WRAM_STAGE) < FORTRESS_STAGE) {
            uint8_t seen = ram8(g, WRAM_HUNTER_STATE + 2u);
            set_a8(g, seen);
            if ((seen & 0x20u) == 0u) {
                set_ram8(g, WRAM_HUNTER_STATE + 2u, (uint8_t)(seen | 0x20u));
                set_obj8(g, OBJ_SUB_STATE, 6u);
                message(g, 0x1Cu);
            }
        }
    }
    violen_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(violen_enter_talk) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        anim(g, 1u);
    }
    draw_on_screen(g);
}

ROUTINE(violen_enter_pose) {
    if (animation_ended(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, TIMER, 2u);
    }
    violen_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(violen_fill_health) {
    hunter_fill_health(g);
    set_a8(g, obj8(g, OBJ_STATE));
    if (obj8(g, OBJ_STATE) == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) == FORTRESS_STAGE) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_a8(g, 0x1Bu);
        sound_play_song_long(g);
    }
}

ROUTINE(violen_fight) {
    end_if_player_dead(g);
    set_obj8(g, OBJ_ATTR, ram8(g, BOSS_ATTR));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: violen_choose(g); break;
    case 0x02u: violen_jump(g); break;
    case 0x04u: violen_fall(g); break;
    case 0x06u: violen_shoot(g); break;
    case 0x08u: violen_air_shoot(g); break;
    case 0x0Au: violen_throw(g); break;
    case 0x0Cu: violen_swing(g); break;
    case 0x0Eu: violen_player_dead_pose(g); break;
    case 0x10u: violen_move_walls(g); break;
    default: break;
    }
    collide_terrain(g);
    g->y = 2u;
    hunter_hurt_flash(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_a8(g, 4u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_ram8(g, WRAM_BOSS_BEATEN, 4u);
            sound(g, 0x21u);
            return;
        }
        sound(g, 0x21u);
        set_a8(g, 0x0Eu);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, 5u);
        set_obj8(g, OBJ_WEAKNESS, 5u);
    }
    hurt_player_on_touch(g);
    apply_facing(g);
    draw_on_screen(g);
}

ROUTINE(violen_choose) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        go_sub_state(g, 0x0Eu);
        return;
    }
    g->x = ram8(g, WRAM_STAGE);
    set_ram8(g, 0x0000u, g->x == FORTRESS_STAGE ? 0x10u : 0u);
    random(g);
    g->x = (uint8_t)((g->a & 0x0Fu) + ram8(g, 0x0000u));
    set_a8(g, rom8(g, VIOLEN_CHOOSE_SUB_STATE + g->x));
    go_sub_state(g, (uint8_t)g->a);
}

ROUTINE(violen_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_jump_start(g); break;
    case 2u: violen_jump_crouch(g); break;
    case 4u: violen_jump_rise(g); break;
    default: break;
    }
}

ROUTINE(violen_jump_start) {
    next_step(g, 2u);
    anim(g, 2u);
}

ROUTINE(violen_jump_crouch) {
    if (!animation_ended(g)) {
        violen_step_anim(g);
        return;
    }
    next_step(g, 4u);
    hunter_face_player(g);
    uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (distance >= 0x8000u) {
        distance = (uint16_t)(0u - distance);
    }
    uint16_t speed = (uint16_t)((distance & 0x00FFu) << 1);
    if ((obj16(g, TIMER) & 0x4000u) == 0u) {
        speed = (uint16_t)(0u - speed);
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    g->a = 0x0860u;
    set_obj16(g, OBJ_Y_SPEED, 0x0860u);
    anim(g, 3u);
}

ROUTINE(violen_jump_rise) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        move_brake_both(g);
        set_a8(g, obj8(g, OBJ_Y_SPEED + 1u));
        if (obj8(g, OBJ_Y_SPEED + 1u) < 0x80u) {
            return;
        }
    }
    g->x = 4u;
    random(g);
    set_a8(g, (uint8_t)g->a & 1u);
    if ((uint8_t)g->a == 0u) {
        g->x = 8u;
    }
    go_sub_state(g, (uint8_t)g->x);
}

ROUTINE(violen_fall) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_fall_start(g); break;
    case 2u: violen_fall_drop(g); break;
    case 4u: violen_fall_land(g); break;
    default: break;
    }
}

ROUTINE(violen_fall_start) {
    next_step(g, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    violen_fall_drop(g);
}

ROUTINE(violen_fall_drop) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        next_step(g, 4u);
        set_a8(g, 0x1Eu);
        start_shake_y(g);
        anim(g, 2u);
        return;
    }
    move_brake_both(g);
    g->a = 0xFB00u;
    if (((0xFB00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
}

ROUTINE(violen_fall_land) {
    if (animation_ended(g)) {
        go_sub_state(g, 0u);
    }
    violen_step_anim(g);
}

ROUTINE(violen_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_shoot_start(g); break;
    case 2u: violen_shoot_wait(g); break;
    case 4u: violen_shoot_burst(g); break;
    default: break;
    }
}

ROUTINE(violen_shoot_start) {
    next_step(g, 2u);
    set_obj8(g, TIMER, 0x1Eu);
    hunter_face_player(g);
    anim(g, 6u);
}

ROUTINE(violen_shoot_wait) {
    if (timer_ran_out(g, TIMER)) {
        set_a8(g, 5u);
        next_step(g, 4u);
        set_obj8(g, VOLLEY, 5u);
    }
}

ROUTINE(violen_shoot_burst) {
    if (!animation_ended(g)) {
        violen_step_anim(g);
        return;
    }
    set_a8(g, (uint8_t)(obj8(g, VOLLEY) - 1u));
    violen_spawn_bullet(g);
    if (timer_ran_out(g, VOLLEY)) {
        go_sub_state(g, 0u);
        return;
    }
    anim(g, 6u);
}

ROUTINE(violen_air_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_air_shoot_start(g); break;
    case 2u: violen_air_shoot_wait(g); break;
    case 4u: violen_air_shoot_burst(g); break;
    default: break;
    }
}

ROUTINE(violen_air_shoot_start) {
    next_step(g, 2u);
    set_obj8(g, TIMER, 0x0Au);
    anim(g, 4u);
}

ROUTINE(violen_air_shoot_wait) {
    if (timer_ran_out(g, TIMER)) {
        next_step(g, 4u);
        set_obj8(g, VOLLEY, 0x0Au);
        anim(g, 5u);
        return;
    }
    violen_spawn_smoke(g);
    violen_step_anim(g);
}

ROUTINE(violen_air_shoot_burst) {
    if (!animation_ended(g)) {
        violen_step_anim(g);
        return;
    }
    set_a8(g, (uint8_t)(obj8(g, VOLLEY) + 4u));
    violen_spawn_bullet(g);
    if (timer_ran_out(g, VOLLEY)) {
        go_sub_state(g, 4u);
        anim(g, 3u);
        return;
    }
    anim(g, 5u);
}

ROUTINE(violen_throw) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_throw_start(g); break;
    case 2u: violen_throw_out(g); break;
    case 4u: violen_throw_back(g); break;
    case 6u: violen_throw_end(g); break;
    default: break;
    }
}

static void send_ball(Game *g) {
    next_step(g, 2u);
    set_obj8(g, VOLLEY, 3u);
    clear_ball_bits(g, BALL_DONE);
    set_ball_bits(g, BALL_OUT);
}

static void reorder(Game *g, uint8_t step, uint8_t animation, uint8_t order) {
    next_step(g, step);
    clear_ball_bits(g, BALL_DONE);
    order_ball(g, animation, order);
}

ROUTINE(violen_throw_start) {
    send_ball(g);
    order_ball(g, 7u, 2u);
}

ROUTINE(violen_throw_out) {
    if (ball_done(g)) {
        reorder(g, 4u, 8u, 4u);
        return;
    }
    violen_step_anim(g);
}

ROUTINE(violen_throw_back) {
    if (!ball_done(g)) {
        violen_step_anim(g);
    } else if (timer_ran_out(g, VOLLEY)) {
        reorder(g, 6u, 8u, 6u);
    } else {
        reorder(g, 2u, 7u, 8u);
    }
}

ROUTINE(violen_throw_end) {
    if (ball_done(g)) {
        go_sub_state(g, 0u);
        set_a8(g, BALL_OUT);
        clear_ball_bits(g, BALL_OUT);
    }
}

ROUTINE(violen_swing) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_swing_start(g); break;
    case 2u: violen_swing_out(g); break;
    case 4u: violen_swing_back(g); break;
    case 6u: violen_swing_end(g); break;
    default: break;
    }
}

ROUTINE(violen_swing_start) {
    send_ball(g);
    hunter_face_player(g);
    order_ball(g, 9u, 0x0Au);
}

ROUTINE(violen_swing_out) {
    if (ball_done(g)) {
        reorder(g, 4u, 0x0Au, 0x0Cu);
        return;
    }
    violen_step_anim(g);
}

ROUTINE(violen_swing_back) {
    if (!ball_done(g)) {
        violen_step_anim(g);
    } else if (timer_ran_out(g, VOLLEY)) {
        reorder(g, 6u, 8u, 0x0Eu);
    } else {
        reorder(g, 2u, 9u, 0x10u);
    }
}

ROUTINE(violen_swing_end) {
    violen_throw_end(g);
}

ROUTINE(violen_player_dead_pose) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        anim(g, 1u);
        return;
    }
    violen_step_anim(g);
}

ROUTINE(violen_move_walls) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_move_walls_start(g); break;
    case 2u: violen_move_walls_charge(g); break;
    case 4u: violen_move_walls_remove(g); break;
    case 6u: violen_move_walls_add(g); break;
    case 8u: violen_move_walls_fall(g); break;
    default: break;
    }
}

ROUTINE(violen_move_walls_start) {
    next_step(g, 2u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    anim(g, 1u);
}

ROUTINE(violen_move_walls_charge) {
    if (animation_ended(g)) {
        set_obj8(g, TIMER, 0x1Eu);
        set_a8(g, obj8(g, WALLS));
        if (obj8(g, WALLS) >= 0x80u) {
            next_step(g, 6u);
            sound(g, 0x70u);
            set_obj8(g, WALLS, 0u);
            return;
        }
        next_step(g, 4u);
        sound(g, 0x70u);
    }
    violen_step_anim(g);
}

static void walls_change(Game *g, uint8_t offset) {
    set_a8(g, (uint8_t)(obj8(g, WALLS) + offset));
    change_blocks(g);
}

ROUTINE(violen_move_walls_remove) {
    if (!timer_ran_out(g, TIMER)) {
        violen_flash_walls(g);
        return;
    }
    next_step(g, 6u);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        sound(g, 0x70u);
    }
    set_obj8(g, TIMER, 0x1Eu);
    walls_change(g, 1u);
    uint8_t next = (uint8_t)(obj8(g, WALLS) + 3u);
    if (next >= 9u) {
        next = 0u;
    }
    set_obj8(g, WALLS, next);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (!on_floor(g)) {
        next_step(g, 8u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        anim(g, 3u);
    }
}

ROUTINE(violen_move_walls_add) {
    if (!timer_ran_out(g, TIMER)) {
        violen_flash_walls(g);
        return;
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    g->x = on_floor(g) ? 0u : 4u;
    go_sub_state(g, (uint8_t)g->x);
    violen_set_weakness(g);
    walls_change(g, 2u);
}

ROUTINE(violen_move_walls_fall) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        next_step(g, 6u);
        sound(g, 0x70u);
        set_obj8(g, TIMER, 0x1Eu);
        anim(g, 0u);
        return;
    }
    move_brake_both(g);
}

ROUTINE(violen_dying) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: violen_dying_start(g); break;
    case 0x2u: violen_dying_freeze(g); break;
    case 0x4u: violen_dying_fall(g); break;
    case 0x6u: violen_dying_wait_ball(g); break;
    case 0x8u: violen_dying_talk(g); break;
    case 0xAu: violen_leave(g); break;
    default: break;
    }
    apply_facing(g);
    draw_on_screen(g);
}

ROUTINE(violen_dying_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_ATTR, ram8(g, BOSS_ATTR));
    set_obj8(g, TIMER, 0x3Cu);
    set_obj8(g, OBJ_ACTIVE, (uint8_t)(obj8(g, OBJ_ACTIVE) | 0x80u));
    set_a8(g, 1u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 1u);
    set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 1u);
    player_hold_for_scene(g);
}

ROUTINE(violen_dying_freeze) {
    if (!timer_ran_out(g, TIMER)) {
        return;
    }
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    player_resume(g);
    player_enter_door(g);
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) == FORTRESS_STAGE) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_ram8(g, WRAM_HUNTER_STATE + 2u, (uint8_t)(ram8(g, WRAM_STAGE) | 0xC0u));
    set_obj8(g, TIMER, 0x3Cu);
    anim(g, 3u);
    g->x = 4u;
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        set_a8(g, obj8(g, BALL_FLAGS));
        if (obj8(g, BALL_FLAGS) >= 0x80u) {
            clear_ball_bits(g, BALL_DONE);
            order_ball(g, 8u, 6u);
            g->x = 6u;
        } else {
            hunter_face_player(g);
            anim(g, 0x0Bu);
            message(g, 0x1Du);
            g->x = 8u;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
}

ROUTINE(violen_dying_fall) {
    move_brake_both(g);
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        violen_start_last_talk(g);
    }
}

ROUTINE(violen_dying_wait_ball) {
    if (ball_done(g)) {
        violen_start_last_talk(g);
    }
}

ROUTINE(violen_dying_talk) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        anim(g, 3u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        g->a = 0x0040u;
    }
    violen_step_anim(g);
}

ROUTINE(violen_leave) {
    set_a8(g, obj8(g, OBJ_VISIBLE));
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 6u);
        set_ram8(g, WRAM_BOSS_BEATEN, 0u);
        g->x = obj16(g, OBJ_SPAWN_FLAG);
        set_a8(g, 4u);
        set_ram8(g, g->x + OBJ_STATE, 4u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    move_speed_y_brake_x(g);
}

ROUTINE(violen_remove) {
    remove_object(g);
}

ROUTINE(violen_explode) {
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) < 0x80u) {
        boss_explode(g);
        return;
    }
    add_ram8(g, WRAM_STAGE_END, 1);
    set_a8(g, 1u);
    set_ram8(g, WRAM_FINAL_STAGE, 1u);
    remove_object(g);
}

ROUTINE(violen_last_words) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: violen_last_words_start(g); break;
    case 2u: violen_last_words_wait_player(g); break;
    case 4u: violen_last_words_talk(g); break;
    default: break;
    }
}

ROUTINE(violen_last_words_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->x = obj16(g, OBJ_SPAWN_FLAG);
    set_ram8(g, g->x + OBJ_STATE, 6u);
    set_ram8(g, g->x + OBJ_SUB_STATE, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    violen_last_words_wait_player(g);
}

ROUTINE(violen_last_words_wait_player) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        message(g, 0x39u);
    }
    draw_on_screen(g);
}

ROUTINE(violen_last_words_talk) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_STATE, 8u);
        go_sub_state(g, 0u);
        set_obj8(g, TIMER, 0u);
    }
    draw_on_screen(g);
}

ROUTINE(violen_ball_start) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->x = ram8(g, WRAM_STAGE);
    set_obj8(g, OBJ_DAMAGE, g->x == FORTRESS_STAGE ? 6u : 5u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VIOLEN_BALL_START_HITBOX);
    violen_ball_run(g);
}

ROUTINE(violen_ball_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: violen_ball_held(g); break;
    case 0x02u: violen_ball_throw(g); break;
    case 0x04u: violen_ball_throw_back(g); break;
    case 0x06u: violen_ball_return(g); break;
    case 0x08u: violen_ball_throw_now(g); break;
    case 0x0Au: violen_ball_swing(g); break;
    case 0x0Cu: violen_ball_swing_back(g); break;
    case 0x0Eu: violen_ball_return(g); break;
    case 0x10u: violen_ball_swing_now(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(violen_ball_held) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        ball_anim(g, (uint8_t)(obj8(g, BALL_PALETTE) + 0x0Cu));
    }
    violen_ball_follow(g);
    violen_step_anim(g);
}

ROUTINE(violen_ball_throw_now) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_ball_throw_now_start(g); break;
    case 2u: violen_ball_throw_wait(g); break;
    case 4u: violen_ball_bounce(g); break;
    default: break;
    }
}

static void throw_ball(Game *g) {
    next_step(g, 2u);
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) != 0u ? 0x0400u : 0xFC00u);
    violen_ball_random_y_speed(g);
    ball_anim(g, 0x13u);
}

ROUTINE(violen_ball_throw_now_start) {
    set_obj8(g, TIMER, 1u);
    throw_ball(g);
}

ROUTINE(violen_ball_throw) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_ball_throw_start(g); break;
    case 2u: violen_ball_throw_wait(g); break;
    case 4u: violen_ball_bounce(g); break;
    default: break;
    }
}

ROUTINE(violen_ball_throw_start) {
    violen_ball_copy_palette(g);
    throw_ball(g);
}

ROUTINE(violen_ball_throw_wait) {
    if (timer_ran_out(g, TIMER)) {
        set_a8(g, 4u);
        next_step(g, 4u);
    }
}

static void move_ball(Game *g) {
    move_object(g);
    collide_terrain(g);
    take_shot_hits(g);
    hurt_player_on_touch(g);
}

ROUTINE(violen_ball_bounce) {
    move_ball(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        sound(g, 0x22u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - obj16(g, OBJ_Y_SPEED)));
        violen_ball_hit_floor(g);
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        sound(g, 0x22u);
        violen_ball_hit_wall(g);
        violen_ball_report_done(g);
    }
}

ROUTINE(violen_ball_throw_back) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        violen_ball_bounce(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) != 0u ? 0xFC00u : 0x0400u);
    violen_ball_random_y_speed(g);
}

ROUTINE(violen_ball_return) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        violen_ball_aim_home(g);
    }
    violen_ball_check_home(g);
    if (!g->c) {
        violen_ball_report_done(g);
        return;
    }
    move_object(g);
    take_shot_hits(g);
    hurt_player_on_touch(g);
}

static void swing_ball(Game *g) {
    next_step(g, 2u);
    set_obj8(g, CURVE_TURN, (obj8(g, OBJ_ATTR) & 0x40u) != 0u ? 1u : 0xFFu);
    violen_ball_set_curve_speed(g);
    ball_anim(g, 0x13u);
}

ROUTINE(violen_ball_swing_now) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_ball_swing_now_start(g); break;
    case 2u: violen_ball_swing_wait(g); break;
    case 4u: violen_ball_curve(g); break;
    default: break;
    }
}

ROUTINE(violen_ball_swing_now_start) {
    set_obj8(g, TIMER, 1u);
    swing_ball(g);
}

ROUTINE(violen_ball_swing) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: violen_ball_swing_start(g); break;
    case 2u: violen_ball_swing_wait(g); break;
    case 4u: violen_ball_curve(g); break;
    default: break;
    }
}

ROUTINE(violen_ball_swing_start) {
    violen_ball_copy_palette(g);
    set_obj8(g, CURVE_HEADING, 0u);
    swing_ball(g);
}

ROUTINE(violen_ball_swing_wait) {
    if (timer_ran_out(g, TIMER)) {
        next_step(g, 4u);
        set_a8(g, 2u);
        set_obj8(g, TIMER, 2u);
        set_obj8(g, CURVE_PERIOD, 2u);
    }
}

ROUTINE(violen_ball_curve) {
    if (timer_ran_out(g, TIMER)) {
        set_obj8(g, TIMER, obj8(g, CURVE_PERIOD));
        set_a8(g, obj8(g, CURVE_PERIOD));
        if (obj8(g, CURVE_HEADING) != 0x10u) {
            set_a8(g, (uint8_t)((obj8(g, CURVE_HEADING) + obj8(g, CURVE_TURN)) & 0x1Fu));
            set_obj8(g, CURVE_HEADING, (uint8_t)g->a);
            violen_ball_set_curve_speed(g);
        }
    }
    move_ball(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        sound(g, 0x22u);
        violen_ball_hit_wall(g);
        violen_ball_reverse_curve(g);
        violen_ball_report_done(g);
        return;
    }
    if (on_floor(g)) {
        sound(g, 0x22u);
        violen_ball_hit_floor(g);
        set_obj8(g, CURVE_HEADING, 0u);
        violen_ball_report_done(g);
    }
}

ROUTINE(violen_ball_swing_back) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        violen_ball_curve(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, TIMER, 3u);
    set_obj8(g, CURVE_PERIOD, 3u);
    set_a8(g, (obj8(g, OBJ_ATTR) & 0x40u) != 0u ? 0xFFu : 1u);
    set_obj8(g, CURVE_TURN, (uint8_t)g->a);
    violen_ball_set_curve_speed(g);
}

ROUTINE(violen_ball_fly_off) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj16(g, OBJ_X_SPEED, 0x0200u);
        set_obj16(g, OBJ_Y_SPEED, 0x0500u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        ball_anim(g, 0x13u);
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    move_brake_both(g);
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
    if ((g->a & 1u) != 0u) {
        draw_on_screen(g);
    }
}
