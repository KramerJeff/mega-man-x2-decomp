#include "helpers.h"

#define ENDING_TIMER 0x33u
#define TIMER 0x34u
#define FLASH_TIMER 0x35u
#define PALETTE 0x36u
#define LOW_STAGE 0x37u
#define BITING 0x38u
#define STRUGGLES 0x39u
#define THROWN 0x3Au
#define UNDER_WATER 0x3Cu
#define WAS_UNDER_WATER 0x3Du
#define LAST_ATTACK 0x3Eu
#define LOADING_FLAG 0x0040u
#define MIRROR 0x40u
#define GROUP_MIRROR 0x4000u
#define EATING (WRAM_SCENE_VARS + 1u)
#define DRILL_OFF (WRAM_SCENE_VARS + 2u)
#define SWALLOWED (WRAM_SCENE_VARS + 3u)
#define SURFACE_SCROLL (WRAM_SCENE_VARS + 4u)
#define SURFACE_WAVE 0x6B00u
#define BODY_SET 98u
#define DRILL_SET 99u
#define SHOTS_START 0x10D8u
#define SHOTS_END 0x1318u
#define PLAYER_OBJECT 0x09D8u
#define SHAKE_LAYER_TIMER 0x1EAAu

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, TIMER, -1);
    return obj8(g, TIMER) == 0u;
}

static bool animation_ended(Game *g) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

static bool on_floor(Game *g) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & 4u);
    return (uint8_t)g->a != 0u;
}

static bool mirrored_group(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static void hitbox(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)table);
}

static void apply_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, PALETTE)));
}

static void drop_palette_flicker(Game *g) {
    set_obj8(g, PALETTE, (uint8_t)(obj8(g, PALETTE) & 0xFDu));
}

static void face_hit_side(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~MIRROR) | ram8(g, WRAM_HIT_SIDE)));
}

static void stop_eating(Game *g) {
    set_ram8(g, EATING, 0u);
}

static void fire_as_is(Game *g, uint8_t kind, uint16_t across, uint16_t down) {
    set_ram8(g, 0x0000u, kind);
    set_ram16(g, 0x0002u, across);
    set_ram16(g, 0x0004u, down);
    spawn_wheel_gator_shot(g);
}

static void fire(Game *g, uint8_t kind, uint16_t across, uint16_t down) {
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    set_a8(g, obj8(g, OBJ_ATTR));
    fire_as_is(g, kind, across, down);
}

static void defeated(Game *g) {
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
        set_a8(g, 0xFFu);
        set_ram8(g, WRAM_WEAPON_ENERGY + 6u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
    } else {
        play_boss_music(g);
        set_a8(g, 0x80u);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x80u));
    }
    remove_object(g);
}

ROUTINE(update_wheel_gator) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    set_a8(g, (uint8_t)g->x);
    if (g->x == 0u) {
        wheel_gator_run(g);
    }
}

ROUTINE(wheel_gator_run) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: wheel_gator_enter(g); break;
    case 2u: wheel_gator_fight(g); break;
    case 4u: wheel_gator_die(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: wheel_gator_check_beaten(g); break;
    case 2u: wheel_gator_load(g); break;
    case 4u: wheel_gator_arrive(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_check_beaten) {
    check_stage_12(g);
    if (!g->z) {
        if (ram8(g, WRAM_WHEEL_GATOR_READY) < 0x80u) {
            return;
        }
        if ((ram8(g, WRAM_WEAPON_ENERGY + 6u) & 0x40u) != 0u) {
            defeated(g);
            return;
        }
    }
    player_enter_door(g);
    set_a8(g, 0x5Cu);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    set_a8(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    check_stage_12(g);
    if (!g->z) {
        set_a8(g, 1u);
        set_ram8(g, WRAM_SECTION_DATA, 1u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(wheel_gator_load) {
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, UNDER_WATER, 0u);
    set_obj8(g, WAS_UNDER_WATER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, LOW_STAGE, 0u);
    set_ram8(g, DRILL_OFF, 0u);
    set_obj8(g, LAST_ATTACK, 0u);
    set_a8(g, 8u);
    if (ram8(g, WRAM_STAGE) != 8u) {
        set_obj8(g, LOW_STAGE, 8u);
    }
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x00B8u));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_Y));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00F0u));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WHEEL_GATOR_LOAD_TILE_SET);
    hitbox(g, WHEEL_GATOR_LOAD_HITBOX);
    g->a = (uint16_t)WHEEL_GATOR_LOAD_HITBOX;
    wheel_gator_arrive(g);
}

