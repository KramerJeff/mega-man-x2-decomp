#include "helpers.h"

#define SHIELD_STAG_SLOT 0x33u
#define CRAB_TIMER 0x34u
#define ARENA_LEFT 0x35u
#define GRAVITY 0x37u
#define CLAW_TOUCHED 0x38u
#define BLINK 0x39u
#define PALETTE_BITS 0x3Au
#define ATTACK_STEP 0x3Bu
#define BUBBLE_SLOT 0x3Cu
#define CRAB_PICK 0x3Du
#define LAST_SHOT 0x3Eu

#define WALL_SLOT 0x33u
#define WAVE_AT 0x3Bu
#define WAVE_WAIT 0x3Cu
#define RIPPLE_PHASE 0x3Du
#define ROWS_LEFT 0x38u

#define DEFEATED_CRAB_COUNT (WRAM_BOSS_VARS + 64u)
#define CRABS_ALLOWED (WRAM_BOSS_VARS + 65u)
#define SHIELD_STATE (WRAM_BOSS_VARS + 66u)
#define RIPPLE_ON (WRAM_BOSS_VARS + 67u)
#define LOADING_FLAG 0x0040u
#define FACING_BIT 0x40u
#define HEIGHTS WRAM_AGILE_TRAIL_HEIGHTS
#define RIPPLE_LINES 0x1D200u
#define RIPPLE_EXTRA 0x1D2E0u
#define SECOND_TABLE 0x00E0u
#define LINE_COUNT 0x0952u
#define LINE_SOURCE 0x0953u
#define WALL_HDMA (WRAM_HDMA_CHANNELS + 14u)
#define RIPPLE_HDMA (WRAM_HDMA_CHANNELS + 21u)
#define SHIELD_LAYER_BIT 0x02u

typedef void (*Step)(Game *g);

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void clear_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~FACING_BIT));
}

static void set_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | FACING_BIT));
}

static void set_step_and_anim(Game *g, uint8_t step, uint8_t animation) {
    set_obj8(g, OBJ_STEP, step);
    start_anim(g, animation);
}

static void back_to_choose(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_hitbox(Game *g, uint32_t hitbox) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
}

static void stop_x(Game *g) {
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
}

static void stop_y(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static void shield_state(Game *g, uint8_t state) {
    set_a8(g, state);
    bubble_crab_set_shield_state(g);
}

static void drop_x_registers(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void change_layers(Game *g, bool shown) {
    uint8_t main_layers = ram8(g, WRAM_MAIN_LAYERS);
    uint8_t sub_layers = ram8(g, WRAM_SUB_LAYERS);
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(shown ? main_layers | SHIELD_LAYER_BIT : main_layers & ~SHIELD_LAYER_BIT));
    set_ram8(g, WRAM_SUB_LAYERS, (uint8_t)(shown ? sub_layers | SHIELD_LAYER_BIT : sub_layers & ~SHIELD_LAYER_BIT));
}

static void leave_stage(Game *g) {
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_WEAPON_ENERGY + 2u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
    } else {
        play_boss_music(g);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x04u));
    }
    remove_object(g);
}

ROUTINE(update_bubble_crab) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    switch (g->x) {
    case 0u: bubble_crab_body(g); break;
    case 2u: crab_shield(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bubble_crab_start(g); break;
    case 2u: bubble_crab_run(g); break;
    case 4u: bubble_crab_destroyed(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bubble_crab_load(g); break;
    case 2u: bubble_crab_place(g); break;
    case 4u: bubble_crab_intro(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_load) {
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x40u)) {
        leave_stage(g);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~SHIELD_LAYER_BIT));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_a8(g, 0x5Du);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_SECTION_DATA, 1u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(bubble_crab_place) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x10u));
    set_obj8(g, PALETTE_BITS, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_WEAKNESS, 8u);
    set_obj8(g, GRAVITY, 0x60u);
    set_obj8(g, BLINK, 0u);
    set_obj8(g, CLAW_TOUCHED, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_ram8(g, DEFEATED_CRAB_COUNT, 0u);
    set_ram8(g, CRABS_ALLOWED, 0u);
    set_ram8(g, SHIELD_STATE, 0u);
    set_ram8(g, RIPPLE_ON, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) & 0x1F00u) + 0xD0u));
    set_ram16(g, 0x0000u, 0u);
    if (ram8(g, WRAM_STAGE) == 0x0Cu) {
        set_ram16(g, 0x0000u, 0x0040u);
    }
    set_obj16(g, OBJ_Y, (uint16_t)((ram16(g, WRAM_CAMERA_Y) & 0x1F00u) + ram16(g, 0x0000u)));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    start_anim(g, 6u);
    set_obj8(g, CRAB_TIMER, 0x14u);
    find_enemy_slot(g);
    uint16_t shield = g->x;
    add_ram8(g, shield + OBJ_ACTIVE, 1);
    set_ram8(g, shield + OBJ_TYPE, 0x1Eu);
    set_ram8(g, shield + OBJ_PARAM, 2u);
    set_ram16(g, shield + SHIELD_STAG_SLOT, g->dp);
    set_obj16(g, OBJ_TILE_SET, shield);
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x1Cu);
        set_ram8(g, slot + OBJ_PARAM, 4u);
    }
    drop_x_registers(g);
    bubble_crab_intro(g);
}

