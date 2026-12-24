#include "helpers.h"
#include "../enemy_shots/cx4.h"

#define SIDE 0x33u
#define TIMER 0x34u
#define FLASH 0x35u
#define FLAGS 0x36u
#define SCALE 0x37u
#define PRESSES 0x37u
#define MOSAIC_STEP 0x38u
#define INFECTION 0x39u
#define SCALE_HEIGHT 0x3Au
#define PRESSES_NEEDED 0x3Au
#define MAGNET_X 0x33u
#define MAGNET_Y 0x35u
#define MAGNET_TIME 0x37u
#define THROW_TIME 0x33u
#define TAIL_PHASE WRAM_SCENE_VARS + 2u
#define BLADES_READY WRAM_SCENE_VARS
#define MIRROR 0x40u
#define CEILING 0x80u
#define HELD 0x01u
#define HIDDEN 0x02u
#define TAIL_OFF 0x40u
#define GRABBED 0x80u

typedef enum {
    WAIT = 0x00,
    JUMP = 0x02,
    FALL = 0x04,
    SWITCH_SIDE = 0x06,
    TAIL_SHOTS = 0x08,
    BLADES = 0x0A,
    KNOCKED_BACK = 0x0C,
    LOSE_TAIL = 0x0E,
    GRAB = 0x10,
    TELEPORT = 0x12,
} Action;

static void set_action(Game *g, uint8_t action) {
    set_a8(g, action);
    centipede_set_action(g);
}

static void set_anims(Game *g, uint8_t animation) {
    set_a8(g, animation);
    centipede_set_anims(g);
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void set_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) | bits));
}

static void clear_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) & ~bits));
}

static bool mirrored(const Game *g) {
    return (obj8(g, SIDE) & MIRROR) != 0u;
}

static bool on_ceiling(const Game *g) {
    return (obj8(g, SIDE) & CEILING) != 0u;
}

static uint16_t ahead_x(const Game *g) {
    return (uint16_t)((mirrored(g) ? 0xFFE8u : 0x0018u) + obj16(g, OBJ_X));
}

static uint16_t ahead_y(const Game *g) {
    return (uint16_t)((on_ceiling(g) ? 0x002Bu : 0xFFD5u) + obj16(g, OBJ_Y));
}

static bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static uint8_t boss_attr(const Game *g) {
    return ram8(g, WRAM_SPRITE_SET_ATTR + 72u);
}

static void centred_sound(Game *g, uint8_t command) {
    play_sound_centred(g, command);
}

static void animate_and_carry(Game *g) {
    centipede_step_anim(g);
    centipede_carry_player(g);
}

static void claim_effect(Game *g, uint8_t type, uint8_t param) {
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, type);
    set_ram8(g, g->x + OBJ_PARAM, param);
}

static void set_tail_bits(Game *g, bool hidden) {
    uint16_t tail = obj16(g, OBJ_SPAWN_FLAG);
    uint8_t contact = ram8(g, (uint16_t)(tail + OBJ_CONTACT));
    contact = (uint8_t)(hidden ? contact | 0x40u : contact & ~0x40u);
    set_ram8(g, (uint16_t)(tail + OBJ_CONTACT), contact);
    g->x = (uint8_t)tail;
    g->y &= 0xFFu;
}

ROUTINE(update_magna_centipede) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0u: magna_centipede_body(g); break;
    case 2u: centipede_tail(g); break;
    case 4u: centipede_magnet_pull(g); break;
    case 6u: centipede_throw_player(g); break;
    default: break;
    }
}

ROUTINE(magna_centipede_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_intro(g); break;
    case 2u: centipede_fight(g); break;
    case 4u: centipede_remove(g); break;
    case 6u: centipede_defeated(g); break;
    default: break;
    }
}