ROUTINE(wheel_gator_arrive) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wheel_gator_arrive_start(g); break;
    case 2u: wheel_gator_arrive_rise(g); break;
    case 4u: wheel_gator_arrive_fall(g); break;
    case 6u: wheel_gator_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(wheel_gator_arrive_start) {
    next_step(g, 2u);
    start_anim(g, 5u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    wheel_gator_arrive_rise(g);
}

ROUTINE(wheel_gator_arrive_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        next_step(g, 4u);
        start_anim(g, 7u);
    }
    wheel_gator_check_splash(g);
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_arrive_fall) {
    move_fall(g);
    wheel_gator_collide(g);
    if (on_floor(g)) {
        sound(g, 0x14u);
        fire(g, 0u, 0u, 0u);
        next_step(g, 6u);
        start_anim(g, 9u);
        set_obj8(g, TIMER, 0x3Cu);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_fill_health) {
    if (!timer_ran_out(g)) {
        wheel_gator_step_anim(g);
        return;
    }
    set_obj8(g, TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        sound(g, 0x15u);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    player_leave_door(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
    }
    wheel_gator_step_anim(g);
}

static void start_dying(Game *g) {
    face_hit_side(g);
    set_obj8(g, OBJ_STATE, 4u);
    go_sub_state(g, 0u);
    drop_palette_flicker(g);
    wheel_gator_set_body_sprites(g);
    set_a8(g, 1u);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 1u);
    set_ram8(g, SHAKE_LAYER_TIMER, 0u);
    set_obj8(g, ENDING_TIMER, 0u);
    wheel_gator_let_go(g);
    player_enter_door(g);
    stop_eating(g);
    start_anim(g, 0x0Au);
    draw_on_screen(g);
}

ROUTINE(wheel_gator_fight) {
    end_if_player_dead(g);
    apply_palette(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: wheel_gator_choose(g); break;
    case 0x2u: wheel_gator_pulled(g); break;
    case 0x4u: wheel_gator_dive(g); break;
    case 0x6u: wheel_gator_bite(g); break;
    case 0x8u: wheel_gator_hidden_wheel(g); break;
    case 0xAu: wheel_gator_throw(g); break;
    case 0xCu: wheel_gator_drill(g); break;
    case 0xEu: wheel_gator_catch(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    set_a8(g, obj8(g, OBJ_SUB_STATE) == 0x0Eu ? 0x10u : 0x0Fu);
    g->x = obj8(g, FLASH_TIMER);
    if (g->x != 0u) {
        set_a8(g, 5u);
    }
    set_obj8(g, OBJ_WEAKNESS, (uint8_t)g->a);
    take_shot_hits(g);
    if (!g->z) {
        sound(g, 0x21u);
        set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
        if ((uint8_t)g->a == 0u) {
            start_dying(g);
            return;
        }
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, ram8(g, WRAM_HIT_SHOT_TYPE));
        if ((uint8_t)g->a == 0x0Cu || (uint8_t)g->a == 0x15u) {
            face_hit_side(g);
            set_a8(g, 2u);
            go_sub_state(g, 2u);
        }
    }
    wheel_gator_flash_hit(g);
    draw_on_screen(g);
}

ROUTINE(wheel_gator_choose) {
    set_obj8(g, OBJ_DAMAGE, 3u);
    bool catching = ram8(g, WRAM_PLAYER_SHOT_COUNT) != 0u && ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF) == 0u;
    for (;;) {
        if (catching) {
            set_a8(g, 0x0Eu);
        } else {
            set_ram8(g, 0x0000u, 0u);
            uint8_t weak = obj8(g, LOW_STAGE);
            bool hard = weak != 0u;
            if (!hard) {
                weak = obj8(g, OBJ_HEALTH) & 0x7Fu;
                hard = (uint8_t)(weak - 0x10u) >= 0x80u;
            }
            if (hard) {
                set_ram8(g, 0x0037u, weak);
                set_ram8(g, 0x0000u, 0x10u);
            }
            random(g);
            g->x = (uint8_t)((g->a & 0x0Fu) + ram8(g, 0x0000u));
            set_a8(g, rom8(g, WHEEL_GATOR_CHOOSE_SUB_STATE + g->x));
        }
        go_sub_state(g, (uint8_t)g->a);
        if ((uint8_t)g->a != obj8(g, LAST_ATTACK)) {
            break;
        }
        catching = false;
    }
    set_obj8(g, LAST_ATTACK, (uint8_t)g->a);
    hitbox(g, WHEEL_GATOR_LOAD_HITBOX);
    g->a = (uint16_t)WHEEL_GATOR_LOAD_HITBOX;
}

ROUTINE(wheel_gator_pulled) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wheel_gator_pulled_start(g); break;
    case 2u: wheel_gator_pulled_fly(g); break;
    case 4u: wheel_gator_pulled_land(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_pulled_start) {
    set_obj8(g, OBJ_DAMAGE, 3u);
    drop_palette_flicker(g);
    next_step(g, 2u);
    wheel_gator_set_body_sprites(g);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    wheel_gator_let_go(g);
    stop_eating(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    if (negative16((uint32_t)obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X))) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
    }
    set_obj16(g, OBJ_X_SPEED, mirrored_group(g) ? 0xFF00u : 0x0100u);
    g->a = 0x0221u;
    set_obj16(g, OBJ_Y_SPEED, 0x0221u);
    start_anim(g, 0x0Au);
    wheel_gator_pulled_fly(g);
}