ROUTINE(bubble_crab_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: bubble_crab_intro_begin(g); break;
    case 0x2u: bubble_crab_intro_drop(g); break;
    case 0x4u: bubble_crab_intro_land(g); break;
    case 0x6u: bubble_crab_intro_pose(g); break;
    case 0x8u: bubble_crab_intro_wait(g); break;
    case 0xAu: bubble_crab_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(bubble_crab_intro_begin) {
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(bubble_crab_intro_drop) {
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, GRAVITY));
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) && obj8(g, CRAB_TIMER) == 0u) {
        stop_y(g);
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    add_obj8(g, CRAB_TIMER, -1);
    if (obj8(g, CRAB_TIMER) & 0x80u) {
        add_obj8(g, CRAB_TIMER, 1);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_intro_land) {
    if (animation_done(g)) {
        set_step_and_anim(g, 6u, 3u);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_intro_pose) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, CRAB_TIMER, 0x50u);
        play_sound_here(g, 0x75u);
        find_effect_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            add_ram8(g, slot + OBJ_ACTIVE, 1);
            set_ram8(g, slot + OBJ_TYPE, 0x1Cu);
            set_ram8(g, slot + OBJ_PARAM, 0u);
            set_ram8(g, slot + OBJ_SUB_STATE, 0u);
            set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        }
        drop_x_registers(g);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_intro_wait) {
    add_obj8(g, CRAB_TIMER, -1);
    if (obj8(g, CRAB_TIMER) == 0u) {
        set_obj8(g, CRAB_TIMER, 2u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_intro_fill_health) {
    add_obj8(g, CRAB_TIMER, -1);
    if (obj8(g, CRAB_TIMER) != 0u) {
        return;
    }
    set_obj8(g, CRAB_TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        play_sound_here(g, 0x15u);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    back_to_choose(g);
    player_leave_door(g);
    start_anim(g, 0u);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
    }
    set_obj16(g, ARENA_LEFT, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x10u));
}

static void interrupt_with_claw(Game *g) {
    int32_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (distance & 0x8000) {
        distance = (uint16_t)(0u - (uint32_t)distance);
    }
    if (!((uint16_t)(distance - 0x18) & 0x8000u)) {
        return;
    }
    uint8_t sub_state = obj8(g, OBJ_SUB_STATE);
    bool open = ((uint8_t)(sub_state - 8u) & 0x80u) != 0u || sub_state == 0x16u;
    if (!open) {
        if (!((uint8_t)(sub_state - 0x10u) & 0x80u)) {
            return;
        }
        open = obj8(g, OBJ_STEP) == 2u || obj8(g, OBJ_STEP) == 8u;
    }
    if (open && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(bubble_crab_run) {
    end_if_player_dead(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: bubble_crab_choose(g); break;
    case 0x02u: bubble_crab_walk_to_centre(g); break;
    case 0x04u: bubble_crab_walk_left(g); break;
    case 0x06u: bubble_crab_walk_right(g); break;
    case 0x08u: bubble_crab_jump_to_centre(g); break;
    case 0x0Au: bubble_crab_jump_up(g); break;
    case 0x0Cu: bubble_crab_jump_left(g); break;
    case 0x0Eu: bubble_crab_jump_right(g); break;
    case 0x10u: bubble_crab_claw_attack(g); break;
    case 0x12u: bubble_crab_claw_jump(g); break;
    case 0x14u: bubble_crab_hurt(g); break;
    case 0x16u: bubble_crab_attack(g); break;
    case 0x18u: bubble_crab_raise_shield(g); break;
    default: break;
    }
    bool above_water = ((uint16_t)(ram16(g, WRAM_WATER_LEVEL) - obj16(g, OBJ_Y)) & 0x8000u) != 0u;
    set_obj8(g, GRAVITY, above_water ? 0x30u : 0x60u);
    interrupt_with_claw(g);
    g->x = obj8(g, BLINK);
    set_obj8(g, OBJ_WEAKNESS, g->x == 0u ? 8u : 5u);
    hurt_player_on_touch(g);
    if (!g->z) {
        add_obj8(g, CLAW_TOUCHED, 1);
    }
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, LAST_SHOT, ram8(g, WRAM_HIT_SHOT_TYPE));
        play_sound_here(g, 0x21u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            clear_facing(g);
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
            set_ram8(g, WRAM_BOSS_BEATEN, 1u);
            set_ram8(g, 0x1EAAu, 0u);
            set_ram8(g, CRABS_ALLOWED, 0xFFu);
            set_obj8(g, SHIELD_STAG_SLOT, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            back_to_choose(g);
            g->x = obj8(g, OBJ_FLOOR_SNAP_OFF) == 0u ? 0x11u : 0x1Au;
            start_anim(g, (uint8_t)g->x);
            draw_on_screen(g);
            return;
        }
        clear_facing(g);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
        set_obj8(g, BLINK, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0x14u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    bubble_crab_blink(g);
    draw_on_screen(g);
}

ROUTINE(bubble_crab_choose) {
    set_ram8(g, 0x0000u, 0u);
    uint16_t across = (uint16_t)(obj16(g, OBJ_X) - obj16(g, ARENA_LEFT));
    bool carry = across >= 0x20u;
    if (!((uint16_t)(across - 0x20u) & 0x8000u)) {
        carry = across >= 0xC0u;
        if ((uint16_t)(across - 0xC0u) & 0x8000u) {
            set_ram8(g, 0x0000u, 0x10u);
        }
    }
    g->x = (uint8_t)((random8(g) & 0x0Fu) + ram8(g, 0x0000u) + (carry ? 1u : 0u));
    set_obj8(g, OBJ_SUB_STATE, rom8(g, BUBBLE_CRAB_CHOOSE_SUB_STATE + g->x));
    set_obj8(g, OBJ_STEP, 0u);
}

static void walk_or_step(Game *g, Step begin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: begin(g); break;
    case 2u: bubble_crab_walk_step(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_walk_to_centre) {
    walk_or_step(g, bubble_crab_walk_to_centre_begin);
}

ROUTINE(bubble_crab_walk_left) {
    walk_or_step(g, bubble_crab_walk_left_begin);
}

ROUTINE(bubble_crab_walk_right) {
    walk_or_step(g, bubble_crab_walk_right_begin);
}

static void start_walk(Game *g) {
    start_anim(g, 1u);
    set_obj8(g, CRAB_TIMER, 0x40u);
    set_ram8(g, RIPPLE_ON, 1u);
    bubble_crab_walk_step(g);
}

static void head_for(Game *g, uint16_t offset, uint16_t leftward, uint16_t rightward) {
    clear_facing(g);
    g->x = leftward;
    if (!((uint16_t)(obj16(g, ARENA_LEFT) + offset - obj16(g, OBJ_X)) & 0x8000u)) {
        set_facing(g);
        g->x = rightward;
    }
    set_obj16(g, OBJ_X_SPEED, g->x);
    drop_x_registers(g);
}

ROUTINE(bubble_crab_walk_to_centre_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    head_for(g, 0x70u, 0xFF00u, 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    start_walk(g);
}

static void walk_off(Game *g, uint16_t speed) {
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    start_walk(g);
}

ROUTINE(bubble_crab_walk_left_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    clear_facing(g);
    walk_off(g, 0xFF00u);
}

ROUTINE(bubble_crab_walk_right_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_facing(g);
    walk_off(g, 0x0100u);
}

static void end_walk(Game *g) {
    back_to_choose(g);
    set_ram8(g, RIPPLE_ON, 0u);
}

ROUTINE(bubble_crab_walk_step) {
    add_obj8(g, CRAB_TIMER, -1);
    bool stop = obj8(g, CRAB_TIMER) == 0u;
    if (!stop) {
        move_object(g);
        collide_terrain(g);
        stop = (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u
            || (uint16_t)(obj16(g, ARENA_LEFT) + 0x70u) == obj16(g, OBJ_X);
    }
    if (stop) {
        end_walk(g);
    }
    step_anim(g);
}

static void jump_step(Game *g, Step begin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: begin(g); break;
    case 2u: bubble_crab_jump_ready(g); break;
    case 4u: bubble_crab_jump_rise(g); break;
    case 6u: bubble_crab_jump_fall(g); break;
    case 8u: bubble_crab_jump_land(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_jump_to_centre) {
    jump_step(g, bubble_crab_jump_to_centre_begin);
}

ROUTINE(bubble_crab_jump_up) {
    jump_step(g, bubble_crab_jump_up_begin);
}

ROUTINE(bubble_crab_jump_left) {
    jump_step(g, bubble_crab_jump_left_begin);
}

ROUTINE(bubble_crab_jump_right) {
    jump_step(g, bubble_crab_jump_right_begin);
}

ROUTINE(bubble_crab_claw_jump) {
    jump_step(g, bubble_crab_claw_jump_begin);
}

static void crouch_for_jump(Game *g) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void leap(Game *g, uint32_t hitbox, uint16_t across) {
    set_hitbox(g, hitbox);
    set_obj16(g, OBJ_X_SPEED, across);
    set_obj16(g, OBJ_Y_SPEED, 0x0630u);
    start_anim(g, 4u);
    bubble_crab_jump_ready(g);
}

ROUTINE(bubble_crab_jump_to_centre_begin) {
    crouch_for_jump(g);
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    head_for(g, 0x60u, 0xFE00u, 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0x0630u);
    start_anim(g, 4u);
    bubble_crab_jump_ready(g);
}

ROUTINE(bubble_crab_jump_up_begin) {
    crouch_for_jump(g);
    leap(g, BUBBLE_CRAB_PLACE_HITBOX, 0u);
}

ROUTINE(bubble_crab_jump_left_begin) {
    crouch_for_jump(g);
    clear_facing(g);
    leap(g, BUBBLE_CRAB_PLACE_HITBOX, 0xFE00u);
}

ROUTINE(bubble_crab_jump_right_begin) {
    crouch_for_jump(g);
    set_facing(g);
    leap(g, BUBBLE_CRAB_PLACE_HITBOX, 0x0200u);
}

ROUTINE(bubble_crab_claw_jump_begin) {
    crouch_for_jump(g);
    leap(g, BUBBLE_CRAB_CLAW_ATTACK_SWING_HITBOX, 0u);
}

ROUTINE(bubble_crab_jump_ready) {
    if (obj8(g, OBJ_SUB_STATE) == 0x12u) {
        start_anim(g, 8u);
        set_obj8(g, OBJ_STEP, 4u);
    } else if (animation_done(g)) {
        start_anim(g, 5u);
        set_obj8(g, OBJ_STEP, 4u);
        shield_state(g, 6u);
    }
    step_anim(g);
    bubble_crab_play_claw_sound(g);
}

static void start_falling(Game *g) {
    if (obj8(g, OBJ_SUB_STATE) == 0x12u) {
        set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
        start_anim(g, 9u);
        set_obj8(g, OBJ_STEP, 6u);
    } else {
        start_anim(g, 6u);
        set_obj8(g, OBJ_STEP, 6u);
        shield_state(g, 8u);
    }
}

ROUTINE(bubble_crab_jump_rise) {
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, GRAVITY));
    move_fall(g);
    bool stopped = (obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u;
    if (!stopped) {
        collide_terrain(g);
        stopped = (obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u;
    }
    if (stopped) {
        stop_y(g);
        start_falling(g);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        stop_x(g);
        start_falling(g);
    }
    step_anim(g);
    bubble_crab_play_claw_sound(g);
}

ROUTINE(bubble_crab_jump_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, GRAVITY));
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        stop_y(g);
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 8u);
        set_ram8(g, RIPPLE_ON, 1u);
        shield_state(g, 4u);
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        stop_x(g);
    }
    step_anim(g);
    bubble_crab_play_claw_sound(g);
}

ROUTINE(bubble_crab_jump_land) {
    if (animation_done(g)) {
        shield_state(g, 0u);
        set_ram8(g, RIPPLE_ON, 0u);
        back_to_choose(g);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_claw_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bubble_crab_claw_attack_begin(g); break;
    case 2u: bubble_crab_claw_attack_swing(g); break;
    case 4u: bubble_crab_claw_attack_wait(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_claw_attack_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, CRAB_TIMER, 0x1Eu);
    bubble_crab_claw_attack_swing(g);
}

ROUTINE(bubble_crab_claw_attack_swing) {
    set_hitbox(g, BUBBLE_CRAB_CLAW_ATTACK_SWING_HITBOX);
    set_obj8(g, CLAW_TOUCHED, 0u);
    set_obj8(g, OBJ_STEP, 4u);
    start_anim(g, 2u);
    shield_state(g, 0x0Cu);
    step_anim(g);
}

ROUTINE(bubble_crab_claw_attack_wait) {
    bool touched = obj8(g, CLAW_TOUCHED) != 0u;
    add_obj8(g, CRAB_TIMER, -1);
    if (obj8(g, CRAB_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, touched ? 0u : 0x12u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
    bubble_crab_play_claw_sound(g);
}

ROUTINE(bubble_crab_hurt) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bubble_crab_hurt_begin(g); break;
    case 2u: bubble_crab_hurt_fall(g); break;
    case 4u: bubble_crab_hurt_get_up(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_hurt_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & FACING_BIT) ? 0xFF00u : 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0221u);
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    g->x = obj8(g, OBJ_FLOOR_SNAP_OFF) == 0u ? 0x11u : 0x1Au;
    start_anim(g, (uint8_t)g->x);
    bubble_crab_hurt_fall(g);
}

ROUTINE(bubble_crab_hurt_fall) {
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, GRAVITY));
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        stop_y(g);
        set_obj8(g, OBJ_STEP, 4u);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        stop_x(g);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_hurt_get_up) {
    if (animation_done(g)) {
        if (obj8(g, LAST_SHOT) == 0x0Au) {
            set_obj8(g, OBJ_SUB_STATE, 0x16u);
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, ATTACK_STEP, 0u);
        } else {
            back_to_choose(g);
        }
    }
    step_anim(g);
}

ROUTINE(bubble_crab_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bubble_crab_attack_choose(g); break;
    case 2u: bubble_crab_shoot(g); break;
    case 4u: bubble_crab_long_dash(g); break;
    case 6u: bubble_crab_short_dash(g); break;
    case 8u: bubble_crab_release(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_attack_choose) {
    g->x = random8(g) & 0x0Fu;
    set_obj8(g, OBJ_STEP, rom8(g, BUBBLE_CRAB_ATTACK_CHOOSE_STEP + g->x));
    set_obj8(g, ATTACK_STEP, 0u);
    if (ram8(g, SHIELD_STATE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x18u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(bubble_crab_shoot) {
    g->x = obj8(g, ATTACK_STEP);
    switch (g->x) {
    case 0u: bubble_crab_shoot_begin(g); break;
    case 2u: bubble_crab_shoot_fire(g); break;
    case 4u: bubble_crab_shoot_wait_bubble(g); break;
    case 6u: bubble_crab_shoot_end(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_shoot_begin) {
    set_obj8(g, ATTACK_STEP, 2u);
    clear_facing(g);
    if ((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) {
        set_facing(g);
    }
    start_anim(g, 0x0Au);
    bubble_crab_shoot_fire(g);
}

ROUTINE(bubble_crab_shoot_fire) {
    if (animation_done(g)) {
        set_obj8(g, ATTACK_STEP, 4u);
        start_anim(g, 0x0Bu);
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            set_obj16(g, BUBBLE_SLOT, slot);
            add_ram8(g, slot + OBJ_ACTIVE, 1);
            set_ram8(g, slot + OBJ_TYPE, 9u);
            set_ram8(g, slot + OBJ_PARAM, 0u);
            set_ram16(g, slot + 0x37u, g->dp);
            play_sound_here(g, 0x3Fu);
        } else {
            drop_x_registers(g);
            start_anim(g, 0x0Cu);
            set_obj8(g, ATTACK_STEP, 6u);
        }
    }
    drop_x_registers(g);
    step_anim(g);
}

ROUTINE(bubble_crab_shoot_wait_bubble) {
    uint16_t slot = obj16(g, BUBBLE_SLOT);
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
    if (mem8(g, 0x060000u + slot + 2u) != 0u) {
        set_obj8(g, ATTACK_STEP, 6u);
        start_anim(g, 0x0Cu);
    }
    step_anim(g);
}

static void finish_after_animation(Game *g) {
    if (animation_done(g)) {
        back_to_choose(g);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_shoot_end) {
    finish_after_animation(g);
}

static void dash_step_or(Game *g, Step begin) {
    g->x = obj8(g, ATTACK_STEP);
    switch (g->x) {
    case 0u: begin(g); break;
    case 2u: bubble_crab_dash_step(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_long_dash) {
    dash_step_or(g, bubble_crab_long_dash_begin);
}

ROUTINE(bubble_crab_short_dash) {
    dash_step_or(g, bubble_crab_short_dash_begin);
}

static void start_dash(Game *g) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, ATTACK_STEP, 2u);
    set_hitbox(g, BUBBLE_CRAB_PLACE_HITBOX);
    clear_facing(g);
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u)) {
        set_facing(g);
    }
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & FACING_BIT) ? 0x0300u : 0xFD00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    start_anim(g, 1u);
    set_ram8(g, RIPPLE_ON, 1u);
    bubble_crab_dash_step(g);
}

ROUTINE(bubble_crab_long_dash_begin) {
    set_obj8(g, CRAB_TIMER, 0x20u);
    start_dash(g);
}

ROUTINE(bubble_crab_short_dash_begin) {
    set_obj8(g, CRAB_TIMER, 0x15u);
    start_dash(g);
}

ROUTINE(bubble_crab_dash_step) {
    add_obj8(g, CRAB_TIMER, -1);
    bool stop = obj8(g, CRAB_TIMER) == 0u;
    if (!stop) {
        move_object(g);
        collide_terrain(g);
        stop = (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u;
    }
    if (stop) {
        end_walk(g);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_release) {
    g->x = obj8(g, ATTACK_STEP);
    switch (g->x) {
    case 0x0u: bubble_crab_release_choose(g); break;
    case 0x2u: bubble_crab_release_begin(g); break;
    case 0x4u: bubble_crab_release_small_crabs(g); break;
    case 0x6u: bubble_crab_release_end(g); break;
    case 0x8u: bubble_crab_spread_begin(g); break;
    case 0xAu: bubble_crab_spread_fire(g); break;
    case 0xCu: bubble_crab_spread_end(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_release_choose) {
    if (!((uint8_t)(ram8(g, DEFEATED_CRAB_COUNT) - 3u) & 0x80u)) {
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if ((uint8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 8u) & 0x80u) {
        bubble_crab_spread_begin(g);
        return;
    }
    set_obj8(g, ATTACK_STEP, 2u);
    start_anim(g, 0x0Fu);
    bubble_crab_release_begin(g);
}

ROUTINE(bubble_crab_release_begin) {
    if (animation_done(g)) {
        set_ram8(g, CRABS_ALLOWED, 1u);
        if (ram8(g, DEFEATED_CRAB_COUNT) == 0u) {
            set_ram8(g, CRABS_ALLOWED, 0u);
            set_obj8(g, ATTACK_STEP, 4u);
            set_obj8(g, CRAB_PICK, random8(g) & 3u);
            set_obj8(g, CRAB_TIMER, 0u);
        }
    }
    step_anim(g);
}

static void wait_before_end(Game *g) {
    set_obj8(g, CRAB_TIMER, 0x3Cu);
    start_anim(g, 0x12u);
}

ROUTINE(bubble_crab_release_small_crabs) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        set_ram8(g, 0x0000u, 2u);
        set_ram8(g, 0x0006u, 2u);
        set_ram16(g, 0x0002u, 0xFFFCu);
        set_ram16(g, 0x0004u, 0xFFF0u);
        bubble_crab_spawn_bubbles(g);
        find_enemy_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            add_ram8(g, slot + OBJ_ACTIVE, 1);
            set_ram8(g, slot + OBJ_TYPE, 0x25u);
            set_ram8(g, slot + OBJ_PARAM, 0u);
            set_ram8(g, slot + 0x36u, obj8(g, CRAB_PICK));
            set_ram8(g, slot + 0x37u, obj8(g, CRAB_TIMER));
            set_ram16(g, slot + 0x33u, g->dp);
        }
        drop_x_registers(g);
        add_obj8(g, CRAB_TIMER, 1);
        if (obj8(g, CRAB_TIMER) == 3u) {
            wait_before_end(g);
            set_obj8(g, ATTACK_STEP, 6u);
        }
    }
    step_anim(g);
}

static void end_at_once(Game *g) {
    add_obj8(g, CRAB_TIMER, -1);
    back_to_choose(g);
    step_anim(g);
}

ROUTINE(bubble_crab_release_end) {
    end_at_once(g);
}

ROUTINE(bubble_crab_spread_begin) {
    set_obj8(g, ATTACK_STEP, 0x0Au);
    start_anim(g, 0x0Fu);
    set_ram8(g, CRABS_ALLOWED, 1u);
    bubble_crab_spread_fire(g);
}

ROUTINE(bubble_crab_spread_fire) {
    if (animation_done(g)) {
        uint16_t at = 0u;
        set_ram8(g, 0x0000u, 5u);
        do {
            find_enemy_shot_slot(g);
            if (g->z) {
                uint16_t slot = g->x;
                add_ram8(g, slot + OBJ_ACTIVE, 1);
                set_ram8(g, slot + OBJ_TYPE, 9u);
                set_ram8(g, slot + OBJ_PARAM, 4u);
                set_ram16(g, slot + OBJ_X_SPEED, rom16(g, BUBBLE_CRAB_SPREAD_FIRE_X_SPEED + at));
                set_ram16(g, slot + OBJ_Y_SPEED, rom16(g, BUBBLE_CRAB_SPREAD_FIRE_Y_SPEED + at));
                set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
                set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
                set_ram16(g, slot + 0x37u, g->dp);
            }
            at = (uint16_t)(at + 4u);
            add_ram8(g, 0x0000u, -1);
        } while (ram8(g, 0x0000u) != 0u);
        g->y = at;
        drop_x_registers(g);
        wait_before_end(g);
        set_obj8(g, ATTACK_STEP, 0x0Cu);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_spread_end) {
    end_at_once(g);
}

ROUTINE(bubble_crab_raise_shield) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bubble_crab_raise_shield_begin(g); break;
    case 2u: bubble_crab_raise_shield_inflate(g); break;
    case 4u: bubble_crab_raise_shield_end(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_raise_shield_begin) {
    set_step_and_anim(g, 2u, 0x0Eu);
    bubble_crab_raise_shield_inflate(g);
}

ROUTINE(bubble_crab_raise_shield_inflate) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, SHIELD_STATE, 2u);
        shield_state(g, 0u);
        shield_state(g, 0x0Au);
        set_ram8(g, RIPPLE_ON, 1u);
        play_sound_here(g, 0x71u);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_raise_shield_end) {
    if (animation_done(g)) {
        end_walk(g);
    }
    step_anim(g);
}

static void restore_palette_bits(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, PALETTE_BITS)));
}

ROUTINE(bubble_crab_destroyed) {
    restore_palette_bits(g);
    if (!(obj8(g, SHIELD_STAG_SLOT) & 0x80u)) {
        step_anim(g);
        boss_explode(g);
        return;
    }
    leave_stage(g);
}

ROUTINE(bubble_crab_blink) {
    if (obj8(g, BLINK) == 0u) {
        return;
    }
    restore_palette_bits(g);
    if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    add_obj8(g, BLINK, -1);
    if (obj8(g, BLINK) == 0u) {
        restore_palette_bits(g);
    }
}

ROUTINE(bubble_crab_spawn_bubbles) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x1Cu);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram8(g, slot + OBJ_SUB_STATE, 0u);
        set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0002u)));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u)));
        set_ram8(g, slot + OBJ_STEP, ram8(g, 0x0006u));
    }
    drop_x_registers(g);
}

