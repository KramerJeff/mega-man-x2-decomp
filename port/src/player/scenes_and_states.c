#include "common.h"

#define TILE_WATER_SURFACE 0x0Eu
#define TILE_SPIKES 0x3Eu
#define TILE_DEADLY 0x3Fu
#define TILE_NO_SLIDE 0x36u
#define TILE_LADDER_TOP 0x13u
#define TILE_ROOF_EDGE 0x33u
#define TILE_LADDER_FOOT 0x3Bu
#define PLAYER_UNUSED_FRAME 0x19u
#define PLAYER_GOT_WEAPON 0x8Cu
#define PART_SLOT_0 0x0AE8u
#define PART_SLOT_1 0x0B08u
#define PART_SLOT_2 0x0B28u
#define BIKE_STATE_A 0x1E62u
#define BIKE_STATE_B 0x1E64u
#define LEAVE_TARGET_X 0x1E5Du
#define STAGE_CLEAR_FLAG 0x1F39u
#define LEFT_WINDOW_LEFT 0x2126u
#define LEFT_WINDOW_RIGHT 0x2127u
#define MAIN_LAYERS_REGISTER 0x212Cu
#define BIKE_WINDOW_LEFT 0x91u
#define BIKE_WINDOW_RIGHT 0x92u
#define SHOT_MUZZLE 0x3Cu
#define SOUND_DEATH 0x0Fu
#define SOUND_TELEPORT 0x11u
#define SOUND_AURA 0x1Du
#define SOUND_FLAME_DASH 0x3Au
#define BODY_AND_LEG_ARMOUR 0x000Au

static void next_step(Game *g) {
    set_obj8(g, PLAYER_STEP, 2u);
}

static void go_to_step(Game *g, uint8_t step) {
    set_obj8(g, PLAYER_STEP, step);
}

static void bump(Game *g, uint32_t field) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) + 1u));
}

static bool first_call(Game *g) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x != 0u) {
        return false;
    }
    bump(g, PLAYER_STEP);
    return true;
}

static uint8_t phase(Game *g) {
    g->x = obj8(g, PLAYER_STEP);
    return (uint8_t)g->x;
}

static void narrow_x(Game *g) {
    g->x &= 0xFFu;
}

static void stop_speed(Game *g, uint32_t speed) {
    set_obj16(g, speed, 0u);
}

static uint8_t probe(Game *g, uint8_t down) {
    set_obj8(g, PLAYER_PROBE_Y, down);
    player_probe(g);
    return (uint8_t)g->a;
}

static uint16_t ahead_of_camera(const Game *g, uint16_t across) {
    return (uint16_t)(ram16(g, WRAM_CAMERA_X) + across);
}

static uint16_t on_screen_x(const Game *g) {
    return (uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X));
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t gap = (uint16_t)(from - to);
    return (gap & 0x8000u) ? (uint16_t)(0u - gap) : gap;
}

static void fall_no_faster(Game *g) {
    uint16_t fastest = obj16(g, PLAYER_MAX_FALL_SPEED);
    if (((uint16_t)(fastest - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, fastest);
    }
}

static bool new_effect(Game *g, uint8_t type) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, type);
    return true;
}

static void place_slot(Game *g, uint16_t x, uint16_t y) {
    set_field16(g, g->x, OBJ_X, x);
    set_field16(g, g->x, OBJ_Y, y);
}

static void keep_camera_here(Game *g, uint32_t min, uint32_t max, uint32_t camera) {
    set_ram16(g, min, ram16(g, camera));
    set_ram16(g, max, ram16(g, camera));
}

static void centre_speed(Game *g, uint16_t speed) {
    set_obj16(g, PLAYER_X_SPEED, speed);
}

ROUTINE(player_arrive) {
    switch (phase(g)) {
    case 0u: player_arrive_begin(g); break;
    case 2u: player_arrive_drop(g); break;
    case 4u: player_arrive_pose(g); break;
    default: break;
    }
}

ROUTINE(player_arrive_begin) {
    next_step(g);
    set_obj8(g, PLAYER_TERRAIN_TOUCH, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    stop_speed(g, PLAYER_X_SPEED);
    set_obj16(g, PLAYER_Y_SPEED, 0xF800u);
    if (ram8(g, WRAM_ENDING_STARTED) == 0u) {
        play_sound_centred(g, 0x10u);
    }
    set_anim_here(g, 0x6Fu);
}

ROUTINE(player_arrive_drop) {
    if (obj8(g, PLAYER_TERRAIN_OFF) != 0u) {
        count_down(g, PLAYER_TERRAIN_OFF);
    }
    if (on_floor(g)) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        set_anim_here(g, 0x70u);
        return;
    }
    player_move(g);
}

ROUTINE(player_arrive_pose) {
    if (frame_done(g)) {
        reset_camera_bottom(g);
        player_to_stand(g);
        return;
    }
    player_step_anim(g);
}

ROUTINE(player_die) {
    switch (phase(g)) {
    case 0u: player_die_begin(g); break;
    case 2u: player_die_wait(g); break;
    case 4u: player_die_fade(g); break;
    case 6u: player_die_done(g); break;
    default: break;
    }
}

ROUTINE(player_die_begin) {
    next_step(g);
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x10u) {
        giga_crush_restore(g);
    }
    set_ram16(g, WRAM_FREEZE_SHOTS, 0x0101u);
    set_ram16(g, WRAM_FREEZE_ENEMIES, 0x0101u);
    set_ram16(g, WRAM_FREEZE_EFFECTS, 0x0101u);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
    set_ram8(g, WRAM_FREEZE_CAMERA, (uint8_t)PLAYER_TILES);
    load_weapon_palette(g);
    set_obj8(g, PLAYER_BLINK_TIMER, 0u);
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x1Eu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0x1Eu);
    spawn_hurt_flash(g);
    set_armour_sprites(g);
    set_anim_here(g, 0x6Cu);
}

ROUTINE(player_die_wait) {
    if (obj8(g, PLAYER_SCENE_TIMER) == 2u) {
        clear_bits(g, PLAYER_ATTR, 0x0Eu);
    }
    if (count_down(g, PLAYER_SCENE_TIMER) != 0u) {
        return;
    }
    go_to_step(g, 4u);
    play_sound_centred(g, SOUND_DEATH);
    set_obj8(g, PLAYER_UNUSED_FRAME, 0u);
    set_obj8(g, PLAYER_VISIBLE, 0u);
    set_ram8(g, PART_SLOT_0, 0u);
    set_ram8(g, PART_SLOT_1, 0u);
    set_ram8(g, PART_SLOT_2, 0u);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    set_obj8(g, PLAYER_NEXT_FACING, 0x3Cu);
    set_obj8(g, PLAYER_SCENE_TIMER, 0xA0u);
    g->y = 4u;
    queue_uploads_long(g);
    set_ram8(g, 0u, 0u);
    spawn_death_ring(g);
}