ROUTINE(wheel_gator_pulled_fly) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    move_fall(g);
    wheel_gator_collide(g);
    if (on_floor(g)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        next_step(g, 4u);
    } else {
        set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & 3u);
        if ((uint8_t)g->a != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
        }
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_pulled_land) {
    if (animation_ended(g)) {
        set_a8(g, 4u);
        go_sub_state(g, 4u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_dive) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wheel_gator_dive_start(g); break;
    case 2u: wheel_gator_dive_splash(g); break;
    case 4u: wheel_gator_dive_sink(g); break;
    case 6u: wheel_gator_dive_choose(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_dive_start) {
    next_step(g, 2u);
    start_anim(g, 4u);
    add_ram8(g, WRAM_SCENE_VARS, 1);
    wheel_gator_face_player(g);
    wheel_gator_dive_splash(g);
}

ROUTINE(wheel_gator_dive_splash) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 4u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFEC0u);
        sound(g, 0x14u);
        fire(g, 0u, 0xFFF0u, 0u);
        set_obj8(g, TIMER, 0xE0u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_dive_sink) {
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    move_object(g);
    if (timer_ran_out(g)) {
        fire(g, 0x0Cu, 0u, 0u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        next_step(g, 6u);
    }
}

ROUTINE(wheel_gator_dive_choose) {
    set_a8(g, ram8(g, WRAM_SCENE_VARS));
    if (ram8(g, WRAM_SCENE_VARS) != 0u) {
        return;
    }
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    bool below = negative16((uint32_t)g->a - ram16(g, WRAM_PLAYER_Y));
    if (!below) {
        g->a = ram16(g, WRAM_PLAYER_TERRAIN_TOUCH) & 3u;
    }
    set_a8(g, !below && g->a != 0u ? 8u : 6u);
    go_sub_state(g, (uint8_t)g->a);
}

ROUTINE(wheel_gator_bite) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: wheel_gator_bite_start(g); break;
    case 0x2u: wheel_gator_bite_rise(g); break;
    case 0x4u: wheel_gator_bite_fall(g); break;
    case 0x6u: wheel_gator_bite_drag_down(g); break;
    case 0x8u: wheel_gator_bite_hold(g); break;
    case 0xAu: wheel_gator_bite_release(g); break;
    case 0xCu: wheel_gator_bite_return(g); break;
    default: break;
    }
}

static void surface_from_below(Game *g, uint16_t x) {
    set_obj16(g, OBJ_X, x);
}

static void leap(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    hitbox(g, WHEEL_GATOR_BITE_START_HITBOX);
    g->a = (uint16_t)WHEEL_GATOR_BITE_START_HITBOX;
}

ROUTINE(wheel_gator_bite_start) {
    next_step(g, 2u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    surface_from_below(g, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0100u));
    leap(g);
    set_obj8(g, BITING, 0u);
    wheel_gator_bite_rise(g);
}