ROUTINE(bubble_crab_set_shield_state) {
    uint8_t state = (uint8_t)g->a;
    g->x = state;
    if (ram8(g, SHIELD_STATE) != 2u) {
        set_a8(g, ram8(g, SHIELD_STATE));
        return;
    }
    uint16_t shield = obj16(g, OBJ_TILE_SET);
    set_ram8(g, shield + 2u, state);
    set_ram8(g, shield + 3u, 0u);
    g->x = shield & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(bubble_crab_play_claw_sound) {
    uint8_t sub_state = obj8(g, OBJ_SUB_STATE);
    set_a8(g, sub_state);
    if ((sub_state == 0x10u || sub_state == 0x12u) && !(ram8(g, WRAM_FRAME_COUNTER) & 1u)) {
        play_sound_here(g, 0x72u);
    }
}

ROUTINE(crab_shield) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crab_shield_start(g); break;
    case 2u: crab_shield_run(g); break;
    default: break;
    }
}

ROUTINE(crab_shield_start) {
    set_obj8(g, OBJ_STATE, 2u);
    change_layers(g, false);
    set_obj8(g, OBJ_WEAKNESS, 0x0Bu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, 0x1EAAu, 0x0Au);
    set_obj8(g, WAVE_AT, 0u);
    bool own_stage = ram8(g, WRAM_STAGE) == 3u;
    set_obj16(g, OBJ_LAYER, own_stage ? 0x01E0u : 0x0120u);
    set_obj16(g, OBJ_ANIM_STEP, own_stage ? 0x0538u : 0x05D8u);
    set_hitbox(g, CRAB_SHIELD_START_HITBOX);
    for (uint32_t i = 0u; i < 7u; i++) {
        set_ram8(g, 0x08DFu + i, rom8(g, CRAB_SHIELD_START_DATA + i));
    }
    for (uint32_t i = 0u; i < 7u; i++) {
        set_ram8(g, 0x08E6u + i, rom8(g, CRAB_SHIELD_START_DATA_2 + i));
    }
    drop_x_registers(g);
    crab_shield_run(g);
}