ROUTINE(centipede_intro) {
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 12u) & 0x40u) != 0u) {
        add_ram8(g, WRAM_STAGE_END, 1);
        remove_object(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: centipede_intro_start(g); break;
    case 2u: centipede_intro_zoom_in(g); break;
    case 4u: centipede_intro_wait(g); break;
    case 6u: centipede_intro_pose(g); break;
    case 8u: centipede_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(centipede_intro_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x42u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj16(g, SCALE, 0x0808u);
    set_obj16(g, SCALE_HEIGHT, 0x0AD8u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CENTIPEDE_INTRO_START_TILE_SET);
    player_enter_door(g);
    set_a8(g, 0x5Bu);
    sound_upload_long(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    start_anim(g, 0u);
    play_sound_here(g, 0x70u);
    centipede_draw_scaled(g);
}

static void shrink_scale(Game *g) {
    set_obj16(g, SCALE_HEIGHT, (uint16_t)(obj16(g, SCALE_HEIGHT) + 0xFFACu));
    set_obj16(g, SCALE, (uint16_t)(obj16(g, SCALE) + 0xFFC4u));
}

ROUTINE(centipede_intro_zoom_in) {
    shrink_scale(g);
    if (obj16(g, SCALE) >= 0x0100u) {
        centipede_draw_scaled(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Fu);
    set_obj8(g, OBJ_WEAKNESS, 6u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FLAGS, 0u);
    set_obj8(g, SIDE, 0u);
    set_obj8(g, FLASH, 0u);
    set_obj8(g, INFECTION, 0u);
    set_ram8(g, TAIL_PHASE, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CENTIPEDE_INTRO_ZOOM_IN_HITBOX);
    set_obj16(g, OBJ_Y_ACCEL, 0x0060u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_GROUP, 0x3Cu);
    spawn_centipede_tail(g);
    set_anims(g, 0u);
}

ROUTINE(centipede_intro_wait) {
    if (timer_ran_out(g, OBJ_GROUP)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_anims(g, 8u);
    }
}

ROUTINE(centipede_intro_pose) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_GROUP, 2u);
        set_anims(g, 9u);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_fill_health) {
    if (!timer_ran_out(g, OBJ_GROUP)) {
        centipede_step_anim(g);
        return;
    }
    set_obj8(g, OBJ_GROUP, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        play_sound_here(g, 0x15u);
        centipede_step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_GROUP, 0x3Cu);
    set_obj8(g, OBJ_CONTACT, 0x14u);
    player_leave_door(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
    }
}

static void die(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((boss_attr(g) & 0x3Fu) | ram8(g, WRAM_HIT_SIDE)));
    play_centipede_hit_sound(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_ram8(g, WRAM_BOSS_BEATEN, 6u);
    set_obj8(g, OBJ_STATE, 6u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, SIDE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_MOSAIC, 0u);
    set_anims(g, 0x12u);
    if ((obj8(g, FLAGS) & TAIL_OFF) == 0u && ram8(g, TAIL_PHASE) == 0u) {
        spawn_centipede_tail_debris(g);
    }
    add_ram8(g, TAIL_PHASE, 1);
}

static void take_a_hit(Game *g) {
    set_obj8(g, FLASH, 0x5Au);
    play_centipede_hit_sound(g);
    set_obj8(g, OBJ_WEAKNESS, 0x05u);
    uint8_t shot = ram8(g, WRAM_HIT_SHOT_TYPE);
    if (ram8(g, TAIL_PHASE) == 0u && (shot == 0x1Bu || shot == 0x20u)) {
        set_ram8(g, WRAM_MOSAIC, 0u);
        set_action(g, LOSE_TAIL);
        set_obj8(g, FLASH, 0x78u);
        if ((obj8(g, FLAGS) & HELD) != 0u) {
            centipede_release_player(g);
        }
        if ((obj8(g, FLAGS) & TAIL_OFF) != 0u) {
            add_ram8(g, TAIL_PHASE, 1);
        }
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != BLADES && obj8(g, OBJ_SUB_STATE) != GRAB) {
        set_ram8(g, WRAM_MOSAIC, 0u);
        set_action(g, KNOCKED_BACK);
    }
}

ROUTINE(centipede_fight) {
    end_if_player_dead(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case WAIT: centipede_wait(g); break;
    case JUMP: centipede_jump(g); break;
    case FALL: centipede_fall(g); break;
    case SWITCH_SIDE: centipede_switch_side(g); break;
    case TAIL_SHOTS: centipede_tail_shots(g); break;
    case BLADES: centipede_blades(g); break;
    case KNOCKED_BACK: centipede_knocked_back(g); break;
    case LOSE_TAIL: centipede_lose_tail(g); break;
    case GRAB: centipede_grab(g); break;
    case TELEPORT: centipede_teleport(g); break;
    default: break;
    }
    collide_terrain(g);
    centipede_place_tail(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            die(g);
            return;
        }
        take_a_hit(g);
    }
    centipede_hurt_flash(g);
    if (obj8(g, OBJ_SUB_STATE) != GRAB && obj8(g, OBJ_SUB_STATE) != TELEPORT) {
        hurt_player_on_touch(g);
    }
    apply_centipede_infection(g);
    set_a8(g, obj8(g, OBJ_ATTR));
    centipede_set_attr(g);
    set_a8(g, obj8(g, FLAGS));
    if ((obj8(g, FLAGS) & HIDDEN) == 0u) {
        draw_on_screen(g);
    }
}

static void wait_then_choose(Game *g) {
    if (!timer_ran_out(g, OBJ_GROUP)) {
        if (!timer_ran_out(g, OBJ_CONTACT)) {
            return;
        }
        set_obj8(g, OBJ_CONTACT, 0x14u);
        uint8_t action = TAIL_SHOTS;
        if (ram8(g, TAIL_PHASE) == 0u) {
            uint8_t row = (obj8(g, OBJ_HEALTH) & 0x7Fu) < 0x10u ? 0x10u : 0u;
            set_ram8(g, 0x0000u, row);
            uint8_t chance = (uint8_t)(random8(g) & 0x0Fu);
            action = rom8(g, CENTIPEDE_WAIT_DATA + (uint8_t)(chance + row));
            if (action == GRAB && obj8(g, INFECTION) >= 4u) {
                action = TAIL_SHOTS;
            }
        }
        g->x = action;
        set_action(g, action);
        return;
    }
    set_obj8(g, OBJ_GROUP, 0x3Cu);
    uint16_t line = (uint16_t)((obj16(g, OBJ_Y) & 0xFF00u) + 0x00B0u);
    g->y = line >= ram16(g, WRAM_PLAYER_Y) ? 0x00u : 0x80u;
    g->x = ((g->y ^ obj8(g, SIDE)) & 0x80u) != 0u ? SWITCH_SIDE : JUMP;
    set_action(g, (uint8_t)g->x);
}

ROUTINE(centipede_wait) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_anims(g, 0u);
        return;
    }
    if (obj8(g, FLASH) != 0u) {
        set_obj8(g, TIMER, 0x1Eu);
        g->x = TELEPORT;
        set_action(g, TELEPORT);
        return;
    }
    wait_then_choose(g);
}