static void try_grab(Game *g) {
    set_a8(g, ram8(g, WRAM_PLAYER_HURT_OFF));
    if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    hitbox(g, WHEEL_GATOR_BITE_RISE_HITBOX);
    g->x = PLAYER_OBJECT;
    g->y &= 0xFFu;
    check_overlap(g);
    hitbox(g, WHEEL_GATOR_BITE_START_HITBOX);
    g->x &= 0xFFu;
    if (!g->c) {
        return;
    }
    set_obj8(g, BITING, 1u);
    sound(g, 0x70u);
    add_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 1);
    player_freeze_hurt(g);
    start_anim(g, 6u);
    add_ram8(g, EATING, 1);
}

static void carry_if_biting(Game *g) {
    set_a8(g, obj8(g, BITING));
    if (obj8(g, BITING) != 0u) {
        wheel_gator_carry_player(g);
    }
}

ROUTINE(wheel_gator_bite_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        next_step(g, 4u);
        set_a8(g, obj8(g, BITING));
        if (obj8(g, BITING) == 0u) {
            start_anim(g, 7u);
        }
    } else if (obj8(g, BITING) == 0u) {
        try_grab(g);
    }
    carry_if_biting(g);
    wheel_gator_check_splash(g);
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_bite_fall) {
    move_fall(g);
    wheel_gator_collide(g);
    if (on_floor(g)) {
        sound(g, 0x14u);
        fire(g, 0u, 0u, 0u);
        set_a8(g, obj8(g, BITING));
        if (obj8(g, BITING) != 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
            next_step(g, 6u);
            carry_if_biting(g);
        } else {
            go_sub_state(g, 0u);
        }
    } else {
        if (obj8(g, BITING) == 0u) {
            try_grab(g);
        }
        carry_if_biting(g);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_bite_drag_down) {
    move_object(g);
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00E0u);
    if (negative16((uint32_t)g->a - obj16(g, OBJ_Y))) {
        next_step(g, 8u);
        set_obj8(g, STRUGGLES, 0u);
        set_obj8(g, TIMER, 0x50u);
    }
    wheel_gator_carry_player(g);
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_bite_hold) {
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 1u);
    if (timer_ran_out(g)) {
        set_obj8(g, TIMER, 0x40u);
        set_ram8(g, WRAM_PLAYER_DAMAGE, 1u);
        damage_player_knockback(g);
    }
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a != 0u) {
        set_a8(g, obj8(g, TIMER));
        if (obj8(g, TIMER) == 0x26u) {
            add_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 1);
            player_freeze_hurt(g);
        }
        if ((ram16(g, WRAM_PLAYER_PAD_PRESSED_COPY) & 0x0300u) != 0u) {
            set_ram16(g, WRAM_PLAYER_FACING, (uint16_t)(ram16(g, WRAM_PLAYER_FACING) ^ MIRROR));
        }
        g->a = ram16(g, WRAM_PLAYER_PAD_PRESSED_COPY) & 0xCFF0u;
        if (g->a != 0u) {
            set_obj16(g, STRUGGLES, (uint16_t)(obj16(g, STRUGGLES) + 1u));
        }
        set_a8(g, obj8(g, STRUGGLES));
        if ((uint8_t)(obj8(g, STRUGGLES) - 0x24u) < 0x80u) {
            next_step(g, 0x0Au);
            player_freeze_hurt(g);
        }
    }
    wheel_gator_carry_player(g);
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_bite_release) {
    add_ram16(g, WRAM_PLAYER_Y, -1);
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00B8u);
    if (negative16((uint32_t)g->a - ram16(g, WRAM_PLAYER_Y))) {
        return;
    }
    next_step(g, 0x0Cu);
    set_obj8(g, BITING, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    wheel_gator_let_go(g);
    stop_eating(g);
    set_obj8(g, TIMER, 0x60u);
    wheel_gator_bite_return(g);
}

ROUTINE(wheel_gator_bite_return) {
    if (!timer_ran_out(g)) {
        return;
    }
    next_step(g, 2u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    surface_from_below(g, (uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x0060u));
    uint16_t on_screen = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0xFFE0u);
    if (on_screen >= 0x00C0u) {
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x00C0u));
    }
    leap(g);
}