ROUTINE(crab_shield_run) {
    uint32_t owner = 0x060000u + obj16(g, WALL_SLOT);
    set_obj16(g, OBJ_X, mem16(g, owner + OBJ_X));
    set_obj16(g, OBJ_Y, mem16(g, owner + OBJ_Y));
    drop_x_registers(g);
    back_layer_follow_object(g);
    set_obj8(g, PALETTE_BITS, obj8(g, PALETTE_BITS) ^ FACING_BIT);
    set_a8(g, ram8(g, SHIELD_STATE));
    if (ram8(g, SHIELD_STATE) == 0u) {
        return;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, OBJ_STEP, 0u);
    }
    if (ram8(g, RIPPLE_ON) != 0u) {
        set_ram8(g, RIPPLE_HDMA, 1u);
        set_obj8(g, RIPPLE_PHASE, (uint8_t)((obj8(g, RIPPLE_PHASE) + 1u) & 0x0Fu));
        crab_shield_build_ripple(g);
        crab_shield_set_x_hdma(g);
    } else {
        set_ram8(g, RIPPLE_HDMA, 0u);
        set_obj8(g, RIPPLE_PHASE, 0u);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: crab_shield_idle(g); break;
    case 0x2u: crab_shield_wobble(g); break;
    case 0x4u: crab_shield_land(g); break;
    case 0x6u: crab_shield_jump(g); break;
    case 0x8u: crab_shield_jump_top(g); break;
    case 0xAu: crab_shield_inflate(g); break;
    case 0xCu: crab_shield_burst(g); break;
    default: break;
    }
}