ROUTINE(spawn_death_ring) {
    for (g->y = 7u; g->y < 8u; g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0x0Eu);
        set_field8(g, g->x, OBJ_PARAM, (uint8_t)(g->y + ram8(g, 0u)));
        place_slot(g, obj16(g, PLAYER_X), obj16(g, PLAYER_Y));
    }
    narrow_x(g);
    g->y &= 0xFFu;
}

ROUTINE(player_die_fade) {
    uint8_t timer;
    if (count_down(g, PLAYER_NEXT_FACING) == 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, 3u);
        fade_palette_white(g);
    }
    timer = obj8(g, PLAYER_SCENE_TIMER);
    if (timer >= 1u && (timer & 0x1Fu) == 0u) {
        set_ram8(g, 0u, 8u);
        spawn_death_ring(g);
    }
    if (count_down(g, PLAYER_SCENE_TIMER) == 0u) {
        go_to_step(g, 6u);
        add_ram8(g, WRAM_DEATH_DONE, 1);
        set_ram16(g, WRAM_BOSS_OBJECT, 0u);
    }
}

ROUTINE(player_die_done) {
    (void)g;
}

ROUTINE(player_held_still) {
    if (first_call(g)) {
        set_anim_here(g, 0x6Du);
        return;
    }
    player_step_anim(g);
}

ROUTINE(player_no_state) {
    (void)g;
}

ROUTINE(player_grabbed) {
    if (obj8(g, PLAYER_FLOOR_SNAP_OFF) == 0u) {
        step_anim(g);
    }
}

ROUTINE(player_scene_wait) {
    switch (phase(g)) {
    case 0u: player_scene_wait_begin(g); break;
    case 2u: player_scene_wait_fall(g); break;
    case 4u: player_scene_wait_stand(g); break;
    default: break;
    }
}

ROUTINE(player_scene_wait_begin) {
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x49u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    if (!on_floor(g)) {
        next_step(g);
        set_anim_here(g, 0x4Fu);
        set_state_speed(g);
        return;
    }
    go_to_step(g, 4u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_DASHING, 0u);
    set_anim_here(g, 0x49u);
}

ROUTINE(player_scene_wait_fall) {
    if (on_floor(g)) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        set_anim_here(g, 0x49u);
        return;
    }
    player_move_brake(g);
    fall_no_faster(g);
}

ROUTINE(player_scene_wait_stand) {
    if (obj8(g, PLAYER_SUB_STATE) != 0x46u && !on_floor(g)) {
        go_to_step(g, 0u);
    }
    player_step_anim(g);
}

ROUTINE(player_water_jump) {
    if (first_call(g)) {
        set_obj8(g, PLAYER_TIMER, 2u);
        posed_anim(g, 0x07u);
    }
    if (count_down(g, PLAYER_TIMER) == 0u) {
        player_to_jump(g);
    }
}

static void ask_for_second_shot(Game *g) {
    if (pressed(g, PAD_SHOOT)) {
        set_bits(g, PLAYER_MOVE_FLAGS, 0x02u);
    }
}

static bool wants_second_shot(Game *g) {
    return (obj8(g, PLAYER_FRAME_FLAGS) & 0x10u) != 0u && (obj8(g, PLAYER_MOVE_FLAGS) & 0x02u) != 0u;
}

static void set_muzzle(Game *g, uint8_t muzzle) {
    set_field8(g, g->x, SHOT_MUZZLE, muzzle);
    set_ram8(g, WRAM_PLAYER_MUZZLE, muzzle);
    narrow_x(g);
}

static void take_off_shooting(Game *g) {
    player_jump_while_shooting(g);
}

static bool leaves_floor(Game *g, void (*airborne)(Game *g)) {
    if (pressed(g, PAD_JUMP)) {
        take_off_shooting(g);
        airborne(g);
        return true;
    }
    if (!on_floor(g)) {
        take_off_shooting(g);
        stop_speed(g, PLAYER_Y_SPEED);
        airborne(g);
        return true;
    }
    return false;
}

static void finish_shot_or_step(Game *g) {
    if (frame_done(g)) {
        clear_shooting_flag(g);
        player_to_stand(g);
        return;
    }
    player_step_anim(g);
}

ROUTINE(player_first_shot) {
    ask_for_second_shot(g);
    switch (phase(g)) {
    case 0u: player_first_shot_begin(g); break;
    case 2u: player_first_shot_step(g); break;
    case 4u: player_first_shot_done(g); break;
    default: break;
    }
}

ROUTINE(player_first_shot_begin) {
    next_step(g);
    set_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    set_anim_here(g, (uint8_t)(0x29u + obj8(g, PLAYER_DOUBLE_SHOT_PHASE)));
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    player_first_shot_step(g);
}

static void to_air_first_shot(Game *g) {
    player_to_air_first_shot(g);
}

ROUTINE(player_first_shot_step) {
    if (leaves_floor(g, to_air_first_shot)) {
        return;
    }
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        find_shot_slot(g);
        if (g->z) {
            fire_first_shot(g);
            set_muzzle(g, 0x52u);
        }
    }
    if (wants_second_shot(g)) {
        read_facing(g);
        player_to_second_shot(g);
        return;
    }
    finish_shot_or_step(g);
}

ROUTINE(player_first_shot_done) {
    (void)g;
}

ROUTINE(player_second_shot) {
    switch (phase(g)) {
    case 0u: player_second_shot_begin(g); break;
    case 2u: player_second_shot_step(g); break;
    case 4u: player_second_shot_done(g); break;
    default: break;
    }
}

static uint8_t second_shot_pose(Game *g, uint8_t plain, uint8_t queued) {
    uint8_t pose = plain;
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x02u) {
        clear_bits(g, PLAYER_MOVE_FLAGS, 0x02u);
        pose = queued;
    }
    g->x = pose;
    return (uint8_t)(pose + obj8(g, PLAYER_DOUBLE_SHOT_PHASE));
}

ROUTINE(player_second_shot_begin) {
    next_step(g);
    set_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    set_anim_here(g, second_shot_pose(g, 0x2Fu, 0x23u));
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    player_second_shot_step(g);
}

ROUTINE(player_second_shot_step) {
    if (leaves_floor(g, player_to_air_second_shot)) {
        return;
    }
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        find_shot_slot(g);
        if (g->z) {
            fire_second_shot(g);
            set_muzzle(g, 0x5Eu);
        }
    }
    finish_shot_or_step(g);
}

ROUTINE(player_second_shot_done) {
    (void)g;
}

ROUTINE(player_bike_arrive) {
    spawn_bike_debris(g);
    switch (phase(g)) {
    case 0x0u: bike_arrive_begin(g); break;
    case 0x2u: bike_arrive_enter(g); break;
    case 0x4u: bike_arrive_cross(g); break;
    case 0x6u: bike_arrive_leap(g); break;
    case 0x8u: bike_arrive_fall(g); break;
    case 0xAu: bike_arrive_wait(g); break;
    case 0xCu: bike_arrive_ramp(g); break;
    default: break;
    }
}

static void hide_behind_scene(Game *g) {
    next_step(g);
    set_obj8(g, PLAYER_INVULNERABLE, 2u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 2u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 2u);
}