ROUTINE(wheel_gator_hidden_wheel) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wheel_gator_hidden_wheel_start(g); break;
    case 2u: wheel_gator_hidden_wheel_wait(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_hidden_wheel_start) {
    next_step(g, 2u);
    fire_as_is(g, 2u, 0u, 0u);
    set_a8(g, 0x70u);
    set_obj8(g, TIMER, 0x70u);
}

ROUTINE(wheel_gator_hidden_wheel_wait) {
    if (timer_ran_out(g)) {
        set_a8(g, 6u);
        go_sub_state(g, 6u);
    }
}

ROUTINE(wheel_gator_throw) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wheel_gator_throw_start(g); break;
    case 2u: wheel_gator_throw_wheels(g); break;
    case 4u: wheel_gator_throw_end(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_throw_start) {
    next_step(g, 2u);
    start_anim(g, 0u);
    random(g);
    set_obj8(g, TIMER, (uint8_t)(((g->a & 3u) + 2u) & 0xFEu));
    set_obj8(g, THROWN, 0u);
    wheel_gator_throw_wheels(g);
}

ROUTINE(wheel_gator_throw_wheels) {
    wheel_gator_face_player(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        uint8_t odd = obj8(g, THROWN) & 1u;
        fire(g, (uint8_t)(odd * 2u + 4u), odd != 0u ? 0xFFF0u : 0u, 0u);
        add_obj8(g, THROWN, 1);
        set_a8(g, obj8(g, THROWN));
        if (obj8(g, THROWN) == obj8(g, TIMER)) {
            set_obj8(g, TIMER, 0x3Cu);
            next_step(g, 4u);
        }
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_throw_end) {
    if (timer_ran_out(g)) {
        go_sub_state(g, 0u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_drill) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: wheel_gator_drill_start(g); break;
    case 0x02u: wheel_gator_drill_rise(g); break;
    case 0x04u: wheel_gator_drill_line_up(g); break;
    case 0x06u: wheel_gator_drill_curl(g); break;
    case 0x08u: wheel_gator_drill_fly(g); break;
    case 0x0Au: wheel_gator_drill_wall(g); break;
    case 0x0Cu: wheel_gator_drill_uncurl(g); break;
    case 0x0Eu: wheel_gator_drill_fall(g); break;
    case 0x10u: wheel_gator_drill_land(g); break;
    default: break;
    }
}

ROUTINE(wheel_gator_drill_start) {
    start_anim(g, 8u);
    set_a8(g, ram8(g, DRILL_OFF));
    if (ram8(g, DRILL_OFF) != 0u) {
        return;
    }
    next_step(g, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0640u);
    hitbox(g, WHEEL_GATOR_BITE_START_HITBOX);
    wheel_gator_face_player(g);
    uint16_t reach = mirrored_group(g) ? 0x0038u : 0xFFC8u;
    g->a = (uint16_t)(reach + obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0xFFF0u);
    if (g->a >= 0x00E0u) {
        g->a = (uint16_t)(obj16(g, OBJ_ATTR) ^ MIRROR);
        set_obj16(g, OBJ_ATTR, g->a);
    }
}

ROUTINE(wheel_gator_drill_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        next_step(g, 4u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_drill_line_up) {
    move_fall(g);
    g->a = (uint16_t)(obj16(g, OBJ_Y) - 0x00B8u);
    bool stop = !negative16((uint32_t)g->a - ram16(g, WRAM_CAMERA_Y));
    if (!stop) {
        g->a = obj16(g, OBJ_Y);
        stop = !negative16((uint32_t)g->a - ram16(g, WRAM_PLAYER_Y));
    }
    if (stop) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        hitbox(g, WHEEL_GATOR_DRILL_LINE_UP_HITBOX);
        g->a = (uint16_t)WHEEL_GATOR_DRILL_LINE_UP_HITBOX;
        next_step(g, 6u);
    }
    wheel_gator_step_anim(g);
}

static void swap_sprites(Game *g, uint8_t set, uint8_t group, uint8_t sprite_set) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + set)));
    set_obj8(g, OBJ_GROUP, group);
    set_a8(g, sprite_set);
    set_obj8(g, OBJ_SPRITE_SET, sprite_set);
}