ROUTINE(crab_shield_idle) {
    set_ram8(g, WALL_HDMA, 0u);
}

static void wave_then_draw(Game *g, Step begin, Step step, Step build) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: begin(g); break;
    case 2u: step(g); break;
    default: break;
    }
    build(g);
    crab_shield_set_y_hdma(g);
}

ROUTINE(crab_shield_wobble) {
    wave_then_draw(g, crab_shield_wobble_begin, crab_shield_wobble_step, crab_shield_build_wobble);
}

ROUTINE(crab_shield_land) {
    wave_then_draw(g, crab_shield_land_begin, crab_shield_wobble_step, crab_shield_build_wobble);
}

ROUTINE(crab_shield_jump) {
    wave_then_draw(g, crab_shield_jump_begin, crab_shield_jump_step, crab_shield_build_jump);
}

ROUTINE(crab_shield_jump_top) {
    wave_then_draw(g, crab_shield_jump_top_begin, crab_shield_jump_step, crab_shield_build_jump);
    g->x = (uint8_t)(obj8(g, WAVE_AT) + 1u);
    set_a8(g, rom8(g, CRAB_SHIELD_JUMP_TOP_DATA + g->x));
    if (g->a & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        crab_shield_wobble_begin(g);
    }
}

static void start_wave(Game *g, uint8_t at) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, WAVE_AT, at);
    set_obj8(g, WAVE_WAIT, 0u);
}