ROUTINE(bike_arrive_begin) {
    hide_behind_scene(g);
    set_obj8(g, PLAYER_TIMER, 1u);
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 1u);
    spawn_bike_parts(g);
    centre_speed(g, 0x0600u);
    set_ram16(g, WRAM_SCENE_VARS + 1u, ram16(g, WRAM_RANDOM_SEED));
    set_ram16(g, WRAM_RANDOM_SEED, 0x0D37u);
    set_anim_here(g, 0x7Bu);
}

static void set_bike_states(Game *g, uint8_t first, uint8_t second) {
    set_ram8(g, BIKE_STATE_B, second);
    set_ram8(g, BIKE_STATE_A, first);
}

ROUTINE(bike_arrive_enter) {
    bike_shake(g);
    if (ahead_of_camera(g, 0x00A0u) < obj16(g, PLAYER_X)) {
        set_bike_states(g, 1u, 7u);
        go_to_step(g, 4u);
    }
    spawn_bike_exhaust(g);
}

ROUTINE(bike_arrive_cross) {
    if (obj16(g, PLAYER_X) > 0x0D40u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ahead_of_camera(g, 0x0200u));
        centre_speed(g, 0x0500u);
        set_bike_states(g, 6u, 8u);
        go_to_step(g, 0x0Cu);
        return;
    }
    spawn_bike_exhaust(g);
    bike_shake(g);
}

ROUTINE(bike_arrive_ramp) {
    if (obj16(g, PLAYER_X) > 0x0EA0u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0F60u);
        centre_speed(g, 0x0600u);
        set_obj16(g, PLAYER_Y_SPEED, 0x0553u);
        set_bike_states(g, 8u, 8u);
        go_to_step(g, 6u);
        set_anim_here(g, 0x4Au);
        return;
    }
    player_step_anim(g);
    spawn_bike_exhaust(g);
    bike_shake(g);
}

ROUTINE(bike_arrive_leap) {
    if (obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) {
        go_to_step(g, 8u);
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        set_a8(g, 0x4Du);
        player_step_anim(g);
    }
    player_step_anim(g);
    player_move_brake(g);
}

ROUTINE(bike_arrive_fall) {
    if ((obj8(g, PLAYER_TERRAIN_TOUCH) & SIDE_FLOOR) == 0u) {
        player_move_brake(g);
        player_step_anim(g);
        return;
    }
    go_to_step(g, 0x0Au);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x78u);
    set_bike_states(g, 2u, 8u);
    if (new_effect(g, 0x0Au)) {
        set_field8(g, g->x, OBJ_PARAM, 1u);
    }
    narrow_x(g);
    set_anim_here(g, 0x49u);
}

ROUTINE(bike_arrive_wait) {
    if (count_down(g, PLAYER_SCENE_TIMER) != 0u) {
        return;
    }
    set_obj8(g, PLAYER_INVULNERABLE, 0u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_ram8(g, WRAM_RANDOM_SEED, ram8(g, WRAM_SCENE_VARS + 1u));
    set_ram8(g, WRAM_RANDOM_SEED + 1u, ram8(g, WRAM_SCENE_VARS + 2u));
    player_to_stand(g);
}

ROUTINE(bike_shake) {
    if (count_down(g, PLAYER_SCENE_TIMER) == 0u) {
        set_obj8(g, PLAYER_SCENE_TIMER, 2u);
        set_obj16(g, PLAYER_Y_SPEED, (uint16_t)(0u - obj16(g, PLAYER_Y_SPEED)));
    }
    player_move(g);
}

ROUTINE(spawn_bike_debris) {
    if (obj16(g, PLAYER_X) >= 0x0F00u || count_down(g, PLAYER_TIMER) != 0u) {
        return;
    }
    random(g);
    set_obj8(g, PLAYER_TIMER, (uint8_t)((g->a & 0x0Fu) + 1u));
    if (new_effect(g, 0x14u)) {
        set_field8(g, g->x, OBJ_PARAM, 3u);
    }
    narrow_x(g);
}

ROUTINE(spawn_bike_exhaust) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    if (new_effect(g, 0x10u)) {
        set_field8(g, g->x, OBJ_PARAM, 6u);
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)(obj8(g, PLAYER_FACING) | 0x20u));
        set_field8(g, g->x, OBJ_SUB_STATE, 0x0Au);
        set_field16(g, g->x, OBJ_X_SPEED, (uint16_t)(obj16(g, PLAYER_X_SPEED) + 0xFF80u));
        place_slot(g, (uint16_t)(obj16(g, PLAYER_X) + 0xFFE0u), (uint16_t)(obj16(g, PLAYER_Y) + 7u));
    }
    narrow_x(g);
    g->y &= 0xFFu;
}

static bool new_bike_part(Game *g, uint32_t which) {
    if (!new_effect(g, 0x14u)) {
        return false;
    }
    set_field8(g, g->x, OBJ_PARAM, ram8(g, which));
    return true;
}

ROUTINE(spawn_bike_parts) {
    if (new_bike_part(g, 0u)) {
        new_bike_part(g, 1u);
    }
    narrow_x(g);
    set_obj16(g, PLAYER_X, ahead_of_camera(g, 0xFFE0u));
    set_obj16(g, PLAYER_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0093u));
    set_obj16(g, PLAYER_Y_SPEED, 0x0100u);
    set_obj16(g, PLAYER_Y_ACCEL, 0x0040u);
    set_obj8(g, PLAYER_SCENE_TIMER, 2u);
}

ROUTINE(player_bike_ending) {
    switch (phase(g)) {
    case 0x0u: bike_ending_begin(g); break;
    case 0x2u: bike_ending_open(g); break;
    case 0x4u: bike_ending_wait(g); break;
    case 0x6u: bike_ending_widen(g); break;
    case 0x8u: bike_ending_text(g); break;
    case 0xAu: bike_ending_close(g); break;
    case 0xCu: bike_ending_done(g); break;
    default: break;
    }
}

static void set_window_left(Game *g, uint8_t edge) {
    reg_write8(g, LEFT_WINDOW_LEFT, edge);
}

static void set_window_right(Game *g, uint8_t edge) {
    reg_write8(g, LEFT_WINDOW_RIGHT, edge);
}

static void spawn_ending_props(Game *g) {
    if (new_effect(g, 0x14u)) {
        set_field8(g, g->x, OBJ_PARAM, 4u);
    }
    if (new_effect(g, 0x44u)) {
        set_field8(g, g->x, OBJ_PARAM, 0u);
        place_slot(g, 0x1000u, 0x0490u);
    }
    if (new_effect(g, 0x28u)) {
        place_slot(g, 0x1E80u, 0x0480u);
    }
    narrow_x(g);
}