ROUTINE(centipede_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_jump_start(g); break;
    case 2u: centipede_jump_crouch(g); break;
    case 4u: centipede_jump_rise(g); break;
    default: break;
    }
}

ROUTINE(centipede_jump_start) {
    set_step(g, 2u);
    centipede_face_player(g);
    set_anims(g, 1u);
}

static void leap(Game *g, uint16_t x_speed, uint8_t animation) {
    set_obj16(g, OBJ_X_SPEED, x_speed);
    g->a = 0x0800u;
    centipede_set_y_speed(g);
    set_anims(g, animation);
}

ROUTINE(centipede_jump_crouch) {
    if (!animation_done(g)) {
        centipede_step_anim(g);
        return;
    }
    set_step(g, 4u);
    uint16_t speed = 0u;
    if (obj8(g, OBJ_CONTACT) != 0x14u) {
        speed = mirrored(g) ? 0x0400u : 0xFC00u;
    }
    leap(g, speed, 2u);
}

ROUTINE(centipede_jump_rise) {
    centipede_move_fall(g);
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        set_action(g, FALL);
    }
}

ROUTINE(centipede_fall) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_fall_start(g); break;
    case 2u: centipede_fall_step(g); break;
    case 4u: centipede_fall_land(g); break;
    default: break;
    }
}

ROUTINE(centipede_fall_start) {
    set_step(g, 2u);
    set_anims(g, 3u);
}

ROUTINE(centipede_fall_step) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        set_step(g, 4u);
        play_sound_here(g, 0x09u);
        set_anims(g, 4u);
        return;
    }
    centipede_move_fall(g);
    centipede_step_anim(g);
}

static void finish_move(Game *g) {
    if (animation_done(g)) {
        set_action(g, WAIT);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_fall_land) {
    if (animation_done(g)) {
        centipede_face_player(g);
        set_action(g, WAIT);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_switch_side) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_jump_start(g); break;
    case 2u: centipede_switch_side_crouch(g); break;
    case 4u: centipede_switch_side_rise(g); break;
    default: break;
    }
}

ROUTINE(centipede_switch_side_crouch) {
    if (!animation_done(g)) {
        centipede_step_anim(g);
        return;
    }
    set_step(g, 4u);
    leap(g, mirrored(g) ? 0x0200u : 0xFE00u, 5u);
}

ROUTINE(centipede_switch_side_rise) {
    if (animation_done(g)) {
        set_obj8(g, SIDE, (uint8_t)(obj8(g, SIDE) ^ CEILING));
        set_action(g, FALL);
        return;
    }
    centipede_move_fall(g);
    centipede_step_anim(g);
}

ROUTINE(centipede_tail_shots) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        centipede_face_player(g);
        set_anims(g, 6u);
        return;
    }
    if (animation_done(g)) {
        set_action(g, WAIT);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        play_sound_here(g, 0x7Bu);
        spawn_centipede_tail_shots(g);
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_blades) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_blades_start(g); break;
    case 2u: centipede_blades_raise(g); break;
    case 4u: centipede_blades_throw(g); break;
    case 6u: centipede_blades_wait_return(g); break;
    case 8u: centipede_blades_end(g); break;
    default: break;
    }
}

ROUTINE(centipede_blades_start) {
    set_step(g, 2u);
    set_anims(g, 0x0Au);
}

