#include "helpers.h"

#define TIMER 0x33u
#define HURT_TIMER 0x34u
#define FRONT_PARENT 0x34u
#define FLASH_PALETTE 0x35u
#define SHOT_COOLDOWN 0x36u
#define STARTLE_TIMER 0x37u
#define RESUME_SUB_STATE 0x38u
#define RESUME_STEP 0x39u
#define ENDING_STEP 0x39u
#define TANK_X (WRAM_BOSS_VARS + 64u)
#define TANK_PHASE (WRAM_BOSS_VARS + 68u)
#define ORDERED_GUN (WRAM_BOSS_VARS + 69u)
#define FRONT_POSE (WRAM_BOSS_VARS + 70u)
#define STARTLE_REQUEST (WRAM_BOSS_VARS + 71u)
#define GUN_LOST (WRAM_BOSS_VARS + 72u)
#define TANK_LANDED (WRAM_BOSS_VARS + 76u)
#define FRONT_FLAG (WRAM_BOSS_VARS + 77u)
#define BOSS_HEALTH_COPY (WRAM_BOSS_VARS + 78u)
#define SHAKE_LAYER_TIMER 0x1EAAu
#define LEVEL_Y 0x0139u

static void anim(Game *g, uint8_t number) {
    start_anim(g, number);
}

static void go(Game *g, uint8_t sub_state) {
    set_a8(g, sub_state);
    set_obj8(g, OBJ_SUB_STATE, sub_state);
}

static void begin_step(Game *g, uint8_t animation) {
    set_obj8(g, OBJ_STEP, 2u);
    anim(g, animation);
}

static bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void follow_tank(Game *g) {
    g->a = (uint16_t)(ram16(g, TANK_X) - 8u);
    set_obj16(g, OBJ_X, g->a);
}

static void resume(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, obj8(g, RESUME_SUB_STATE));
    set_a8(g, obj8(g, RESUME_STEP));
    set_obj8(g, OBJ_STEP, obj8(g, RESUME_STEP));
}