ROUTINE(bike_ending_begin) {
    hide_behind_scene(g);
    g->y = 0x0Eu;
    load_palette_set(g);
    spawn_ending_props(g);
    stop_speed(g, PLAYER_Y_SPEED);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x00C0u);
    centre_speed(g, 0xFF00u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x33u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x03u);
    reg_write8(g, MAIN_LAYERS_REGISTER, 0x13u);
    set_obj8(g, BIKE_WINDOW_LEFT, 0u);
    set_window_left(g, 0u);
    set_obj8(g, BIKE_WINDOW_RIGHT, 0xFFu);
    set_window_right(g, 0xFFu);
    set_obj8(g, PLAYER_SCENE_TIMER, 2u);
    set_a8(g, 0xE0u);
    start_message(g);
    set_ram8(g, WRAM_MESSAGE_SCROLL_SPEED, 1u);
    set_anim_here(g, 0x7Bu);
}

ROUTINE(bike_ending_open) {
    uint8_t left = obj8(g, BIKE_WINDOW_LEFT);
    uint8_t right = obj8(g, BIKE_WINDOW_RIGHT);
    if (left >= 0x60u) {
        if (right != 0xE0u) {
            right--;
            set_obj8(g, BIKE_WINDOW_RIGHT, right);
            set_window_right(g, right);
        }
    }
    left = obj8(g, BIKE_WINDOW_LEFT);
    if (left == 0x80u) {
        go_to_step(g, 4u);
    } else {
        left++;
        set_obj8(g, BIKE_WINDOW_LEFT, left);
        set_window_left(g, left);
    }
    bike_shake(g);
}

ROUTINE(bike_ending_wait) {
    if (ram8(g, WRAM_MESSAGE_CUE) != 0u) {
        go_to_step(g, 6u);
        set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0060u);
    }
    bike_shake(g);
}

static uint8_t slide_edge(Game *g, uint32_t edge, int by, uint32_t window) {
    uint8_t at = (uint8_t)(obj8(g, edge) + by);
    set_obj8(g, edge, at);
    reg_write8(g, window, at);
    return at;
}

ROUTINE(bike_ending_widen) {
    slide_edge(g, BIKE_WINDOW_RIGHT, -1, LEFT_WINDOW_RIGHT);
    if (slide_edge(g, BIKE_WINDOW_LEFT, -1, LEFT_WINDOW_LEFT) == 0x20u) {
        go_to_step(g, 8u);
    }
    bike_shake(g);
}

ROUTINE(bike_ending_text) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        go_to_step(g, 0x0Au);
    }
    bike_shake(g);
}

ROUTINE(bike_ending_close) {
    slide_edge(g, BIKE_WINDOW_LEFT, 1, LEFT_WINDOW_LEFT);
    if (slide_edge(g, BIKE_WINDOW_RIGHT, -1, LEFT_WINDOW_RIGHT) < obj8(g, BIKE_WINDOW_LEFT)) {
        go_to_step(g, 0x0Cu);
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
    bike_shake(g);
}

ROUTINE(bike_ending_done) {
    (void)g;
}

ROUTINE(player_bike_opening) {
    switch (phase(g)) {
    case 0u: bike_opening_begin(g); break;
    case 2u: bike_opening_enter(g); break;
    case 4u: bike_opening_drift_back(g); break;
    case 6u: bike_opening_drift_forward(g); break;
    default: break;
    }
}

ROUTINE(bike_opening_begin) {
    next_step(g);
    set_ram8(g, 0u, 4u);
    set_ram8(g, 1u, 5u);
    spawn_bike_parts(g);
    centre_speed(g, 0x04C0u);
    set_anim_here(g, 0x7Bu);
}

static void ride_along(Game *g) {
    bike_shake(g);
    spawn_bike_exhaust(g);
}

static void drift_to(Game *g, uint8_t step, uint8_t speed) {
    go_to_step(g, step);
    set_obj8(g, PLAYER_X_SPEED + 1u, speed);
}

ROUTINE(bike_opening_enter) {
    if (ahead_of_camera(g, 0x0080u) < obj16(g, PLAYER_X)) {
        drift_to(g, 4u, 2u);
    }
    ride_along(g);
}

static void end_stage_after_message(Game *g) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
}

ROUTINE(bike_opening_drift_back) {
    end_stage_after_message(g);
    if (ahead_of_camera(g, 0x0040u) >= obj16(g, PLAYER_X)) {
        drift_to(g, 6u, 3u);
    }
    ride_along(g);
}

ROUTINE(bike_opening_drift_forward) {
    end_stage_after_message(g);
    if (ahead_of_camera(g, 0x00C0u) < obj16(g, PLAYER_X)) {
        drift_to(g, 4u, 2u);
    }
    ride_along(g);
}

static void start_flame_dash(Game *g, uint8_t time) {
    set_obj8(g, PLAYER_Y_SPEED + 1u, 0xFFu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_DUST_COUNT, 0u);
    play_sound_centred(g, SOUND_FLAME_DASH);
    set_armour_sprites(g);
    posed_anim(g, 0x13u);
    set_obj8(g, PLAYER_DASHING, 0x10u);
    set_obj8(g, PLAYER_DASH_TIMER, time);
    player_set_flame_dash(g);
}

static bool flame_dash_stops(Game *g) {
    if (obj8(g, PLAYER_SOLID_SIDES) & (facing_right(g) ? PAD_RIGHT : PAD_LEFT)) {
        return true;
    }
    return held(g, facing_right(g) ? PAD_LEFT : PAD_RIGHT);
}

static bool keep_flame_dashing(Game *g) {
    player_move_x(g);
    return (count_down(g, PLAYER_DASH_TIMER) & 0x80u) == 0u;
}

static void flame_trail(Game *g, uint8_t kind) {
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        set_a8(g, kind);
        spawn_after_image(g);
    }
    player_step_anim(g);
}

ROUTINE(player_flame_dash) {
    if (first_call(g)) {
        start_flame_dash(g, 0x30u);
    }
    spawn_dash_dust(g);
    if (pressed(g, PAD_JUMP)) {
        check_ceiling(g);
        if (!g->c) {
            set_standing_hitbox(g);
            set_obj8(g, PLAYER_INVULNERABLE, 0u);
            player_to_jump(g);
            return;
        }
    }
    if (!on_floor(g)) {
        set_standing_hitbox(g);
        set_obj8(g, PLAYER_INVULNERABLE, 0u);
        player_to_fall(g);
        return;
    }
    if (flame_dash_stops(g) || !keep_flame_dashing(g)) {
        set_obj8(g, PLAYER_INVULNERABLE, 0u);
        player_to_dash_end(g);
        return;
    }
    flame_trail(g, 1u);
}

ROUTINE(player_flame_air_dash) {
    if (first_call(g)) {
        start_flame_dash(g, 0x18u);
    }
    if (obj8(g, PLAYER_SOLID_SIDES) & obj8(g, PLAYER_X_SUB)) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    }
    if (flame_dash_stops(g) || !keep_flame_dashing(g)) {
        set_obj8(g, PLAYER_INVULNERABLE, 0u);
        player_to_air_dash_end(g);
        return;
    }
    flame_trail(g, 2u);
}

ROUTINE(player_blink) {
    if (first_call(g)) {
        set_obj8(g, PLAYER_SCENE_HOLD, 0x52u);
        set_anim_here(g, 0x52u);
        return;
    }
    set_obj8(g, PLAYER_VISIBLE, (uint8_t)(obj8(g, PLAYER_VISIBLE) ^ 1u));
    player_step_anim(g);
}