ROUTINE(centipede_blades_raise) {
    if (animation_done(g)) {
        set_step(g, 4u);
        set_anims(g, 0x0Bu);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_blades_throw) {
    if (!animation_done(g)) {
        centipede_step_anim(g);
        return;
    }
    set_step(g, 6u);
    centred_sound(g, 0x51u);
    spawn_centipede_blades(g);
    centipede_hide_tail(g);
    set_anims(g, 0x0Cu);
}

ROUTINE(centipede_blades_wait_return) {
    if (ram8(g, BLADES_READY) == 0xF0u) {
        set_step(g, 8u);
        centipede_show_tail(g);
        set_anims(g, 0x0Du);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_blades_end) {
    finish_move(g);
}

ROUTINE(centipede_knocked_back) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        centipede_knock_back_start(g);
        return;
    }
    if (animation_done(g)) {
        g->x = 1u;
        set_obj8(g, (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u ? OBJ_GROUP : OBJ_CONTACT, 1u);
        set_action(g, FALL);
        return;
    }
    centipede_move_fall(g);
    centipede_step_anim(g);
}

ROUTINE(centipede_knock_back_start) {
    set_step(g, 2u);
    centipede_face_player(g);
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0xFF00u : 0x0100u);
    g->a = 0x0331u;
    centipede_set_y_speed(g);
    set_anims(g, 0x12u);
}

ROUTINE(centipede_lose_tail) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_knock_back_start(g); break;
    case 2u: centipede_lose_tail_rise(g); break;
    case 4u: centipede_lose_tail_burst(g); break;
    default: break;
    }
}

ROUTINE(centipede_lose_tail_rise) {
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        set_step(g, 4u);
    }
    centipede_move_fall(g);
    centipede_step_anim(g);
}

ROUTINE(centipede_lose_tail_burst) {
    if (obj8(g, FLASH) != 0u) {
        return;
    }
    if ((obj8(g, FLAGS) & TAIL_OFF) == 0u) {
        add_ram8(g, TAIL_PHASE, 1);
        set_bits(g, FLAGS, TAIL_OFF);
        spawn_centipede_tail_debris(g);
    }
    set_action(g, FALL);
}

ROUTINE(centipede_grab) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: centipede_grab_start(g); break;
    case 0x2u: centipede_grab_open(g); break;
    case 0x4u: centipede_grab_wait(g); break;
    case 0x6u: centipede_grab_hold(g); break;
    case 0x8u: centipede_grab_infect(g); break;
    case 0xAu: centipede_grab_end(g); break;
    case 0xCu: centipede_grab_reach(g); break;
    case 0xEu: centipede_grab_throw(g); break;
    default: break;
    }
}

ROUTINE(centipede_grab_start) {
    set_step(g, 2u);
    clear_bits(g, FLAGS, GRABBED);
    set_anims(g, 0x0Eu);
}

ROUTINE(centipede_grab_open) {
    if (animation_done(g)) {
        set_step(g, 0x0Cu);
        play_sound_here(g, 0x72u);
        set_anims(g, 0x13u);
        return;
    }
    centipede_step_anim(g);
}

static void seize_player(Game *g) {
    player_freeze_hurt(g);
    set_bits(g, FLAGS, HELD);
    set_ram16(g, WRAM_PLAYER_X, ahead_x(g));
    set_ram16(g, WRAM_PLAYER_Y, ahead_y(g));
}

ROUTINE(centipede_grab_wait) {
    if (obj8(g, FLAGS) != 0u) {
        set_step(g, 6u);
        set_obj8(g, TIMER, 0x3Cu);
        set_obj8(g, PRESSES, 0u);
        set_obj8(g, PRESSES_NEEDED, (uint8_t)(0x21u - (obj8(g, OBJ_HEALTH) & 0x7Fu)));
        seize_player(g);
        return;
    }
    if (timer_ran_out(g, TIMER)) {
        set_step(g, 0x0Au);
        set_anims(g, 0x0Fu);
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_grab_hold) {
    if (timer_ran_out(g, TIMER)) {
        set_step(g, 8u);
        set_obj8(g, TIMER, 0x3Cu);
        set_obj8(g, PRESSES, 0u);
        set_obj8(g, MOSAIC_STEP, 0x10u);
        add_obj8(g, INFECTION, 1);
        if (obj8(g, INFECTION) > 4u) {
            set_obj8(g, INFECTION, 4u);
        }
        set_anims(g, 0x11u);
        return;
    }
    centipede_step_anim(g);
    centipede_carry_player(g);
    centipede_count_struggle(g);
    if (g->c) {
        set_step(g, 0x0Au);
        set_anims(g, 0x0Fu);
        centipede_release_player(g);
    }
}

ROUTINE(centipede_grab_infect) {
    if (timer_ran_out(g, TIMER)) {
        set_ram8(g, WRAM_MOSAIC, 0u);
        set_step(g, 0x0Eu);
        set_anims(g, 0x14u);
        return;
    }
    centipede_pulse_mosaic(g);
    animate_and_carry(g);
}

ROUTINE(centipede_grab_end) {
    finish_move(g);
}

ROUTINE(centipede_grab_reach) {
    if (animation_done(g)) {
        set_step(g, 4u);
        set_obj8(g, TIMER, 0x78u);
        spawn_centipede_magnet_pull(g);
        set_anims(g, 0x10u);
        return;
    }
    centipede_step_anim(g);
}

ROUTINE(centipede_grab_throw) {
    if (animation_done(g)) {
        set_step(g, 0x0Au);
        set_anims(g, 0x0Fu);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        spawn_centipede_throw(g);
    }
    animate_and_carry(g);
}

ROUTINE(centipede_teleport) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_teleport_start(g); break;
    case 2u: centipede_teleport_pause(g); break;
    case 4u: centipede_teleport_shrink_away(g); break;
    case 6u: centipede_teleport_find_side(g); break;
    case 8u: centipede_teleport_zoom_in(g); break;
    default: break;
    }
}