ROUTINE(crab_shield_wobble_begin) {
    start_wave(g, 0u);
}

ROUTINE(crab_shield_land_begin) {
    start_wave(g, 0x0Cu);
}

ROUTINE(crab_shield_jump_begin) {
    start_wave(g, 0u);
}

ROUTINE(crab_shield_jump_top_begin) {
    start_wave(g, (uint8_t)(0x1Fu - obj8(g, WAVE_AT)));
}

static void advance_wave(Game *g, uint32_t table) {
    set_ram8(g, WALL_HDMA, 1u);
    if (obj8(g, WAVE_WAIT) == 1u) {
        set_obj8(g, WAVE_WAIT, 0u);
        g->x = (uint8_t)(obj8(g, WAVE_AT) + 1u);
        if (rom8(g, table + g->x) & 0x80u) {
            return;
        }
        set_obj8(g, WAVE_AT, (uint8_t)g->x);
    }
    add_obj8(g, WAVE_WAIT, 1);
}

ROUTINE(crab_shield_wobble_step) {
    advance_wave(g, CRAB_SHIELD_WOBBLE_STEP_DATA);
}

ROUTINE(crab_shield_jump_step) {
    advance_wave(g, CRAB_SHIELD_JUMP_STEP_DATA);
}

ROUTINE(crab_shield_burst) {
    set_ram8(g, WALL_HDMA, 1u);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crab_shield_burst_begin(g); break;
    case 2u: crab_shield_burst_step(g); break;
    default: break;
    }
}