ROUTINE(player_jump_while_shooting) {
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, (uint8_t)(obj8(g, PLAYER_FRAME_FLAGS) & 7u));
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
    set_obj16(g, PLAYER_Y_SPEED, 0x0553u);
    player_set_run_speed(g);
}

ROUTINE(player_set_flame_dash) {
    set_obj16(g, PLAYER_RUN_SPEED, 0x0475u);
    centre_speed(g, toward_facing(g, 0x0475u));
    set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_DASH_HITBOX);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
}

static void abandon_first(Game *g) {
    keep_first_shot(g);
    clear_shooting_flag(g);
}

static void abandon_second(Game *g) {
    keep_second_shot(g);
    clear_shooting_flag(g);
}

static void drop_shot(Game *g) {
    clear_shooting_flag(g);
}

static void rise_and_drift(Game *g) {
    if (obj8(g, PLAYER_SOLID_SIDES) & SIDE_CEILING) {
        stop_speed(g, PLAYER_Y_SPEED);
    }
    stop_speed(g, PLAYER_X_SPEED);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) == 0u && !held(g, PAD_JUMP)) {
        stop_speed(g, PLAYER_Y_SPEED);
    }
}

static bool jumps_mid_shot(Game *g, void (*abandon)(Game *g)) {
    if (!pressed(g, PAD_JUMP)) {
        return false;
    }
    if (obj8(g, PLAYER_CONTACT) & 0x80u) {
        g->y = obj8(g, PLAYER_CONTACT) & 0x40u;
        set_obj8(g, PLAYER_WALL_KICK_KIND, 1u);
        abandon(g);
        player_to_wall_kick(g);
        return true;
    }
    check_ceiling(g);
    if (g->c) {
        return false;
    }
    check_walls(g);
    if (g->c) {
        uint8_t tile = (uint8_t)g->a;
        if ((tile == TILE_SPIKES || tile == TILE_DEADLY) && obj8(g, PLAYER_HURT_OFF) == 0u) {
            if (tile == TILE_SPIKES) {
                set_obj8(g, PLAYER_DAMAGE, 2u);
                damage_player_knockback(g);
                drop_shot(g);
            } else {
                drop_shot(g);
                player_to_death(g);
            }
        } else {
            abandon(g);
            player_to_wall_kick(g);
        }
        return true;
    }
    if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
        drop_shot(g);
        player_to_jump(g);
        return true;
    }
    check_water_surface(g);
    if (g->z) {
        drop_shot(g);
        player_to_water_jump(g);
        return true;
    }
    return false;
}

static bool leaves_air_shot(Game *g, void (*abandon)(Game *g)) {
    if (held(g, PAD_UP)) {
        check_ladder(g);
        if (g->z) {
            abandon(g);
            set_obj8(g, PLAYER_TIMER, 0x2Au);
            player_to_ladder(g);
            return true;
        }
    }
    if (jumps_mid_shot(g, abandon)) {
        return true;
    }
    if (pushes_into_wall(g) && obj8(g, PLAYER_CONTACT_KIND) != TILE_NO_SLIDE) {
        abandon(g);
        player_to_wall_slide(g);
        return true;
    }
    return false;
}

static bool lands_mid_shot(Game *g) {
    if (!on_floor(g)) {
        return false;
    }
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, (uint8_t)(obj8(g, PLAYER_FRAME_FLAGS) & 7u));
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    return true;
}

static void fall_while_shooting(Game *g) {
    if (frame_done(g)) {
        set_bits(g, PLAYER_MOVE_FLAGS, 0x04u);
        clear_shooting_flag(g);
        player_to_fall(g);
        return;
    }
    player_step_anim(g);
    fall_no_faster(g);
    player_move_brake(g);
    apply_push_speed(g);
}

ROUTINE(player_air_first_shot) {
    ask_for_second_shot(g);
    switch (phase(g)) {
    case 0u: air_first_shot_begin(g); break;
    case 2u: air_first_shot_step(g); break;
    case 4u: air_first_shot_pause(g); break;
    default: break;
    }
}

static void start_air_shot(Game *g) {
    next_step(g);
    set_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
}

ROUTINE(air_first_shot_begin) {
    start_air_shot(g);
    set_anim_here(g, (uint8_t)(0x3Cu + obj8(g, PLAYER_DOUBLE_SHOT_PHASE)));
    clear_bits(g, PLAYER_SCENE_FLAGS, 0x02u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    air_first_shot_step(g);
}

ROUTINE(air_first_shot_step) {
    if (lands_mid_shot(g)) {
        player_to_first_shot(g);
        return;
    }
    rise_and_drift(g);
    if (leaves_air_shot(g, abandon_first)) {
        return;
    }
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        find_shot_slot(g);
        if (g->z) {
            fire_first_shot(g);
            set_bits(g, PLAYER_SCENE_FLAGS, 0x02u);
            set_muzzle(g, 0x78u);
        }
    }
    if (wants_second_shot(g)) {
        read_facing(g);
        player_to_air_second_shot(g);
        return;
    }
    fall_while_shooting(g);
}

ROUTINE(air_first_shot_pause) {
    if (count_down(g, PLAYER_PAUSE_TIMER) == 0u) {
        next_step(g);
    }
}

ROUTINE(player_air_second_shot) {
    switch (phase(g)) {
    case 0u: air_second_shot_begin(g); break;
    case 2u: air_second_shot_step(g); break;
    case 4u: air_second_shot_done(g); break;
    default: break;
    }
}

ROUTINE(air_second_shot_begin) {
    start_air_shot(g);
    set_anim_here(g, second_shot_pose(g, 0x42u, 0x36u));
    clear_bits(g, PLAYER_SCENE_FLAGS, 0x08u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
}

ROUTINE(air_second_shot_step) {
    if (lands_mid_shot(g)) {
        player_to_second_shot(g);
        return;
    }
    rise_and_drift(g);
    if (leaves_air_shot(g, abandon_second)) {
        return;
    }
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        find_shot_slot(g);
        if (g->z) {
            fire_second_shot(g);
            set_bits(g, PLAYER_SCENE_FLAGS, 0x08u);
            set_muzzle(g, 0x84u);
        }
    }
    fall_while_shooting(g);
}

ROUTINE(air_second_shot_done) {
    (void)g;
}

ROUTINE(keep_first_shot) {
    if ((obj8(g, PLAYER_SCENE_FLAGS) & 0x02u) == 0u && obj8(g, PLAYER_FIRST_SHOT_READY) != 0u) {
        set_obj8(g, PLAYER_SHOT_LEVEL, 8u);
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
    }
}