ROUTINE(centipede_teleport_start) {
    set_step(g, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x42u);
    set_obj8(g, OBJ_INVULNERABLE, 0x42u);
    set_obj8(g, FLASH, 1u);
    set_obj16(g, SCALE, 0x0100u);
    set_obj16(g, SCALE_HEIGHT, 0x0100u);
    g->x = ram8(g, TAIL_PHASE);
    start_anim(g, g->x != 0u ? 1u : 0u);
    centipede_hide_tail(g);
    centipede_draw_scaled(g);
    centipede_teleport_pause(g);
}

ROUTINE(centipede_teleport_pause) {
    if (timer_ran_out(g, TIMER)) {
        set_step(g, 4u);
        play_sound_here(g, 0x71u);
    }
}

ROUTINE(centipede_teleport_shrink_away) {
    centipede_draw_scaled(g);
    set_obj16(g, SCALE_HEIGHT, (uint16_t)(obj16(g, SCALE_HEIGHT) + 0x002Au));
    set_obj16(g, SCALE, (uint16_t)(obj16(g, SCALE) + 0x001Eu));
    if (obj16(g, SCALE) < 0x0800u) {
        return;
    }
    set_step(g, 6u);
    set_bits(g, FLAGS, HIDDEN);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0070u));
    g->x = (uint8_t)(random8(g) & 0x02u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, CENTIPEDE_TELEPORT_SHRINK_AWAY_X_SPEED + g->x));
    g->x = (uint8_t)(random8(g) & 0x02u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CENTIPEDE_TELEPORT_SHRINK_AWAY_Y_SPEED + g->x));
}

ROUTINE(centipede_teleport_find_side) {
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    g->x = (touch & 0x04u) != 0u ? 0u : CEILING;
    if ((touch & 0x0Cu) == 0u) {
        move_object(g);
        return;
    }
    set_ram8(g, 0x0000u, (uint8_t)g->x);
    set_obj8(g, SIDE, (uint8_t)((obj8(g, SIDE) & ~CEILING) | g->x));
    set_step(g, 8u);
    clear_bits(g, FLAGS, HIDDEN);
    play_sound_here(g, 0x70u);
}

ROUTINE(centipede_teleport_zoom_in) {
    shrink_scale(g);
    if (obj16(g, SCALE) >= 0x0100u) {
        centipede_draw_scaled(g);
        return;
    }
    if ((random8(g) & 0x03u) == 0u) {
        set_step(g, 0u);
        set_obj8(g, TIMER, 1u);
        return;
    }
    set_obj8(g, OBJ_SPRITE_SET, 0x3Fu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_CONTACT, 1u);
    set_action(g, WAIT);
    centipede_show_tail(g);
}

ROUTINE(centipede_remove) {
    remove_object(g);
}

ROUTINE(centipede_defeated) {
    if (!on_ceiling(g)) {
        boss_explode(g);
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE));
    if ((uint8_t)g->a != 0x0Cu) {
        add_ram8(g, WRAM_STAGE_END, 1);
        set_a8(g, 0x40u);
        set_ram8(g, WRAM_WEAPON_ENERGY + 12u, 0x40u);
    } else {
        play_boss_music(g);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x10u));
    }
    remove_object(g);
}

ROUTINE(centipede_tail) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_tail_start(g); break;
    case 2u: centipede_tail_follow(g); break;
    case 4u: centipede_remove(g); break;
    default: break;
    }
}

ROUTINE(centipede_tail_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Fu);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    centipede_tail_follow(g);
}

ROUTINE(centipede_tail_follow) {
    centipede_tail_step_anim(g);
    if (ram8(g, TAIL_PHASE) == 0u && (obj8(g, OBJ_CONTACT) & 0x40u) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(centipede_magnet_pull) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_magnet_pull_start(g); break;
    case 2u: centipede_magnet_pull_step(g); break;
    case 4u: centipede_remove(g); break;
    default: break;
    }
}

ROUTINE(centipede_magnet_pull_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, MAGNET_TIME, 0x78u);
    set_obj16(g, MAGNET_X, obj16(g, OBJ_X));
    set_obj16(g, MAGNET_Y, obj16(g, OBJ_Y));
    copy_player_position(g);
}