ROUTINE(crab_shield_burst_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, WAVE_AT, 2u);
    set_ram16(g, SHIELD_STATE, 1u);
    crab_shield_burst_step(g);
}

ROUTINE(crab_shield_burst_step) {
    uint16_t width = (uint16_t)(obj16(g, WAVE_AT) + 4u);
    set_obj16(g, WAVE_AT, width);
    if ((uint16_t)(width - 0x30u) & 0x8000u) {
        crab_shield_set_opening(g);
        return;
    }
    back_to_choose(g);
    set_ram8(g, SHIELD_STATE, 0u);
    crab_shield_load_palette(g);
    uint16_t owner = obj16(g, WALL_SLOT);
    set_ram8(g, owner + OBJ_INVULNERABLE, 0u);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    change_layers(g, false);
}

ROUTINE(crab_shield_inflate) {
    set_ram8(g, WALL_HDMA, 1u);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crab_shield_inflate_begin(g); break;
    case 2u: crab_shield_inflate_step(g); break;
    default: break;
    }
}

ROUTINE(crab_shield_inflate_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, WAVE_AT, 0x002Eu);
    crab_shield_load_palette(g);
    change_layers(g, true);
    set_obj8(g, OBJ_HEALTH, 0x23u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    uint16_t owner = obj16(g, WALL_SLOT);
    set_ram8(g, owner + OBJ_INVULNERABLE, 1u);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    crab_shield_inflate_step(g);
}

ROUTINE(crab_shield_inflate_step) {
    set_obj16(g, WAVE_AT, (uint16_t)(obj16(g, WAVE_AT) - 1u));
    if ((uint16_t)(obj16(g, WAVE_AT) - 1u) == 0u) {
        add_obj8(g, WAVE_AT, -1);
        back_to_choose(g);
        return;
    }
    crab_shield_set_opening(g);
}

static uint16_t lines_per_row(Game *g, uint8_t rows) {
    reg_write16(g, 0x4204u, 0x0038u);
    reg_write8(g, 0x4206u, rows);
    uint16_t low = reg_read8(g, 0x4214u);
    return (uint16_t)(low | (reg_read8(g, 0x4215u) << 8));
}

static bool use_second_table(const Game *g) {
    return (obj16(g, BLINK) & 0x4000u) != 0u;
}

static void fill_rows(Game *g, uint16_t height, int step) {
    set_obj16(g, ROWS_LEFT, ram16(g, 0x0000u));
    for (;;) {
        set_obj16(g, ROWS_LEFT, (uint16_t)(obj16(g, ROWS_LEFT) - 1u));
        if (obj16(g, ROWS_LEFT) & 0x8000u) {
            break;
        }
        uint16_t lines = ram16(g, 0x0002u);
        do {
            set_ram16(g, HEIGHTS + g->x, height);
            g->x = (uint16_t)(g->x + 2u);
            lines--;
        } while (lines != 0u);
        height = (uint16_t)(height + step);
    }
}

static void build_curve(Game *g, uint32_t table, int first_step) {
    uint16_t at = obj8(g, WAVE_AT);
    uint16_t rows = rom8(g, table + at);
    set_ram16(g, 0x0000u, rows);
    set_ram16(g, 0x0002u, lines_per_row(g, (uint8_t)rows));
    g->x = use_second_table(g) ? SECOND_TABLE : 0u;
    set_ram16(g, HEIGHTS + 224u + g->x, ram16(g, WRAM_BACK_LAYER_Y));
    uint16_t height = ram16(g, WRAM_BACK_LAYER_Y);
    if (first_step > 0) {
        height = (uint16_t)(height - ram16(g, 0x0000u));
    }
    fill_rows(g, height, first_step);
    height = ram16(g, WRAM_BACK_LAYER_Y);
    if (first_step < 0) {
        height = (uint16_t)(height - ram16(g, 0x0000u));
    }
    fill_rows(g, height, -first_step);
    set_ram16(g, 0x0002u, g->x);
    uint16_t rest = (uint16_t)(0x00E0u - ram16(g, 0x0002u));
    if (rest & 0x8000u) {
        rest = (uint16_t)(rest + 0x00E0u);
    }
    height = ram16(g, WRAM_BACK_LAYER_Y);
    for (;;) {
        rest--;
        if (rest & 0x8000u) {
            break;
        }
        set_ram16(g, HEIGHTS + g->x, height);
        g->x = (uint16_t)(g->x + 2u);
    }
    g->y = rest;
    g->a = height;
}

ROUTINE(crab_shield_build_wobble) {
    build_curve(g, CRAB_SHIELD_WOBBLE_STEP_DATA, -1);
}

ROUTINE(crab_shield_build_jump) {
    build_curve(g, CRAB_SHIELD_JUMP_STEP_DATA, 1);
}