ROUTINE(keep_second_shot) {
    if ((obj8(g, PLAYER_SCENE_FLAGS) & 0x08u) == 0u && obj8(g, PLAYER_SECOND_SHOT_READY) != 0u) {
        set_obj8(g, PLAYER_SHOT_LEVEL, 6u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
        charge_reset(g);
    }
}

static void launch_shot(Game *g) {
    play_sound_centred(g, 6u);
    activate_slot(g);
    set_obj8(g, PLAYER_SHOT_COUNT, (uint8_t)(obj8(g, PLAYER_SHOT_COUNT) + 1u));
    set_field8(g, g->x, OBJ_PARAM, 0u);
}

static void load_shot(Game *g, uint32_t ready, uint32_t types) {
    uint8_t type;
    g->y = (uint16_t)((g->a & 0xFF00u) | obj8(g, ready));
    type = rom8(g, types + g->y);
    set_field8(g, g->x, OBJ_TYPE, type);
    set_a8(g, (uint8_t)(type + 1u));
    set_ram8(g, WRAM_RIDE_ARMOUR_PUNCHING, (uint8_t)(type + 1u));
    set_obj8(g, ready, 0u);
}

ROUTINE(fire_first_shot) {
    load_shot(g, PLAYER_FIRST_SHOT_READY, FIRE_FIRST_SHOT_TYPE);
    set_field8(g, g->x, OBJ_TILE_BASE, 0u);
    set_field8(g, g->x, OBJ_LAYER, 0u);
    launch_shot(g);
}

ROUTINE(fire_second_shot) {
    set_field8(g, g->x, OBJ_TILE_BASE, 8u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    set_field8(g, g->x, OBJ_LAYER, 4u);
    load_shot(g, PLAYER_SECOND_SHOT_READY, FIRE_SECOND_SHOT_TYPE);
    charge_reset(g);
    launch_shot(g);
}

ROUTINE(clear_shooting_flag) {
    clear_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
}

ROUTINE(player_no_state_52) {
    (void)g;
}

ROUTINE(player_leave_stage) {
    switch (phase(g)) {
    case 0x0u: leave_stage_begin(g); break;
    case 0x2u: leave_stage_fall(g); break;
    case 0x4u: leave_stage_walk(g); break;
    case 0x6u: leave_stage_music(g); break;
    case 0x8u: leave_stage_wait(g); break;
    case 0xAu: leave_stage_weapon(g); break;
    case 0xCu: leave_stage_pose(g); break;
    case 0xEu: leave_stage_rise(g); break;
    default: break;
    }
}

ROUTINE(leave_stage_begin) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0xFFE0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0xFFE0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x0120u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0120u);
    bump(g, PLAYER_INVULNERABLE);
    load_weapon_palette(g);
    play_sound_centred(g, 3u);
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    if (!on_floor(g)) {
        next_step(g);
        set_state_speed(g);
        set_anim_here(g, 0x4Fu);
        return;
    }
    go_to_step(g, 4u);
    g->x = ((uint16_t)(on_screen_x(g) - 0x0080u) & 0x8000u) ? 0x40u : 0u;
    set_obj8(g, PLAYER_FACING, (uint8_t)g->x);
    centre_speed(g, toward_facing(g, 0x0178u));
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
    set_armour_sprites(g);
}

ROUTINE(leave_stage_fall) {
    if (obj8(g, PLAYER_TERRAIN_TOUCH) & SIDE_FLOOR) {
        go_to_step(g, 0u);
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        return;
    }
    player_move_brake(g);
}

static bool skips_weapon_get(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    return ram8(g, STAGE_CLEAR_FLAG) == 0u || ram8(g, WRAM_FINAL_STAGE) == 5u || stage == 0x0Cu
        || (stage < 9u && ram8(g, WRAM_SKIP_WEAPON_GET) != 0u);
}

static void leave_centre_reached(Game *g) {
    go_to_step(g, 6u);
    if (skips_weapon_get(g)) {
        set_obj8(g, PLAYER_SCENE_TIMER, 0x20u);
        set_obj8(g, PLAYER_GOT_WEAPON, 0u);
    } else {
        set_obj8(g, PLAYER_SCENE_TIMER, 0x28u);
        set_obj8(g, PLAYER_GOT_WEAPON, 1u);
    }
    set_anim_here(g, 0x49u);
}

ROUTINE(leave_stage_walk) {
    leave_centre_reached(g);
}

ROUTINE(leave_stage_check_centre) {
    uint16_t gap = distance((uint16_t)(obj16(g, PLAYER_X) - ram16(g, LEAVE_TARGET_X)), 0x0080u);
    if (((uint16_t)(gap - 2u) & 0x8000u) == 0u) {
        leave_stage_walk_step(g);
        return;
    }
    leave_centre_reached(g);
}

ROUTINE(leave_stage_walk_step) {
    player_step_anim(g);
    player_move_x(g);
}

ROUTINE(leave_stage_music) {
    go_to_step(g, 8u);
    if (!skips_weapon_get(g)) {
        set_a8(g, 0x24u);
        sound_play_song_long(g);
    }
}

static void start_leave_pose(Game *g) {
    go_to_step(g, 0x0Cu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0x0Cu);
    set_anim_here(g, 0x71u);
}