static bool magnet_still_pulls(Game *g) {
    uint16_t boss = obj16(g, OBJ_SPAWN_FLAG);
    g->x = (uint8_t)boss;
    g->y &= 0xFFu;
    if ((ram8(g, (uint16_t)(boss + OBJ_HEALTH)) & 0x7Fu) == 0u) {
        return false;
    }
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) != 0u) {
        return false;
    }
    check_moved_player_distance(g);
    if (g->c) {
        return false;
    }
    return !timer_ran_out(g, MAGNET_TIME);
}

ROUTINE(centipede_magnet_pull_step) {
    aim_at_magnet(g);
    move_object(g);
    add_player_walk(g);
    place_player_at_object(g);
    if (magnet_still_pulls(g)) {
        check_magnet_distance(g);
        if (g->c) {
            return;
        }
        uint16_t boss = obj16(g, OBJ_SPAWN_FLAG);
        g->x = (uint8_t)boss;
        set_ram8(g, (uint16_t)(boss + FLAGS), (uint8_t)(ram8(g, (uint16_t)(boss + FLAGS)) | GRABBED));
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(centipede_throw_player) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_throw_player_start(g); break;
    case 2u: centipede_throw_player_fly(g); break;
    case 4u: centipede_remove(g); break;
    default: break;
    }
}

ROUTINE(centipede_throw_player_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, THROW_TIME, 0x3Cu);
    copy_player_position(g);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & MIRROR) != 0u ? 0x0400u : 0xFC00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    centipede_throw_player_fly(g);
}

ROUTINE(centipede_throw_player_fly) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x07u) != 0u || timer_ran_out(g, THROW_TIME)) {
        set_obj8(g, OBJ_STATE, 4u);
        uint16_t boss = obj16(g, OBJ_SPAWN_FLAG);
        g->x = (uint8_t)boss;
        g->y &= 0xFFu;
        set_ram8(g, (uint16_t)(boss + FLAGS), (uint8_t)(ram8(g, (uint16_t)(boss + FLAGS)) & ~HELD));
        player_release_grab(g);
        return;
    }
    move_brake_both(g);
    place_player_at_object(g);
}

ROUTINE(centipede_set_attr) {
    set_a8(g, (uint8_t)((g->a & 0x3Fu) | obj8(g, SIDE)));
    set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
}

ROUTINE(play_centipede_hit_sound) {
    play_sound_here(g, 0x21u);
}

ROUTINE(spawn_centipede_tail) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t tail = g->x;
        claim_effect(g, 0x34u, 1u);
        centipede_copy_look(g);
        set_obj16(g, OBJ_SPAWN_FLAG, tail);
        set_ram16(g, tail + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_centipede_magnet_pull) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t pull = g->x;
        claim_effect(g, 0x34u, 2u);
        set_ram16(g, pull + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, pull + OBJ_X, ahead_x(g));
        set_ram16(g, pull + OBJ_Y, ahead_y(g));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(centipede_set_anims) {
    uint16_t tail = obj16(g, OBJ_SPAWN_FLAG);
    uint8_t animation = (uint8_t)g->a;
    g->x = (uint8_t)tail;
    g->y &= 0xFFu;
    set_ram8(g, (uint16_t)(tail + OBJ_GROUP), (uint8_t)(animation | 0x80u));
    start_anim(g, animation & 0x7Fu);
}

ROUTINE(centipede_tail_step_anim) {
    uint8_t request = obj8(g, OBJ_GROUP);
    if ((request & 0x80u) != 0u) {
        set_obj8(g, OBJ_GROUP, request & 0x7Fu);
        start_anim(g, (uint8_t)((request & 0x7Fu) + 0x1Cu));
        return;
    }
    set_a8(g, request);
    step_anim(g);
}