ROUTINE(crab_shield_build_ripple) {
    uint16_t x = use_second_table(g) ? SECOND_TABLE : 0u;
    set_ram16(g, RIPPLE_EXTRA + x, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, 0x0002u, (uint16_t)(obj8(g, RIPPLE_PHASE) << 4));
    set_obj16(g, ROWS_LEFT, 0x0010u);
    for (;;) {
        uint16_t shift = rom8(g, CRAB_SHIELD_BUILD_RIPPLE_DATA + ram16(g, 0x0002u));
        if (shift & 0x80u) {
            shift |= 0xFF00u;
        }
        set_ram16(g, 0x0000u, shift);
        g->a = (uint16_t)(ram16(g, WRAM_BACK_LAYER_X) + shift);
        set_obj16(g, ROWS_LEFT, (uint16_t)(obj16(g, ROWS_LEFT) - 1u));
        if (obj16(g, ROWS_LEFT) & 0x8000u) {
            break;
        }
        for (int i = 0; i < 7; i++) {
            set_ram16(g, RIPPLE_LINES + x, g->a);
            x = (uint16_t)(x + 2u);
        }
        add_ram16(g, 0x0002u, 1);
    }
    g->x = x;
}

static void add_line_entry(Game *g, uint16_t count, uint16_t source) {
    set_ram16(g, LINE_COUNT + g->x, count);
    set_ram16(g, LINE_SOURCE + g->x, (uint16_t)(source + ram16(g, 0x0000u)));
    g->x = (uint16_t)(g->x + 3u);
}

static void add_lines(Game *g, uint16_t source) {
    uint16_t lines = g->a;
    if (lines >= 0x007Fu) {
        if (lines >= 0x00E0u) {
            lines = 0x00E0u;
        }
        lines = (uint16_t)(lines - 0x007Fu);
        g->y = lines;
        add_line_entry(g, 0x007Fu, source);
    }
    add_line_entry(g, lines, source);
    g->a = (uint16_t)(source + ram16(g, 0x0000u));
}

ROUTINE(crab_shield_add_y_lines) {
    add_lines(g, 0xD0E0u);
}

ROUTINE(crab_shield_add_x_lines) {
    add_lines(g, 0xD2E0u);
}

static uint16_t top_line(Game *g, uint16_t above) {
    uint32_t owner = 0x060000u + obj16(g, WALL_SLOT);
    uint16_t line = (uint16_t)(mem16(g, owner + OBJ_Y) - above - ram16(g, WRAM_CAMERA_Y));
    return (line & 0x8000u) ? 0u : line;
}

static uint16_t lines_below(Game *g, uint16_t below) {
    uint32_t owner = 0x060000u + obj16(g, WALL_SLOT);
    set_ram16(g, 0x0002u, (uint16_t)(mem16(g, owner + OBJ_Y) + below));
    return (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00E0u - ram16(g, 0x0002u));
}

static void set_line_table(Game *g, uint16_t at, uint16_t source, Step add) {
    set_ram16(g, 0x0000u, use_second_table(g) ? SECOND_TABLE : 0u);
    g->x = at;
    g->a = top_line(g, 0x38u);
    add(g);
    add_line_entry(g, 0x00F0u, source);
    g->a = lines_below(g, 0x38u);
    if (!(g->a & 0x8000u)) {
        add(g);
    }
    set_ram16(g, LINE_COUNT + g->x, 0u);
    drop_x_registers(g);
}

ROUTINE(crab_shield_set_y_hdma) {
    set_line_table(g, 0x0010u, 0xD000u, crab_shield_add_y_lines);
}

ROUTINE(crab_shield_set_x_hdma) {
    set_line_table(g, 0x0030u, 0xD200u, crab_shield_add_x_lines);
}

static void add_opening_entry(Game *g, uint16_t count, uint16_t source) {
    set_ram16(g, LINE_COUNT + g->x, count);
    set_ram16(g, LINE_SOURCE + g->x, source);
    g->x = (uint16_t)(g->x + 3u);
}

ROUTINE(crab_shield_set_opening) {
    set_ram16(g, HEIGHTS + 192u, ram16(g, WRAM_BACK_LAYER_Y));
    set_ram16(g, HEIGHTS + 194u, (uint16_t)(ram16(g, WRAM_BACK_LAYER_Y) + 0x60u));
    g->x = 0x0010u;
    add_opening_entry(g, top_line(g, 0x30u), 0xD0C0u);
    uint16_t width = obj16(g, WAVE_AT);
    add_opening_entry(g, width, 0xD0C2u);
    uint16_t middle = (uint16_t)(0x60u - width);
    middle = (uint16_t)(middle - width - (width > 0x60u ? 1u : 0u));
    add_opening_entry(g, middle, 0xD0C0u);
    add_opening_entry(g, width, 0xD0C2u);
    uint16_t rest = lines_below(g, 0x30u);
    if (!(rest & 0x8000u)) {
        add_opening_entry(g, rest, 0xD0C0u);
    }
    set_ram16(g, LINE_COUNT + g->x, 0u);
    g->a = rest;
    drop_x_registers(g);
}

ROUTINE(crab_shield_load_palette) {
    g->y = ram8(g, SHIELD_STATE) != 0u ? 0x60u : 0u;
    set_obj16(g, 0x36u, 0xB680u);
    set_obj8(g, 0x38u, 5u);
    set_ram16(g, 0x0000u, 0x0010u);
    g->x = 0u;
    do {
        uint32_t source = obj16(g, 0x36u) | ((uint32_t)obj8(g, 0x38u) << 16);
        set_ram16(g, WRAM_PALETTE + 384u + g->x, mem16(g, source + g->y));
        g->x = (uint16_t)(g->x + 2u);
        g->y = (uint16_t)(g->y + 2u);
        add_ram16(g, 0x0000u, -1);
    } while (ram16(g, 0x0000u) != 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    set_a8(g, ram8(g, WRAM_PALETTE_DIRTY));
}