ROUTINE(leave_stage_wait) {
    uint16_t timer = (uint16_t)(obj16(g, PLAYER_SCENE_TIMER) - 1u);
    set_obj16(g, PLAYER_SCENE_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    if (skips_weapon_get(g)) {
        start_leave_pose(g);
        return;
    }
    go_to_step(g, 0x0Au);
    set_anim_here(g, 0x76u);
}

static void gather_aura(Game *g) {
    if (obj8(g, PLAYER_FRAME_FLAGS) & 1u) {
        play_sound_centred(g, SOUND_AURA);
        spawn_weapon_aura(g);
    }
    player_step_anim(g);
}

ROUTINE(leave_stage_weapon) {
    if (frame_done(g)) {
        start_leave_pose(g);
        return;
    }
    gather_aura(g);
}

ROUTINE(leave_stage_pose) {
    if (frame_done(g)) {
        go_to_step(g, 0x0Eu);
        bump(g, PLAYER_TERRAIN_OFF);
        play_sound_centred(g, SOUND_TELEPORT);
        stop_speed(g, PLAYER_X_SPEED);
        set_obj16(g, PLAYER_Y_SPEED, 0x0AA6u);
        set_anim_here(g, 0x6Fu);
    }
    player_step_anim(g);
}

static void end_stage_once_gone(Game *g) {
    check_far_off_screen(g);
    if (g->c) {
        set_ram8(g, WRAM_STAGE_END, 0xFFu);
        player_to_no_state(g);
    }
}

ROUTINE(leave_stage_rise) {
    player_move(g);
    end_stage_once_gone(g);
}

ROUTINE(player_ladder_grab) {
    if (first_call(g)) {
        uint8_t offset = obj8(g, PLAYER_LADDER_OFFSET);
        uint16_t across = (uint16_t)((offset | (offset >= 0x80u ? 0xFF00u : 0u)) + obj16(g, PLAYER_X));
        set_obj16(g, PLAYER_X, (uint16_t)((across & 0xFFF0u) + 8u));
        set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        set_anim_here(g, 0x68u);
    }
    if (frame_done(g)) {
        enter_state(g, obj8(g, PLAYER_TIMER));
        return;
    }
    end_pose_anim(g, 0x68u);
}

ROUTINE(player_ladder_climb_off) {
    if (first_call(g)) {
        set_obj16(g, PLAYER_Y, (uint16_t)((obj16(g, PLAYER_Y) & 0xFFF0u) + 0xFFF9u));
        set_obj16(g, PLAYER_Y_SPEED, 0x0200u);
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        set_obj8(g, PLAYER_TIMER, 4u);
        set_anim_here(g, 0x69u);
    }
    if (obj8(g, PLAYER_TIMER) == 0u) {
        stop_speed(g, PLAYER_Y_SPEED);
        if (frame_done(g)) {
            set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
            player_to_stand(g);
            return;
        }
        end_pose_anim(g, 0x69u);
        return;
    }
    count_down(g, PLAYER_TIMER);
    player_move_y(g);
}

ROUTINE(player_ladder_climb_down) {
    if (first_call(g)) {
        set_obj16(g, PLAYER_X, (uint16_t)((obj16(g, PLAYER_X) & 0xFFF0u) + 8u));
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        set_anim_here(g, 0x6Au);
    }
    if (frame_done(g)) {
        set_obj16(g, PLAYER_Y, (uint16_t)(obj16(g, PLAYER_Y) + 0x18u));
        player_to_ladder_climb(g);
        player_ladder(g);
        return;
    }
    end_pose_anim(g, 0x6Au);
}

static void start_climbing(Game *g) {
    bump(g, PLAYER_TERRAIN_OFF);
    set_obj8(g, PLAYER_SOLID_SIDES, 0u);
    set_obj8(g, PLAYER_TERRAIN_TOUCH, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    set_state_speed(g);
    player_set_run_speed(g);
    posed_anim(g, 0x22u);
}

static bool roof_above(Game *g) {
    set_obj8(g, PLAYER_PROBE_X, 0u);
    return probe(g, 0xEAu) >= TILE_ROOF_EDGE;
}

static void choose_climb_speed(Game *g) {
    if (!held(g, PAD_UP) || !roof_above(g)) {
        if (held(g, PAD_UP | PAD_DOWN)) {
            set_obj16(g, PLAYER_Y_SPEED, held(g, PAD_DOWN) ? 0xFE88u : 0x0178u);
        }
    }
    if ((ram16(g, WRAM_ARMOUR) & BODY_AND_LEG_ARMOUR) == BODY_AND_LEG_ARMOUR) {
        set_obj16(g, PLAYER_Y_SPEED, (uint16_t)(obj16(g, PLAYER_Y_SPEED) << 1));
    }
}

static bool lets_go(Game *g) {
    uint8_t tile = probe(g, 0u);
    if (tile != 0u) {
        if (tile == TILE_LADDER_TOP && held(g, PAD_UP)) {
            player_to_ladder_top(g);
            return true;
        }
        if (!pressed(g, PAD_JUMP)) {
            return false;
        }
    }
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    player_to_fall(g);
    return true;
}

ROUTINE(player_ladder) {
    if (first_call(g)) {
        start_climbing(g);
    }
    if (wants_shot(g)) {
        read_facing(g);
        shoot_in_place(g, 0x22u);
    }
    stop_speed(g, PLAYER_Y_SPEED);
    choose_climb_speed(g);
    if (lets_go(g)) {
        return;
    }
    if (probe(g, 0x10u) == TILE_LADDER_FOOT) {
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        player_to_stand(g);
        return;
    }
    if (obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) {
        if (obj8(g, PLAYER_Y_SPEED + 1u) == 0u) {
            return;
        }
        player_move_y(g);
    }
    end_pose_anim(g, 0x6Bu);
}

ROUTINE(player_scene_anim) {
    if (first_call(g)) {
        set_anim_here(g, obj8(g, PLAYER_SCENE_ANIM));
    }
    player_step_anim(g);
}

ROUTINE(player_no_state_2e) {
    (void)g;
}

ROUTINE(player_no_state_3c) {
    (void)g;
}

ROUTINE(player_no_state_30) {
    (void)g;
}

ROUTINE(player_no_state_3e) {
    (void)g;
}

ROUTINE(player_new_power) {
    switch (phase(g)) {
    case 0u: new_power_begin(g); break;
    case 2u: new_power_wait(g); break;
    case 4u: new_power_shoot(g); break;
    default: break;
    }
}

static void load_armour_palette(Game *g, uint8_t set) {
    g->x = 0x30u;
    g->y = set;
    load_palette_set_at(g);
}

ROUTINE(new_power_begin) {
    next_step(g);
    set_obj8(g, PLAYER_WEAPON, 0u);
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    play_sound_centred(g, 3u);
    set_obj8(g, PLAYER_SHOT_LIMIT, 3u);
    load_armour_palette(g, 0x40u);
    g->y = 0x0100u;
    load_palette_set(g);
    narrow_x(g);
    g->y &= 0xFFu;
    clear_shots(g);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x0Au);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x0Au);
    set_ram8(g, WRAM_PAUSE_OFF, 0x0Au);
    set_armour_sprites(g);
    set_anim_here(g, 0x49u);
}

ROUTINE(new_power_wait) {
    if (count_down(g, PLAYER_SCENE_TIMER) == 0u) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_SCENE_TIMER, 0xC8u);
    }
}

ROUTINE(new_power_shoot) {
    if (count_down(g, PLAYER_SCENE_TIMER) == 0u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
        enter_state(g, 0x1Eu);
        return;
    }
    shoot_in_place(g, 0u);
    end_pose_anim(g, 0x49u);
}

ROUTINE(player_uppercut) {
    switch (phase(g)) {
    case 0x0u: uppercut_begin(g); break;
    case 0x2u: uppercut_ready(g); break;
    case 0x4u: uppercut_rise(g); break;
    case 0x6u: uppercut_slow(g); break;
    case 0x8u: uppercut_fall(g); break;
    case 0xAu: uppercut_land(g); break;
    default: break;
    }
}

ROUTINE(uppercut_begin) {
    next_step(g);
    set_bits(g, PLAYER_SCENE_FLAGS, 0x10u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0x10u);
    set_anim_here(g, 0x81u);
}

ROUTINE(uppercut_ready) {
    if (!frame_done(g)) {
        player_step_anim(g);
        return;
    }
    go_to_step(g, 4u);
    load_armour_palette(g, 0x50u);
    g->y = 0x1Au;
    queue_uploads_long(g);
    spawn_uppercut_hit(g);
    centre_speed(g, toward_facing(g, 0x0661u));
    set_obj16(g, PLAYER_Y_SPEED, 0x08B3u);
    set_obj16(g, PLAYER_Y_ACCEL, 0x4A54u);
    set_anim_here(g, 0x82u);
}

ROUTINE(uppercut_rise) {
    bool turned;
    if (facing_right(g)) {
        move_brake_both(g);
        turned = (obj8(g, PLAYER_X_SPEED + 1u) & 0x80u) != 0u;
    } else {
        move_brake_y_speed_x(g);
        turned = (obj8(g, PLAYER_X_SPEED + 1u) & 0x80u) == 0u;
    }
    if (turned) {
        go_to_step(g, 6u);
        stop_speed(g, PLAYER_X_SPEED);
        set_obj8(g, PLAYER_X_ACCEL, 0u);
    }
}