ROUTINE(centipede_place_tail) {
    g->x = obj16(g, OBJ_SPAWN_FLAG);
    copy_position(g);
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, SIDE)));
    set_ram8(g, (uint16_t)(g->x + OBJ_ATTR), (uint8_t)g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(centipede_set_action) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(centipede_step_anim) {
    step_anim(g);
}

ROUTINE(centipede_face_player) {
    clear_bits(g, SIDE, MIRROR);
    g->x = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? MIRROR : 0u;
    set_a8(g, (uint8_t)g->x);
    set_bits(g, SIDE, (uint8_t)g->x);
}

static void spawn_flash(Game *g, uint8_t param, bool plain) {
    find_effect_slot(g);
    if (g->z) {
        claim_effect(g, 0x10u, param);
        if (plain) {
            set_ram8(g, g->x + OBJ_ATTR, 0u);
        }
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_centipede_effect_1c) {
    spawn_flash(g, 0x1Cu, true);
}

ROUTINE(spawn_centipede_effect_1b) {
    spawn_flash(g, 0x1Bu, false);
}

ROUTINE(centipede_move_fall) {
    if (on_ceiling(g)) {
        move_speed_y_brake_x(g);
    } else {
        move_brake_both(g);
    }
}

ROUTINE(centipede_set_y_speed) {
    if (on_ceiling(g)) {
        g->a = (uint16_t)(0u - g->a);
    }
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(spawn_centipede_tail_shots) {
    for (g->y = 2u; g->y < 0x8000u; g->y--) {
        find_enemy_shot_slot(g);
        if (!g->z) {
            break;
        }
        claim_effect(g, 0x14u, (uint8_t)g->y);
        centipede_copy_look(g);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(centipede_hide_tail) {
    set_tail_bits(g, true);
    set_a8(g, 0x40u);
    set_bits(g, FLAGS, TAIL_OFF);
}

ROUTINE(centipede_show_tail) {
    set_tail_bits(g, false);
    set_a8(g, 0x40u);
    clear_bits(g, FLAGS, TAIL_OFF);
}

ROUTINE(spawn_centipede_blades) {
    for (g->y = 3u; g->y < 0x8000u; g->y--) {
        find_enemy_shot_slot(g);
        if (!g->z) {
            break;
        }
        claim_effect(g, 0x16u, (uint8_t)g->y);
        centipede_copy_look(g);
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(centipede_copy_look) {
    set_ram8(g, (uint16_t)(g->x + OBJ_TILE_BASE), obj8(g, OBJ_TILE_BASE));
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, SIDE)));
    set_ram8(g, (uint16_t)(g->x + OBJ_ATTR), (uint8_t)g->a);
}

ROUTINE(centipede_hurt_flash) {
    if (obj8(g, FLASH) == 0u) {
        return;
    }
    set_obj8(g, OBJ_ATTR, boss_attr(g));
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x02u) != 0u) {
        clear_bits(g, OBJ_ATTR, 0x0Eu);
    }
    if (timer_ran_out(g, FLASH)) {
        set_obj8(g, OBJ_ATTR, boss_attr(g));
        set_obj8(g, OBJ_WEAKNESS, 6u);
    }
}

ROUTINE(spawn_centipede_tail_debris) {
    for (g->y = 3u; g->y < 0x8000u; g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        claim_effect(g, 0x2Bu, rom8(g, SPAWN_CENTIPEDE_TAIL_DEBRIS_PARAM + g->y));
        centipede_copy_look(g);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void aim(Game *g, uint16_t target_x, uint16_t target_y) {
    reg_write16(g, CX4_X, (uint16_t)(target_x - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(target_y - obj16(g, OBJ_Y)));
    reg_write16(g, CX4_SPEED, 0x0400u);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    reg_write8(g, CX4_SPEED_HIGH, 0u);
    call_cx4(g, 0x0Du);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_X_SPEED));
    g->a = (uint16_t)(0u - reg_read16(g, CX4_Y_SPEED));
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(aim_above_player) {
    uint16_t above = (uint16_t)(ram16(g, WRAM_PLAYER_Y) + 0xFFC0u);
    set_ram16(g, 0x0002u, above);
    set_ram16(g, 0x0000u, ram16(g, WRAM_PLAYER_X));
    aim(g, ram16(g, WRAM_PLAYER_X), above);
}

ROUTINE(aim_at_magnet) {
    uint16_t x = obj16(g, MAGNET_X);
    uint16_t y = obj16(g, MAGNET_Y);
    set_ram16(g, 0x0000u, x);
    set_ram16(g, 0x0002u, y);
    aim(g, x, y);
}

ROUTINE(place_player_at_object) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    g->a = obj16(g, OBJ_Y);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t gap = (uint16_t)(from - to);
    return (gap & 0x8000u) != 0u ? (uint16_t)(0u - gap) : gap;
}

static void check_distance(Game *g, uint16_t across, uint16_t down) {
    reg_write16(g, CX4_X, across);
    reg_write16(g, CX4_Y, down);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x15u);
    g->a = reg_read16(g, CX4_X);
    g->c = g->a >= 8u;
}

ROUTINE(check_magnet_distance) {
    check_distance(g, distance(obj16(g, MAGNET_X), obj16(g, OBJ_X)), distance(obj16(g, MAGNET_Y), obj16(g, OBJ_Y)));
}

ROUTINE(check_moved_player_distance) {
    check_distance(g, distance(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)),
                   distance(ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_Y)));
}

ROUTINE(add_player_walk) {
    uint16_t step = ram16(g, WRAM_PLAYER_RUN_SPEED);
    uint16_t sign = 0u;
    set_ram16(g, 0x0000u, step);
    set_ram16(g, 0x0002u, 0u);
    uint16_t held = ram16(g, WRAM_PLAYER_PAD_HELD + 1u);
    if ((held & 0x0001u) == 0u) {
        if ((held & 0x0002u) == 0u) {
            return;
        }
        step = (uint16_t)(0u - step);
        sign = 0xFFFFu;
        set_ram16(g, 0x0000u, step);
        set_ram16(g, 0x0002u, sign);
    }
    uint32_t low = (uint32_t)obj16(g, OBJ_X_SUB) + step;
    set_obj16(g, OBJ_X_SUB, (uint16_t)low);
    set_a8(g, (uint8_t)(obj8(g, OBJ_X + 1u) + sign + (low >> 16)));
    set_obj8(g, OBJ_X + 1u, (uint8_t)g->a);
}