ROUTINE(wheel_gator_drill_curl) {
    if (!animation_ended(g)) {
        wheel_gator_step_anim(g);
        return;
    }
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    next_step(g, 8u);
    set_obj16(g, OBJ_X_SPEED, mirrored_group(g) ? 0x0380u : 0xFC80u);
    swap_sprites(g, DRILL_SET, 0x63u, 0x62u);
    start_anim(g, 0u);
    load_frame_tiles(g);
}

static void spin_drill(Game *g) {
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) == 0u) {
        wheel_gator_step_anim(g);
    }
    load_frame_tiles(g);
}

ROUTINE(wheel_gator_drill_fly) {
    move_object(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        sound(g, 0x71u);
    }
    set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_ATTR) & MIRROR) != 0u ? 0x25u : 0xDBu);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    uint8_t tile = (uint8_t)g->a;
    if (tile != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        if (tile != 0x3Eu) {
            set_obj8(g, TIMER, 0x3Cu);
            next_step(g, 0x0Au);
        } else {
            next_step(g, 0x0Cu);
        }
    }
    spin_drill(g);
}

ROUTINE(wheel_gator_drill_wall) {
    if (timer_ran_out(g)) {
        next_step(g, 0x0Cu);
        wheel_gator_break_wall(g);
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 3u);
    if ((uint8_t)g->a == 0u) {
        sound(g, 0x72u);
        spawn_wheel_gator_sparks(g);
    }
    spin_drill(g);
}

ROUTINE(wheel_gator_drill_uncurl) {
    next_step(g, 0x0Eu);
    wheel_gator_set_body_sprites(g);
    start_anim(g, 0x10u);
    wheel_gator_drill_fall(g);
}

ROUTINE(wheel_gator_drill_fall) {
    move_fall(g);
    wheel_gator_collide(g);
    if (on_floor(g)) {
        next_step(g, 0x10u);
        start_anim(g, 0x11u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_drill_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        go_sub_state(g, 0u);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_catch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: wheel_gator_catch_start(g); break;
    case 0x2u: wheel_gator_catch_open(g); break;
    case 0x4u: wheel_gator_catch_wait(g); break;
    case 0x6u: wheel_gator_catch_swallow(g); break;
    case 0x8u: wheel_gator_catch_chew(g); break;
    case 0xAu: wheel_gator_catch_spit(g); break;
    case 0xCu: wheel_gator_catch_end(g); break;
    default: break;
    }
}

static void flicker_and_step(Game *g) {
    wheel_gator_flicker_colours(g);
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_catch_start) {
    next_step(g, 2u);
    start_anim(g, 1u);
    wheel_gator_face_player(g);
    wheel_gator_catch_open(g);
}

ROUTINE(wheel_gator_catch_open) {
    if (animation_ended(g)) {
        next_step(g, 4u);
        set_obj8(g, TIMER, 0x3Cu);
    }
    flicker_and_step(g);
}

static bool caught_a_shot(Game *g) {
    for (uint16_t shot = SHOTS_START; shot < SHOTS_END; shot = (uint16_t)(shot + 0x40u)) {
        g->x = shot;
        set_a8(g, ram8(g, shot + OBJ_ACTIVE));
        if ((uint8_t)g->a == 0u) {
            continue;
        }
        set_a8(g, ram8(g, shot + 0x30u));
        if ((uint8_t)g->a != 0u) {
            continue;
        }
        check_overlap(g);
        if (g->c) {
            return true;
        }
    }
    g->x = SHOTS_END;
    return false;
}

ROUTINE(wheel_gator_catch_wait) {
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) >= 0x80u) {
        next_step(g, 0x0Cu);
        start_anim(g, 2u);
        set_obj8(g, TIMER, 4u);
        flicker_and_step(g);
        return;
    }
    wheel_gator_face_player(g);
    set_obj8(g, OBJ_WEAKNESS, 5u);
    hitbox(g, WHEEL_GATOR_CATCH_WAIT_HITBOX);
    g->y &= 0xFFu;
    bool caught = caught_a_shot(g);
    g->x &= 0xFFu;
    if (caught) {
        take_shot_hits(g);
        set_a8(g, ram8(g, WRAM_HIT_SHOT_TYPE));
        set_ram8(g, SWALLOWED, (uint8_t)g->a);
        next_step(g, 6u);
        start_anim(g, 2u);
    }
    flicker_and_step(g);
}