ROUTINE(uppercut_slow) {
    move_brake_both(g);
    if (obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) {
        go_to_step(g, 8u);
        set_anim_here(g, 0x83u);
    }
}

ROUTINE(uppercut_fall) {
    uint8_t fastest;
    if (on_floor(g)) {
        go_to_step(g, 0x0Au);
        set_anim_here(g, 0x84u);
        return;
    }
    move_brake_both(g);
    fastest = obj8(g, PLAYER_MAX_FALL_SPEED + 1u);
    if (((uint8_t)(fastest - obj8(g, PLAYER_Y_SPEED + 1u)) & 0x80u) == 0u) {
        set_obj8(g, PLAYER_Y_SPEED + 1u, fastest);
    }
}

ROUTINE(uppercut_land) {
    if (!frame_done(g)) {
        player_step_anim(g);
        return;
    }
    player_to_stand(g);
    clear_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    load_armour_palette(g, 0x40u);
    clear_bits(g, PLAYER_SCENE_FLAGS, 0x10u);
    if (obj8(g, PLAYER_SCENE_FLAGS) & 0x20u) {
        clear_bits(g, PLAYER_SCENE_FLAGS, 0x20u);
        set_obj8(g, PLAYER_SUB_STATE, 0x1Eu);
        set_obj8(g, PLAYER_SCENE_HOLD, 0x1Eu);
    }
}

ROUTINE(spawn_uppercut_hit) {
    find_shot_slot(g);
    if (g->z) {
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 4u);
    }
    narrow_x(g);
}

ROUTINE(player_ending_walk) {
    switch (phase(g)) {
    case 0u: ending_walk_begin(g); break;
    case 2u: ending_walk_wait(g); break;
    case 4u: ending_walk_enter(g); break;
    case 6u: ending_walk_leave(g); break;
    case 8u: ending_walk_done(g); break;
    default: break;
    }
}

ROUTINE(ending_walk_begin) {
    next_step(g);
    set_ram8(g, WRAM_SCENE_VARS, 0u);
    set_obj8(g, PLAYER_VISIBLE, 0u);
    set_obj8(g, PLAYER_FACING, 0u);
    set_obj16(g, PLAYER_X, ahead_of_camera(g, 0x0100u));
    set_obj16(g, PLAYER_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0070u));
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0100u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_X));
    centre_speed(g, 0xFE88u);
    set_a8(g, 0x52u);
    set_anim(g);
}

ROUTINE(ending_walk_wait) {
    if (ram8(g, WRAM_SCENE_VARS) != 0u) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_VISIBLE, 4u);
    }
}

static void walk_on(Game *g) {
    move_object_x(g);
    step_anim(g);
}

ROUTINE(ending_walk_enter) {
    if (ram8(g, WRAM_SCENE_VARS) & 0x80u) {
        go_to_step(g, 6u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
    }
    walk_on(g);
}

ROUTINE(ending_walk_leave) {
    walk_on(g);
    if (ahead_of_camera(g, 0x0010u) >= obj16(g, PLAYER_X)) {
        go_to_step(g, 8u);
        set_obj8(g, PLAYER_VISIBLE, 0u);
    }
}

ROUTINE(ending_walk_done) {
    (void)g;
}

ROUTINE(player_no_state_32) {
    (void)g;
}

ROUTINE(player_teleport_out) {
    switch (phase(g)) {
    case 0u: teleport_out_begin(g); break;
    case 2u: teleport_out_pose(g); break;
    case 4u: teleport_out_rise(g); break;
    default: break;
    }
}

ROUTINE(teleport_out_begin) {
    next_step(g);
    set_anim_here(g, 0x71u);
}

ROUTINE(teleport_out_pose) {
    if (frame_done(g)) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_TERRAIN_OFF, 4u);
        set_obj8(g, PLAYER_INVULNERABLE, 4u);
        play_sound_centred(g, SOUND_TELEPORT);
        stop_speed(g, PLAYER_X_SPEED);
        set_obj16(g, PLAYER_Y_SPEED, 0x0AA6u);
        keep_camera_here(g, WRAM_CAMERA_TARGET_MIN_X, WRAM_CAMERA_TARGET_MAX_X, WRAM_CAMERA_X);
        keep_camera_here(g, WRAM_CAMERA_TARGET_MIN_Y, WRAM_CAMERA_TARGET_MAX_Y, WRAM_CAMERA_Y);
        set_anim_here(g, 0x6Fu);
    }
    player_step_anim(g);
}

ROUTINE(teleport_out_rise) {
    player_move_y(g);
    end_stage_once_gone(g);
}

ROUTINE(player_no_state_36) {
    (void)g;
}

ROUTINE(player_weapon_pose) {
    if (first_call(g)) {
        set_anim_here(g, 0x76u);
        return;
    }
    if (frame_done(g)) {
        player_to_stand(g);
        return;
    }
    gather_aura(g);
}

ROUTINE(player_scene_walk) {
    switch (phase(g)) {
    case 0u: scene_walk_begin(g); break;
    case 2u: scene_walk_fall(g); break;
    case 4u: scene_walk_turn(g); break;
    case 6u: scene_walk_step(g); break;
    case 8u: scene_walk_done(g); break;
    default: break;
    }
}

ROUTINE(scene_walk_begin) {
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x49u);
    if (!on_floor(g)) {
        next_step(g);
        set_anim_here(g, 0x4Fu);
        set_state_speed(g);
        return;
    }
    go_to_step(g, 4u);
}

ROUTINE(scene_walk_fall) {
    if (on_floor(g)) {
        go_to_step(g, 4u);
        return;
    }
    player_move_brake(g);
}

ROUTINE(scene_walk_turn) {
    go_to_step(g, 6u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_anim_here(g, 0x52u);
    centre_speed(g, on_screen_x(g) < 0x0030u ? 0x0178u : 0xFE88u);
    set_obj8(g, PLAYER_FACING, (obj8(g, PLAYER_X_SPEED + 1u) & 0x80u) ? 0u : 0x40u);
}

ROUTINE(scene_walk_step) {
    if (distance(on_screen_x(g), 0x0030u) < 2u) {
        go_to_step(g, 8u);
        set_anim_here(g, 0x49u);
        set_obj8(g, PLAYER_FACING, 0x40u);
        return;
    }
    player_move_x(g);
    player_step_anim(g);
}

ROUTINE(scene_walk_done) {
    (void)g;
}

ROUTINE(check_water_surface) {
    set_obj8(g, PLAYER_PROBE_X, 0u);
    set_obj8(g, PLAYER_PROBE_Y, 0x10u);
    probe_terrain_long(g);
    g->z = (uint8_t)g->a == TILE_WATER_SURFACE;
    if (!g->z) {
        set_obj8(g, PLAYER_PROBE_X, 0u);
        set_obj8(g, PLAYER_PROBE_Y, 0u);
        probe_terrain_long(g);
        g->z = (uint8_t)g->a == TILE_WATER_SURFACE;
    }
}