ROUTINE(centipede_carry_player) {
    uint16_t flags = obj16(g, OBJ_FRAME_FLAGS);
    g->a = flags;
    if ((flags & 0x0010u) != 0u) {
        return;
    }
    g->x = (uint8_t)(flags & 0x000Fu);
    uint16_t across = (uint16_t)(int16_t)(int8_t)rom8(g, CENTIPEDE_CARRY_PLAYER_DATA + g->x);
    if (mirrored(g)) {
        across = (uint16_t)(0u - across);
    }
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)(across + obj16(g, OBJ_X)));
    uint16_t down = (uint16_t)(int16_t)(int8_t)rom8(g, CENTIPEDE_CARRY_PLAYER_DATA_2 + g->x);
    if (on_ceiling(g)) {
        down = (uint16_t)(0u - down);
    }
    g->a = (uint16_t)(down + obj16(g, OBJ_Y));
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

ROUTINE(centipede_count_struggle) {
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED) | ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u)) != 0u) {
        add_obj8(g, PRESSES, 1);
        set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)(ram8(g, WRAM_PLAYER_FACING) ^ MIRROR));
    }
    set_a8(g, obj8(g, PRESSES));
    g->c = obj8(g, PRESSES) >= obj8(g, PRESSES_NEEDED);
}

ROUTINE(centipede_pulse_mosaic) {
    uint8_t level = (uint8_t)(obj8(g, PRESSES) + obj8(g, MOSAIC_STEP));
    set_obj8(g, PRESSES, level);
    if (level == 0u) {
        g->x = 0x10u;
        set_obj8(g, MOSAIC_STEP, 0x10u);
    }
    if (level == 0x70u) {
        play_sound_here(g, 0x73u);
        g->x = 0xF0u;
        set_obj8(g, MOSAIC_STEP, 0xF0u);
    }
    set_a8(g, level | 0x03u);
    set_ram8(g, WRAM_MOSAIC, (uint8_t)g->a);
}

ROUTINE(apply_centipede_infection) {
    uint8_t level = obj8(g, INFECTION);
    set_a8(g, level);
    if (level == 0u) {
        return;
    }
    g->y = 6u;
    load_palette_set(g);
    g->x = (uint8_t)(obj8(g, INFECTION) * 2u);
    switch (g->x) {
    case 2u: infection_block_charge(g); break;
    case 4u: infection_limit_shots(g); break;
    case 6u: infection_block_dash(g); break;
    case 8u: infection_weaken_jump(g); break;
    default: break;
    }
}

ROUTINE(infection_weaken_jump) {
    uint16_t rising = ram16(g, WRAM_PLAYER_Y_SPEED);
    if ((rising & 0x8000u) == 0u && rising >= 0x0500u) {
        set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x0380u);
    }
    infection_block_dash(g);
}

ROUTINE(infection_block_dash) {
    if ((uint16_t)(ram16(g, WRAM_PLAYER_X_SPEED) + 0x0300u) >= 0x0600u) {
        set_ram16(g, WRAM_PLAYER_CONTACT, 0x0003u);
    }
    infection_limit_shots(g);
}

ROUTINE(infection_limit_shots) {
    set_ram8(g, WRAM_PLAYER_SHOT_LIMIT, 1u);
    infection_block_charge(g);
}

ROUTINE(infection_block_charge) {
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 1u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 1u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 2u);
    centred_sound(g, 0x03u);
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_TIME, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
}

ROUTINE(infection_none) {
    (void)g;
}

ROUTINE(centipede_release_player) {
    clear_bits(g, FLAGS, HELD);
    set_a8(g, 1u);
    player_release_grab(g);
}

ROUTINE(spawn_centipede_throw) {
    find_enemy_slot(g);
    if (g->z) {
        claim_effect(g, 0x34u, 3u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, SIDE));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(copy_player_position) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    g->a = ram16(g, WRAM_PLAYER_Y);
    set_obj16(g, OBJ_Y, g->a);
}

ROUTINE(centipede_draw_scaled) {
    reg_write16(g, CX4_X, 0x0014u);
    reg_write16(g, CX4_Y, 0x001Cu);
    reg_write16(g, CX4_SPEED, obj16(g, SCALE));
    reg_write16(g, 0x7F8Fu, obj16(g, SCALE_HEIGHT));
    reg_write16(g, CX4_X_SPEED, 0x0028u);
    reg_write16(g, CX4_Y_SPEED, 0x0038u);
    for (uint32_t at = CX4_X_HIGH; at <= 0x7F91u; at += 3u) {
        reg_write8(g, at, 0u);
    }
    load_frame_tiles_cx4(g);
    set_a8(g, 0x0Bu);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, 0x0Bu);
    copy_cx4_picture(g);
    g->x = 0x20u;
    load_boss_tiles(g);
}