static void interrupt_for(Game *g, uint8_t sub_state) {
    set_obj8(g, RESUME_SUB_STATE, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, RESUME_STEP, obj8(g, OBJ_STEP));
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void begin_battle_frame(Game *g) {
    follow_tank(g);
    set_a8(g, ram8(g, STARTLE_REQUEST));
    if (ram8(g, STARTLE_REQUEST) != 0u && obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        interrupt_for(g, 0x0Au);
        set_a8(g, 0u);
        set_ram8(g, STARTLE_REQUEST, 0u);
    }
    if (obj8(g, SHOT_COOLDOWN) != 0u) {
        add_obj8(g, SHOT_COOLDOWN, -1);
    }
}

ROUTINE(update_serges_on_tank) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: serges_on_tank_body(g); break;
    case 2u: serges_front(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_body) {
    set_ram8(g, WRAM_PLAYER_ATTR, (uint8_t)(ram8(g, WRAM_PLAYER_ATTR) | 0x10u));
    set_a8(g, obj8(g, OBJ_HEALTH));
    set_ram8(g, BOSS_HEALTH_COPY, obj8(g, OBJ_HEALTH));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_on_tank_enter(g); break;
    case 2u: serges_on_tank_command(g); break;
    case 4u: serges_on_tank_fight(g); break;
    case 6u: serges_on_tank_beaten(g); break;
    case 8u: serges_on_tank_end(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: serges_on_tank_enter_begin(g); break;
    case 2u: serges_on_tank_enter_ride(g); break;
    case 4u: serges_on_tank_enter_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(serges_on_tank_enter_begin) {
    init_object(g);
    uint8_t attr = (uint8_t)(obj8(g, OBJ_ATTR) | 0x32u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, FLASH_PALETTE, attr & 0x0Eu);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_ram8(g, ORDERED_GUN, 0xFFu);
    set_ram8(g, FRONT_POSE, 0u);
    set_ram8(g, FRONT_FLAG, 0u);
    anim(g, 5u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_ON_TANK_ENTER_BEGIN_HITBOX);
    find_enemy_slot(g);
    uint16_t front = g->x;
    add_ram8(g, front + OBJ_ACTIVE, 1);
    set_ram8(g, front + OBJ_TYPE, 0x63u);
    set_ram8(g, front + OBJ_PARAM, 2u);
    set_ram16(g, front + FRONT_PARENT, g->dp);
    serges_on_tank_enter_ride(g);
}

ROUTINE(serges_on_tank_enter_ride) {
    set_a8(g, ram8(g, TANK_PHASE));
    if (ram8(g, TANK_PHASE) != 0u) {
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, TIMER, 0x3Cu);
        anim(g, 6u);
    }
    follow_tank(g);
    set_obj16(g, OBJ_Y, 0x0157u);
    step_anim(g);
}

ROUTINE(serges_on_tank_enter_fill_health) {
    if (timer_ran_out(g, TIMER)) {
        set_obj8(g, TIMER, 2u);
        uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
        set_a8(g, health);
        if (health != 0x20u) {
            set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
            play_sound_here(g, 0x15u);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_a8(g, 2u);
        set_ram8(g, TANK_PHASE, 2u);
        player_leave_door(g);
        set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
        if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
            set_a8(g, 0x1Bu);
            sound_play_song_long(g);
        }
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_command) {
    begin_battle_frame(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: serges_on_tank_command_choose(g); break;
    case 0x2u: serges_on_tank_flinch(g); break;
    case 0x4u: serges_on_tank_rise(g); break;
    case 0x6u: serges_on_tank_sink(g); break;
    case 0x8u: serges_on_tank_order_shot(g); break;
    case 0xAu: serges_on_tank_startled(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(serges_on_tank_command_choose) {
    set_a8(g, ram8(g, TANK_PHASE));
    if (ram8(g, TANK_PHASE) == 3u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_a8(g, 6u);
        set_ram8(g, FRONT_POSE, 6u);
        return;
    }
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    bool above = (g->a & 0x8000u) != 0u;
    g->a = (uint16_t)(obj16(g, OBJ_Y) - LEVEL_Y);
    if (!above) {
        go(g, g->a == 0u ? 8u : 4u);
    } else {
        go(g, (uint8_t)g->a == 0x5Au ? 8u : 6u);
    }
}

ROUTINE(serges_on_tank_rise) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_rise_begin(g); break;
    case 2u: serges_on_tank_move_step(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_rise_begin) {
    begin_step(g, 5u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj8(g, TIMER, 0x0Fu);
    serges_on_tank_move_step(g);
}

ROUTINE(serges_on_tank_move_step) {
    move_object(g);
    if (timer_ran_out(g, TIMER)) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        if (obj8(g, SHOT_COOLDOWN) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
        }
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_sink) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_sink_begin(g); break;
    case 2u: serges_on_tank_move_step(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_sink_begin) {
    begin_step(g, 5u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, TIMER, 0x0Fu);
}

ROUTINE(serges_on_tank_order_shot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_order_shot_begin(g); break;
    case 2u: serges_on_tank_order_shot_wait(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_order_shot_begin) {
    uint16_t height = (uint16_t)(obj16(g, OBJ_Y) - LEVEL_Y);
    bool done = height == 0u;
    uint8_t left = (uint8_t)height;
    uint8_t gun = 0u;
    while (!done) {
        gun++;
        left = (uint8_t)(left - 0x1Eu);
        done = left == 0u;
    }
    g->a = (uint16_t)((height & 0xFF00u) | gun);
    g->x = gun;
    g->y = gun;
    set_ram8(g, ORDERED_GUN, gun);
    set_a8(g, ram8(g, GUN_LOST + gun));
    if (ram8(g, GUN_LOST + gun) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, SHOT_COOLDOWN, 0x78u);
    set_obj8(g, TIMER, 0x3Cu);
    begin_step(g, 7u);
    set_a8(g, 2u);
    set_ram8(g, FRONT_POSE, 2u);
    serges_on_tank_order_shot_wait(g);
}

ROUTINE(serges_on_tank_order_shot_wait) {
    if (timer_ran_out(g, TIMER)) {
        go(g, 0u);
        set_ram8(g, FRONT_POSE, 0u);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_startled) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_startled_begin(g); break;
    case 2u: serges_on_tank_startled_wait(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_startled_begin) {
    set_obj8(g, STARTLE_TIMER, 0x3Cu);
    begin_step(g, 6u);
    serges_on_tank_startled_wait(g);
}

ROUTINE(serges_on_tank_startled_wait) {
    if (timer_ran_out(g, STARTLE_TIMER)) {
        resume(g);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_fight) {
    begin_battle_frame(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: serges_on_tank_fight_choose(g); break;
    case 0x2u: serges_on_tank_flinch(g); break;
    case 0x4u: serges_on_tank_rise(g); break;
    case 0x6u: serges_on_tank_sink(g); break;
    case 0x8u: serges_on_tank_shoot(g); break;
    default: break;
    }
    g->x = obj8(g, HURT_TIMER);
    set_a8(g, g->x != 0u ? 5u : 9u);
    set_obj8(g, OBJ_WEAKNESS, (uint8_t)g->a);
    end_if_player_dead(g);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        play_sound_here(g, 0x21u);
        set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
        if ((uint8_t)g->a == 0u) {
            set_a8(g, 1u);
            set_ram8(g, WRAM_BOSS_BEATEN, 1u);
            set_obj8(g, OBJ_STATE, 6u);
            set_obj8(g, ENDING_STEP, 0u);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, HURT_TIMER, 0x3Cu);
        set_a8(g, obj8(g, OBJ_SUB_STATE));
        if (obj8(g, OBJ_SUB_STATE) != 2u) {
            interrupt_for(g, 2u);
            set_a8(g, 2u);
        }
    }
    serges_on_tank_flash(g);
    draw_on_screen(g);
}

ROUTINE(serges_on_tank_fight_choose) {
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    bool above = (g->a & 0x8000u) != 0u;
    g->a = (uint16_t)(obj16(g, OBJ_Y) - LEVEL_Y);
    if (above) {
        go(g, g->a == 0u ? 6u : 4u);
    } else {
        go(g, (uint8_t)g->a == 0x5Au ? 4u : 6u);
    }
}

ROUTINE(serges_on_tank_flinch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_flinch_begin(g); break;
    case 2u: serges_on_tank_flinch_wait(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_flinch_begin) {
    begin_step(g, 8u);
    set_a8(g, 6u);
    set_ram8(g, FRONT_POSE, 6u);
    serges_on_tank_flinch_wait(g);
}

ROUTINE(serges_on_tank_flinch_wait) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        resume(g);
        set_a8(g, 4u);
        set_ram8(g, FRONT_POSE, 4u);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_shoot_begin(g); break;
    case 2u: serges_on_tank_shoot_wait(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_shoot_begin) {
    set_obj8(g, SHOT_COOLDOWN, 0x5Au);
    set_obj8(g, TIMER, 0x3Cu);
    begin_step(g, 9u);
    set_a8(g, 8u);
    set_ram8(g, FRONT_POSE, 8u);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x2Bu);
        set_ram8(g, shot + OBJ_PARAM, 8u);
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 3u));
        g->a = (uint16_t)(obj16(g, OBJ_Y) + 0x000Au);
        set_ram16(g, shot + OBJ_Y, g->a);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        play_sound_here(g, 0x74u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    serges_on_tank_shoot_wait(g);
}

ROUTINE(serges_on_tank_shoot_wait) {
    if (timer_ran_out(g, TIMER)) {
        go(g, 0u);
        set_a8(g, 4u);
        set_ram8(g, FRONT_POSE, 4u);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_beaten) {
    g->x = obj8(g, ENDING_STEP);
    switch (g->x) {
    case 0x0u: serges_on_tank_beaten_freeze(g); break;
    case 0x2u: serges_on_tank_beaten_speak(g); break;
    case 0x4u: serges_on_tank_beaten_wait_message(g); break;
    case 0x6u: serges_on_tank_beaten_break(g); break;
    case 0x8u: serges_on_tank_beaten_fall(g); break;
    case 0xAu: serges_on_tank_beaten_land(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(serges_on_tank_beaten_freeze) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_a8(g, 2u);
    set_obj8(g, ENDING_STEP, 2u);
    freeze_for_boss_death(g);
    set_ram8(g, SHAKE_LAYER_TIMER, 0u);
    set_obj8(g, TIMER, 0x3Cu);
    serges_on_tank_beaten_speak(g);
}

ROUTINE(serges_on_tank_beaten_speak) {
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) < 0x80u) {
        return;
    }
    unfreeze_after_boss_death(g);
    set_obj8(g, ENDING_STEP, 4u);
    set_ram8(g, SHAKE_LAYER_TIMER, 0x0Au);
    set_a8(g, 0x3Au);
    open_message_window(g);
}

ROUTINE(serges_on_tank_beaten_wait_message) {
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    if (ram8(g, WRAM_MESSAGE_STATE) < 0x80u) {
        set_a8(g, 6u);
        set_obj8(g, ENDING_STEP, 6u);
    }
}

ROUTINE(serges_on_tank_beaten_break) {
    spawn_explosion(g);
    set_ram8(g, 0x0000u, 0u);
    for (int i = 0; i < 3; i++) {
        g->y = 0x30u;
        spawn_debris_tinted(g);
    }
    set_obj8(g, OBJ_ATTR, 0x39u);
    g->y = 0x31u;
    spawn_debris_tinted(g);
    set_obj8(g, OBJ_ATTR, 0x3Bu);
    set_ram8(g, FRONT_POSE, 0x0Au);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, ENDING_STEP, 8u);
    anim(g, 8u);
    serges_on_tank_beaten_fall(g);
}

ROUTINE(serges_on_tank_beaten_fall) {
    move_fall(g);
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & 4u);
    if ((uint8_t)g->a != 0u) {
        set_a8(g, 0x0Au);
        set_obj8(g, ENDING_STEP, 0x0Au);
        set_ram8(g, TANK_LANDED, 0x0Au);
        set_obj8(g, TIMER, 0x28u);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_beaten_land) {
    if (timer_ran_out(g, TIMER)) {
        set_a8(g, 0x60u);
        g->x = 3u;
        g->y = 1u;
        start_shake_y_with(g);
        set_ram8(g, SHAKE_LAYER_TIMER, 0u);
        set_obj8(g, TIMER, 0u);
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, ENDING_STEP, 0u);
    }
    step_anim(g);
}

ROUTINE(serges_on_tank_end) {
    g->x = obj8(g, ENDING_STEP);
    switch (g->x) {
    case 0u: serges_on_tank_end_begin(g); break;
    case 2u: serges_on_tank_end_wait(g); break;
    default: break;
    }
}

ROUTINE(serges_on_tank_end_begin) {
    set_a8(g, 2u);
    set_obj8(g, ENDING_STEP, 2u);
    set_obj8(g, TIMER, 0u);
}

ROUTINE(serges_on_tank_end_wait) {
    if (obj8(g, TIMER) < 0x80u) {
        step_anim(g);
        boss_explode(g);
        return;
    }
    add_ram8(g, WRAM_STAGE_END, 1);
    set_a8(g, 2u);
    set_ram8(g, WRAM_FINAL_STAGE, 2u);
    remove_object(g);
}

ROUTINE(serges_front) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_front_start(g); break;
    case 2u: serges_front_run(g); break;
    case 4u: serges_front_nothing(g); break;
    default: break;
    }
}

ROUTINE(serges_front_start) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_FRONT_START_HITBOX);
    set_obj8(g, OBJ_LAYER, 0u);
    anim(g, 3u);
    serges_front_run(g);
}

ROUTINE(serges_front_run) {
    uint16_t parent = obj16(g, FRONT_PARENT);
    set_obj16(g, OBJ_X, ram16(g, (uint16_t)(parent + OBJ_X)));
    set_obj16(g, OBJ_Y, ram16(g, (uint16_t)(parent + OBJ_Y)));
    g->x = parent & 0xFFu;
    g->y &= 0xFFu;
    uint8_t pose = ram8(g, FRONT_POSE);
    set_a8(g, pose);
    if (pose != obj8(g, OBJ_SUB_STATE)) {
        set_obj8(g, OBJ_SUB_STATE, pose);
        set_obj8(g, OBJ_STEP, 0u);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: serges_front_pose_ride(g); break;
    case 0x2u: serges_front_pose_order(g); break;
    case 0x4u: serges_front_pose_fight(g); break;
    case 0x6u: serges_front_pose_flinch(g); break;
    case 0x8u: serges_front_pose_shoot(g); break;
    case 0xAu: serges_front_pose_beaten(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    draw_on_screen(g);
}

static void pose(Game *g, uint8_t animation) {
    set_a8(g, obj8(g, OBJ_STEP));
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        anim(g, animation);
    }
    step_anim(g);
}

ROUTINE(serges_front_pose_ride) {
    pose(g, 3u);
}

ROUTINE(serges_front_pose_order) {
    pose(g, 4u);
}

ROUTINE(serges_front_pose_fight) {
    pose(g, 0u);
}

ROUTINE(serges_front_pose_flinch) {
    pose(g, 1u);
}

ROUTINE(serges_front_pose_shoot) {
    pose(g, 2u);
}

ROUTINE(serges_front_pose_beaten) {
    pose(g, 0x1Au);
}

ROUTINE(serges_front_nothing) {
    (void)g;
}

ROUTINE(serges_on_tank_flash) {
    set_a8(g, obj8(g, HURT_TIMER));
    if (obj8(g, HURT_TIMER) == 0u) {
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FLASH_PALETTE)));
    if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    if (timer_ran_out(g, HURT_TIMER)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FLASH_PALETTE)));
    }
}