ROUTINE(wheel_gator_catch_swallow) {
    hitbox(g, WHEEL_GATOR_CATCH_SWALLOW_HITBOX);
    g->a = (uint16_t)WHEEL_GATOR_CATCH_SWALLOW_HITBOX;
    set_obj8(g, OBJ_WEAKNESS, 0x10u);
    if (animation_ended(g)) {
        next_step(g, 8u);
        start_anim(g, 3u);
    }
    flicker_and_step(g);
}

ROUTINE(wheel_gator_catch_chew) {
    if (animation_ended(g)) {
        g->x = ram8(g, SWALLOWED);
        set_a8(g, rom8(g, WHEEL_GATOR_CATCH_CHEW_DATA + g->x));
        if ((uint8_t)g->a == 0u) {
            drop_palette_flicker(g);
            go_sub_state(g, 0u);
            wheel_gator_step_anim(g);
            return;
        }
        next_step(g, 0x0Au);
        start_anim(g, 1u);
        set_obj8(g, TIMER, 1u);
        set_obj8(g, THROWN, 0u);
    }
    flicker_and_step(g);
}

static void spit(Game *g) {
    wheel_gator_face_player(g);
    if (!timer_ran_out(g)) {
        return;
    }
    set_obj8(g, TIMER, 0x28u);
    add_obj8(g, THROWN, 1);
    set_a8(g, obj8(g, THROWN));
    if ((uint8_t)(obj8(g, THROWN) - 5u) < 0x80u) {
        next_step(g, 0x0Cu);
        start_anim(g, 2u);
        return;
    }
    random(g);
    uint16_t kind = (uint16_t)((g->a & 2u) + 8u);
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    set_ram16(g, 0x0000u, kind);
    set_ram16(g, 0x0002u, 0xFFE0u);
    set_ram16(g, 0x0004u, 0u);
    set_a8(g, obj8(g, OBJ_ATTR));
    spawn_wheel_gator_shot(g);
    sound(g, 0x13u);
}

ROUTINE(wheel_gator_catch_spit) {
    if (animation_ended(g)) {
        spit(g);
    }
    flicker_and_step(g);
}

ROUTINE(wheel_gator_catch_end) {
    if (animation_ended(g)) {
        drop_palette_flicker(g);
        go_sub_state(g, 0u);
    } else {
        wheel_gator_flicker_colours(g);
    }
    wheel_gator_step_anim(g);
}

ROUTINE(wheel_gator_die) {
    apply_palette(g);
    set_a8(g, obj8(g, ENDING_TIMER));
    if (obj8(g, ENDING_TIMER) < 0x80u) {
        wheel_gator_step_anim(g);
        boss_explode(g);
        return;
    }
    defeated(g);
}

ROUTINE(wheel_gator_flash_hit) {
    set_a8(g, obj8(g, FLASH_TIMER));
    if (obj8(g, FLASH_TIMER) == 0u) {
        return;
    }
    apply_palette(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    add_obj8(g, FLASH_TIMER, -1);
    if (obj8(g, FLASH_TIMER) == 0u) {
        apply_palette(g);
    }
}

ROUTINE(spawn_wheel_gator_shot) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x1Fu);
        set_ram8(g, shot + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram8(g, shot + OBJ_ATTR, ram8(g, 0x0006u));
        uint16_t across = ram16(g, 0x0002u);
        if (mirrored_group(g)) {
            across = (uint16_t)(0u - across);
        }
        set_ram16(g, shot + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
        g->a = (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u));
        set_ram16(g, shot + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_wheel_gator_sparks) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t spark = g->x;
        add_ram8(g, spark + OBJ_ACTIVE, 1);
        set_ram8(g, spark + OBJ_TYPE, 0x37u);
        set_ram8(g, spark + OBJ_PARAM, 0x10u);
        set_ram8(g, spark + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 5u));
        set_ram8(g, spark + OBJ_SPAWN_FLAG, 0u);
        random(g);
        uint16_t across = g->a & 0x03FFu;
        uint16_t from = 0xFFDDu;
        if (mirrored_group(g)) {
            across = (uint16_t)(0u - across);
            from = 0x0023u;
        }
        set_ram16(g, spark + OBJ_X_SPEED, across);
        set_ram16(g, spark + OBJ_X, (uint16_t)(from + obj16(g, OBJ_X)));
        set_ram16(g, spark + OBJ_Y, obj16(g, OBJ_Y));
        random(g);
        g->a = (uint16_t)((g->a & 0x07FFu) - 0x0400u);
        set_ram16(g, spark + OBJ_Y_SPEED, g->a);
        set_ram8(g, spark + OBJ_X_ACCEL, 0u);
        set_a8(g, 0x40u);
        set_ram8(g, spark + OBJ_Y_ACCEL, 0x40u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(wheel_gator_carry_player) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + 0xFFE6u);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

ROUTINE(wheel_gator_collide) {
    collide_terrain(g);
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00B5u);
    if (negative16((uint32_t)g->a - obj16(g, OBJ_Y))) {
        set_obj8(g, OBJ_TERRAIN_TOUCH, (uint8_t)(obj8(g, OBJ_TERRAIN_TOUCH) | 4u));
        set_a8(g, 4u);
    }
}

ROUTINE(wheel_gator_face_player) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    is_facing_player(g);
    if (!g->c) {
        set_a8(g, obj8(g, OBJ_ATTR) ^ MIRROR);
        set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(wheel_gator_break_wall) {
    bool mirrored = mirrored_group(g);
    set_ram16(g, 0x0008u, mirrored ? 0x0002u : 0u);
    set_ram16(g, 0x0000u, (uint16_t)((mirrored ? 0x0028u : 0xFFD8u) + obj16(g, OBJ_X)));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    uint16_t dp = g->dp;
    g->dp = 0u;
    g->a = 0u;
    block_address_front_long(g);
    uint32_t block = WRAM_BLOCK_MAP + g->x;
    set_ram16(g, 0x0006u, ram16(g, block));
    uint16_t height = ram16(g, 0x0002u);
    uint16_t top = ram16(g, WRAM_CAMERA_Y);
    uint16_t row = (uint16_t)(height - top - 0x0010u - (height >= top ? 0u : 1u));
    set_ram16(g, 0x0004u, (uint16_t)(((row & 0xFFF0u) >> 2) + ram16(g, 0x0008u)));
    if ((ram16(g, WRAM_STAGE) & 0x00FFu) != 8u) {
        set_ram16(g, 0x0004u, (uint16_t)(ram16(g, 0x0004u) + 0x002Cu));
    }
    g->y = ram16(g, 0x0004u);
    g->a = rom16(g, WHEEL_GATOR_BREAK_WALL_BLOCK_MAP + g->y);
    set_ram16(g, block, g->a);
    redraw_front_block_long(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = dp;
}

ROUTINE(wheel_gator_flicker_colours) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 1u);
    if ((uint8_t)g->a != 0u) {
        set_a8(g, obj8(g, PALETTE) ^ 2u);
        set_obj8(g, PALETTE, (uint8_t)g->a);
    }
}

ROUTINE(wheel_gator_check_splash) {
    set_obj8(g, WAS_UNDER_WATER, obj8(g, UNDER_WATER));
    set_obj8(g, UNDER_WATER, 0u);
    wheel_gator_compare_surface(g);
    if (!g->c) {
        add_obj8(g, UNDER_WATER, 1);
    }
    set_a8(g, obj8(g, UNDER_WATER));
    if (obj8(g, UNDER_WATER) != obj8(g, WAS_UNDER_WATER)) {
        sound(g, 0x14u);
        fire(g, 0u, 0u, 0u);
    }
}

ROUTINE(wheel_gator_compare_surface) {
    uint8_t height = obj8(g, OBJ_Y);
    set_ram8(g, 0x0000u, height);
    g->y = height;
    g->x = (uint8_t)(((obj8(g, OBJ_X) >> 1) + ram8(g, SURFACE_SCROLL)) & 0x7Fu);
    uint8_t surface = (uint8_t)(reg_read8(g, SURFACE_WAVE + g->x) + 0xC0u);
    set_ram8(g, 0x0002u, surface);
    set_a8(g, (uint8_t)(surface - height));
    g->c = surface >= height;
}

ROUTINE(wheel_gator_set_body_sprites) {
    swap_sprites(g, BODY_SET, 0x62u, 0x61u);
}

ROUTINE(wheel_gator_step_anim) {
    step_anim(g);
}

ROUTINE(wheel_gator_let_go) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a != 0u) {
        player_release_grab(g);
    }
}
