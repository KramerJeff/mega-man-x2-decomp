#include "helpers.h"
#include "../enemy_shots/cx4.h"

#define DYING_UNUSED 0x33u
#define TIMER 0x39u
#define SHORT_TIMER 0x3Au
#define SOLID 0x3Bu
#define ANGLE_X 0x3Cu
#define ANGLE_Y 0x3Du
#define ANGLE_Z 0x3Eu
#define FACE(offset) (WRAM_FADE_PALETTE + (offset))
#define SCALE FACE(0u)
#define SCALE_HIGH FACE(1u)
#define BRIGHTNESS_TARGET FACE(2u)
#define BRIGHTNESS FACE(3u)
#define AIM_X FACE(4u)
#define AIM_Y FACE(6u)
#define TURN_FRAMES FACE(8u)
#define TURN_STEPS FACE(11u)
#define SPIT_AIM_BIAS FACE(14u)
#define HURT_TIMER FACE(15u)
#define MOSAIC_STEP FACE(17u)
#define BEAM_OBJECT FACE(18u)
#define CLING_PRESSES FACE(20u)
#define HIDDEN FACE(21u)
#define JAW_COLOUR FACE(22u)
#define JAW_BRIGHTNESS FACE(23u)
#define JAW FACE(24u)
#define MOUTH_X FACE(25u)
#define MOUTH_Y FACE(27u)
#define SWAY FACE(29u)
#define SWAYING FACE(30u)
#define BOUNCE_SPEED FACE(31u)
#define JAW_SCRIPT FACE(33u)
#define HOME_X FACE(34u)
#define HOME_Y FACE(35u)
#define GONE FACE(36u)
#define BLASTING FACE(37u)
#define WINDOW_TOGGLE FACE(38u)
#define RUMBLE FACE(40u)
#define RUMBLE_TIMER FACE(41u)
#define BEAM_SOUND_TIMER FACE(42u)
#define TASK_STATE 0x0058u
#define WIREFRAME 0x1E28u
#define WIREFRAME_FRAME 0x1F69u

static uint8_t face8(const Game *g, uint32_t at) {
    return ram8(g, at);
}

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void next_step(Game *g) {
    add_obj8(g, OBJ_STEP, 2);
}

static void next_sub_state(Game *g) {
    add_obj8(g, OBJ_SUB_STATE, 2);
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void turn_to(Game *g, uint8_t angle, uint8_t axis) {
    set_a8(g, angle);
    g->x = axis;
    sigma_face_turn_to(g);
}

static void level_angles(Game *g) {
    set_obj8(g, ANGLE_X, 0u);
    set_obj8(g, ANGLE_Y, 0u);
    set_obj8(g, ANGLE_Z, 0u);
}

static bool turning(const Game *g) {
    return (face8(g, TURN_FRAMES) | face8(g, TURN_FRAMES + 1u) | face8(g, TURN_FRAMES + 2u)) != 0u;
}

static bool open_jaw(Game *g, uint8_t limit) {
    uint8_t jaw = (uint8_t)(face8(g, JAW) - 1u);
    set_a8(g, jaw);
    set_ram8(g, JAW, jaw);
    return jaw < limit;
}

static bool close_jaw(Game *g) {
    uint8_t jaw = (uint8_t)(face8(g, JAW) + 1u);
    set_a8(g, jaw);
    set_ram8(g, JAW, jaw);
    if (jaw >= 0x80u) {
        return false;
    }
    set_ram8(g, JAW, 0u);
    return true;
}

static void add_obj8_clear_carry(Game *g, uint32_t field, uint8_t amount) {
    set_a8(g, (uint8_t)(obj8(g, field) + amount));
    set_obj8(g, field, (uint8_t)g->a);
}

static void cartesian_from_polar(Game *g, uint16_t speed) {
    uint16_t low = reg_read16(g, CX4_X);
    reg_write16(g, 0x7F81u, low);
    reg_write16(g, CX4_Y, speed);
    reg_write8(g, CX4_X, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x05u);
}

static void time_to_target(Game *g, uint16_t speed) {
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x15u);
    cartesian_from_polar(g, speed);
    uint8_t frames = reg_read8(g, CX4_X);
    if (frames == 0u) {
        frames = 1u;
    }
    set_a8(g, frames);
    set_obj8(g, TIMER, frames);
}

static void polar_step(Game *g, uint16_t angle, uint16_t speed) {
    reg_write16(g, CX4_X, angle);
    reg_write16(g, CX4_Y, speed);
    move_by_angle(g);
}

ROUTINE(update_sigma_face) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_face_enter(g); break;
    case 2u: sigma_face_fight(g); break;
    case 4u: sigma_face_dying(g); break;
    default: break;
    }
    sigma_face_mosaic(g);
}

ROUTINE(sigma_face_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_face_wait_player_land(g); break;
    case 2u: sigma_face_wait_player_walk(g); break;
    case 4u: sigma_face_load(g); break;
    case 6u: sigma_face_load_wait(g); break;
    case 8u: sigma_face_enter_end(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_wait_player_land) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    for (uint32_t i = 0u; i < 0x40u; i++) {
        set_ram8(g, FACE(i), 0u);
    }
    g->x = 0xFFu;
    force_scene_walk(g);
    next_sub_state(g);
}

ROUTINE(sigma_face_wait_player_walk) {
    set_a8(g, ram8(g, WRAM_PLAYER_STEP));
    if (ram8(g, WRAM_PLAYER_STEP) == 8u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_load) {
    set_a8(g, 0x2Eu);
    sound_play_song_long(g);
    set_ram8(g, WRAM_CLEAR_ENEMIES, 1u);
    set_ram8(g, HOME_X, obj8(g, OBJ_X));
    set_ram8(g, HOME_Y, obj8(g, OBJ_Y));
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_HEALTH, 0x40u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0x1Cu);
    set_ram16(g, WRAM_BOSS_OBJECT, 0u);
    set_obj16(g, OBJ_HITBOX, 0xDADEu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_a8(g, 0u);
    sigma_face_set_colours(g);
    set_ram8(g, HIDDEN, 1u);
    uint8_t colour = rom8(g, SIGMA_FACE_LOAD_FADE_PALETTE);
    set_ram8(g, BRIGHTNESS_TARGET, colour);
    set_ram8(g, BRIGHTNESS, colour);
    colour = rom8(g, SIGMA_FACE_LOAD_FADE_PALETTE_2);
    set_a8(g, colour);
    set_ram8(g, JAW_COLOUR, colour);
    set_ram8(g, JAW_BRIGHTNESS, colour);
    g->y = 0xA2u;
    queue_uploads_long(g);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, WRAM_BG3_MAP, 9u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    level_angles(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, SOLID, 1u);
    sigma_face_set_colour_window(g);
    sigma_face_set_beam_hdma(g);
    next_sub_state(g);
    set_a8(g, 0x7Eu);
    set_obj8(g, TIMER, 0x7Eu);
}

ROUTINE(sigma_face_load_wait) {
    if (timer_ran_out(g, TIMER)) {
        g->y = 0xA4u;
        queue_uploads_long(g);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_enter_end) {
    sigma_face_build_wireframe(g);
    add_obj8(g, OBJ_STATE, 2);
    go_sub_state(g, 0u);
}

ROUTINE(sigma_face_fight) {
    end_if_player_dead(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: sigma_face_appear(g); break;
    case 0x2u: sigma_face_choose(g); break;
    case 0x4u: sigma_face_charge(g); break;
    case 0x6u: sigma_face_teleport(g); break;
    case 0x8u: sigma_face_alternate_attack(g); break;
    case 0xAu: sigma_face_spit(g); break;
    case 0xCu: sigma_face_beam(g); break;
    case 0xEu: sigma_face_cling(g); break;
    default: break;
    }
    sigma_face_step_turns(g);
    sigma_face_build_wireframe(g);
    sigma_face_sway(g);
    sigma_face_draw(g);
    sigma_face_touch(g);
    sigma_face_flash(g);
}

ROUTINE(sigma_face_appear) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_face_appear_grow(g); break;
    case 2u: sigma_face_appear_turn(g); break;
    case 4u: sigma_face_appear_wait(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_appear_grow) {
    set_obj8(g, ANGLE_Y, (uint8_t)((obj8(g, ANGLE_Y) + 3u) & 0x7Fu));
    uint8_t scale = (uint8_t)(face8(g, SCALE) + 1u);
    if (scale >= 0x88u) {
        next_step(g);
        scale = 0x88u;
    }
    set_a8(g, scale);
    set_ram8(g, SCALE, scale);
}

ROUTINE(sigma_face_appear_turn) {
    add_obj8_clear_carry(g, ANGLE_Y, 3u);
    if (obj8(g, ANGLE_Y) >= 0x80u) {
        set_obj8(g, ANGLE_Y, 0u);
        set_ram8(g, SWAYING, 1u);
        next_step(g);
        set_a8(g, 0x7Eu);
        set_obj8(g, TIMER, 0x7Eu);
    }
}

ROUTINE(sigma_face_appear_wait) {
    if (timer_ran_out(g, TIMER)) {
        player_leave_door(g);
        set_ram8(g, HIDDEN, 0u);
        next_sub_state(g);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(sigma_face_choose) {
    set_a8(g, obj8(g, OBJ_HEALTH));
    if (obj8(g, OBJ_HEALTH) >= 0x10u) {
        set_a8(g, 4u);
        go_sub_state(g, 4u);
        return;
    }
    random(g);
    g->x = g->a & 3u;
    set_a8(g, rom8(g, SIGMA_FACE_CHOOSE_SUB_STATE + g->x));
    go_sub_state(g, (uint8_t)g->a);
}

ROUTINE(sigma_face_charge) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_face_charge_aim(g); break;
    case 2u: sigma_face_charge_time(g); break;
    case 4u: sigma_face_charge_fly(g); break;
    default: break;
    }
}

static uint8_t heading_to_angle(Game *g, uint8_t base) {
    uint16_t heading = obj16(g, OBJ_ANIM_STEP);
    g->a = (uint16_t)(heading >> 2);
    return (uint8_t)(0u - (uint8_t)g->a + base);
}

ROUTINE(sigma_face_charge_aim) {
    sigma_face_aim_at_player(g);
    uint8_t carry = (uint8_t)((obj8(g, OBJ_ANIM_STEP) >> 1) & 1u);
    uint8_t angle = (uint8_t)((heading_to_angle(g, 0x60u) + carry) & 0x7Fu);
    turn_to(g, angle, 2u);
    set_ram8(g, TURN_FRAMES + 1u, 0xFFu);
    set_ram8(g, TURN_STEPS + 1u, 4u);
    turn_to(g, 0u, 0u);
    next_step(g);
}

ROUTINE(sigma_face_charge_time) {
    reg_write16(g, CX4_X, ram16(g, AIM_X));
    reg_write16(g, CX4_Y, ram16(g, AIM_Y));
    time_to_target(g, 0x0300u);
    next_step(g);
}

ROUTINE(sigma_face_charge_fly) {
    polar_step(g, obj16(g, OBJ_ANIM_STEP), 0x0300u);
    sigma_face_keep_in_room(g);
    if (g->z) {
        add_obj8(g, TIMER, -1);
        if (obj8(g, TIMER) != 0u) {
            return;
        }
    }
    set_a8(g, 8u);
    go_sub_state(g, 8u);
}

ROUTINE(sigma_face_teleport) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_face_teleport_start(g); break;
    case 2u: sigma_face_teleport_vanish(g); break;
    case 4u: sigma_face_teleport_move(g); break;
    case 6u: sigma_face_teleport_return(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_teleport_start) {
    set_ram8(g, HIDDEN, 1u);
    sound(g, 0x73u);
    next_step(g);
}

ROUTINE(sigma_face_teleport_vanish) {
    uint8_t level = face8(g, BRIGHTNESS);
    uint8_t next = (uint8_t)(level - 6u);
    if (level <= 6u) {
        next_step(g);
        set_obj8(g, TIMER, 0x3Fu);
        set_obj8(g, SOLID, 0u);
        next = 1u;
    }
    set_a8(g, next);
    set_ram8(g, BRIGHTNESS, next);
}

ROUTINE(sigma_face_teleport_move) {
    if (!timer_ran_out(g, TIMER)) {
        return;
    }
    random(g);
    if ((g->a & 3u) != 0u) {
        set_obj8(g, OBJ_X, ram8(g, WRAM_PLAYER_X));
        set_obj8(g, OBJ_Y, ram8(g, WRAM_PLAYER_Y));
    } else {
        random(g);
        g->x = (uint16_t)((g->a & 7u) * 2u);
        set_obj8(g, OBJ_X, rom8(g, SIGMA_FACE_TELEPORT_MOVE_X + g->x));
        set_obj8(g, OBJ_Y, rom8(g, SIGMA_FACE_TELEPORT_MOVE_Y + g->x));
    }
    add_obj8(g, SOLID, 1);
    level_angles(g);
    sigma_face_turn_level(g);
    next_step(g);
    sound(g, 0x74u);
}

ROUTINE(sigma_face_teleport_return) {
    uint8_t level = (uint8_t)(face8(g, BRIGHTNESS) + 6u);
    set_a8(g, level);
    set_ram8(g, BRIGHTNESS, level);
    if (level < face8(g, BRIGHTNESS_TARGET)) {
        return;
    }
    set_ram8(g, BRIGHTNESS, face8(g, BRIGHTNESS_TARGET));
    set_ram8(g, HIDDEN, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    g->x = 8u;
    player_in_box(g);
    set_a8(g, g->c ? 2u : 0x0Eu);
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
}

ROUTINE(sigma_face_alternate_attack) {
    uint8_t turn = obj8(g, OBJ_LAYER);
    add_obj8(g, OBJ_LAYER, 1);
    set_a8(g, turn & 1u);
    g->x = (turn & 1u) != 0u ? 0x0Au : 0x0Cu;
    go_sub_state(g, (uint8_t)g->x);
}

ROUTINE(sigma_face_spit) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: sigma_face_spit_turn(g); break;
    case 0x2u: sigma_face_spit_wait_turn(g); break;
    case 0x4u: sigma_face_spit_ready(g); break;
    case 0x6u: sigma_face_spit_open_jaw(g); break;
    case 0x8u: sigma_face_spit_fire(g); break;
    case 0xAu: sigma_face_spit_close_jaw(g); break;
    case 0xCu: sigma_face_spit_end(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_spit_turn) {
    uint8_t side = 0x60u;
    set_ram8(g, SPIT_AIM_BIAS, 0x40u);
    g->y = 0x40u;
    if (ram8(g, WRAM_PLAYER_X) >= obj8(g, OBJ_X)) {
        side = 0x20u;
        set_ram8(g, SPIT_AIM_BIAS, 0u);
    }
    turn_to(g, side, 1u);
    sigma_face_aim_at_player(g);
    uint8_t angle = (uint8_t)((heading_to_angle(g, 0x80u) + face8(g, SPIT_AIM_BIAS)) & 0x7Fu);
    turn_to(g, angle, 2u);
    next_step(g);
}

ROUTINE(sigma_face_spit_wait_turn) {
    set_a8(g, face8(g, TURN_FRAMES + 2u) | face8(g, TURN_FRAMES + 1u));
    if ((uint8_t)g->a == 0u) {
        next_step(g);
    }
}

ROUTINE(sigma_face_spit_ready) {
    set_ram8(g, JAW, 0u);
    next_step(g);
}

ROUTINE(sigma_face_spit_open_jaw) {
    if (open_jaw(g, 0xF8u)) {
        next_step(g);
    }
}

ROUTINE(sigma_face_spit_fire) {
    sigma_face_find_mouth(g);
    g->y = 0u;
    sigma_face_spawn_spit(g);
    g->y = 2u;
    sigma_face_spawn_spit(g);
    set_obj8(g, TIMER, 0x1Fu);
    next_step(g);
}

ROUTINE(sigma_face_spit_close_jaw) {
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) != 0u && !timer_ran_out(g, TIMER)) {
        return;
    }
    if (close_jaw(g)) {
        set_obj8(g, TIMER, 0x3Fu);
        next_step(g);
    }
}

ROUTINE(sigma_face_spit_end) {
    if (timer_ran_out(g, TIMER)) {
        set_a8(g, 2u);
        go_sub_state(g, 2u);
    }
}

ROUTINE(sigma_face_beam) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: sigma_face_beam_start(g); break;
    case 0x02u: sigma_face_beam_pick_side(g); break;
    case 0x04u: sigma_face_beam_aim(g); break;
    case 0x06u: sigma_face_beam_move(g); break;
    case 0x08u: sigma_face_beam_tilt(g); break;
    case 0x0Au: sigma_face_beam_wait_tilt(g); break;
    case 0x0Cu: sigma_face_beam_open_jaw(g); break;
    case 0x0Eu: sigma_face_beam_sweep(g); break;
    case 0x10u: sigma_face_beam_close_jaw(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_beam_start) {
    sigma_face_turn_level(g);
    next_step(g);
}

ROUTINE(sigma_face_beam_pick_side) {
    set_a8(g, face8(g, TURN_FRAMES) | face8(g, TURN_FRAMES + 1u) | face8(g, TURN_FRAMES + 2u));
    if (turning(g)) {
        return;
    }
    level_angles(g);
    g->x = 0u;
    set_obj8(g, OBJ_ANIM_TIMER, 0u);
    if (obj8(g, OBJ_X) >= 0x80u) {
        add_obj8(g, OBJ_ANIM_TIMER, 1);
        g->x = 2u;
    }
    uint16_t across = (uint16_t)(rom16(g, SIGMA_FACE_BEAM_PICK_SIDE_DATA + g->x) - obj16(g, OBJ_X));
    set_ram16(g, AIM_X, across);
    reg_write16(g, CX4_X, across);
    uint16_t down = (uint16_t)(0x0D60u - obj16(g, OBJ_Y));
    set_ram16(g, AIM_Y, down);
    reg_write16(g, CX4_Y, down);
    time_to_target(g, 0x0280u);
    next_step(g);
}

ROUTINE(sigma_face_beam_aim) {
    reg_write16(g, CX4_X, ram16(g, AIM_X));
    reg_write16(g, CX4_Y, ram16(g, AIM_Y));
    call_cx4(g, 0x1Fu);
    set_obj8(g, OBJ_ANIM_STEP, reg_read8(g, 0x7F86u));
    set_a8(g, reg_read8(g, 0x7F87u));
    set_obj8(g, OBJ_ANIM_STEP + 1u, (uint8_t)g->a);
    next_step(g);
}

ROUTINE(sigma_face_beam_move) {
    polar_step(g, obj16(g, OBJ_ANIM_STEP), 0x0280u);
    if (timer_ran_out(g, TIMER)) {
        sigma_face_turn_level(g);
        set_obj8(g, TIMER, 8u);
        next_step(g);
    }
}

ROUTINE(sigma_face_beam_tilt) {
    set_a8(g, face8(g, TURN_FRAMES) | face8(g, TURN_FRAMES + 1u) | face8(g, TURN_FRAMES + 2u));
    if (turning(g) || !timer_ran_out(g, TIMER)) {
        return;
    }
    turn_to(g, 0x70u, 0u);
    set_obj8(g, TIMER, 0x69u);
    next_step(g);
}

ROUTINE(sigma_face_beam_wait_tilt) {
    set_a8(g, face8(g, TURN_FRAMES));
    if (face8(g, TURN_FRAMES) == 0u) {
        set_ram8(g, JAW, 0u);
        next_step(g);
    }
}

ROUTINE(sigma_face_beam_open_jaw) {
    if (open_jaw(g, 0xF8u)) {
        set_obj8(g, SHORT_TIMER, 0u);
        sigma_face_spawn_beam(g);
        set_ram8(g, BEAM_SOUND_TIMER, 0u);
        next_step(g);
    }
}

static void blast_below_mouth(Game *g) {
    uint8_t low_y = obj8(g, OBJ_Y);
    uint8_t low_x = obj8(g, OBJ_X);
    g->x = obj8(g, OBJ_ANIM_TIMER);
    set_obj8(g, OBJ_X, (uint8_t)(low_x + rom8(g, SIGMA_FACE_BEAM_SWEEP_DATA_2 + g->x)));
    set_obj8(g, OBJ_Y, 0xC0u);
    spawn_explosion(g);
    set_obj8(g, OBJ_X, low_x);
    set_obj8(g, OBJ_Y, low_y);
}

static void sweep_window(Game *g) {
    uint8_t shade = ram8(g, WRAM_MISSED_FRAMES) & 0x0Fu;
    set_ram8(g, WRAM_FIXED_RED, rom8(g, SIGMA_FACE_BEAM_SWEEP_FIXED_RED + shade));
    uint8_t low = (uint8_t)(obj8(g, OBJ_X) - 8u);
    uint8_t high = (uint8_t)(obj8(g, OBJ_X) + 8u);
    uint16_t toggle = ram16(g, WINDOW_TOGGLE);
    uint16_t other = (uint16_t)(toggle ^ 2u);
    uint16_t target = rom16(g, SIGMA_FACE_BEAM_SWEEP_DATA_3 + toggle);
    set_ram16(g, target, (uint16_t)(low | (high << 8)));
    set_a8(g, rom8(g, SIGMA_FACE_BEAM_SWEEP_HDMA_CHANNELS + other));
    set_ram8(g, WRAM_HDMA_CHANNELS + 31u, (uint8_t)g->a);
    g->x = other & 0xFFu;
    g->y = target;
}

ROUTINE(sigma_face_beam_sweep) {
    add_ram8(g, BEAM_SOUND_TIMER, -1);
    if (face8(g, BEAM_SOUND_TIMER) >= 0x80u) {
        set_ram8(g, BEAM_SOUND_TIMER, 8u);
        sound(g, 0x77u);
    }
    uint16_t side = (uint16_t)(uint8_t)(obj8(g, OBJ_ANIM_TIMER) << 1);
    set_obj16(g, OBJ_X_SUB, (uint16_t)(obj16(g, OBJ_X_SUB) + rom16(g, SIGMA_FACE_BEAM_SWEEP_DATA + side)));
    uint16_t beam = ram16(g, BEAM_OBJECT);
    g->a = obj16(g, OBJ_X_SUB);
    if (beam != 0u) {
        g->a = obj16(g, OBJ_X);
        set_ram16(g, beam + OBJ_X, g->a);
    }
    g->a = beam;
    g->x = beam & 0xFFu;
    g->y &= 0xFFu;
    if (beam != 0u) {
        add_obj8(g, SHORT_TIMER, -1);
        if (obj8(g, SHORT_TIMER) >= 0x80u) {
            set_a8(g, 7u);
            set_obj8(g, SHORT_TIMER, 7u);
            blast_below_mouth(g);
        }
        sweep_window(g);
        g->y &= 0xFFu;
    }
    set_a8(g, face8(g, WINDOW_TOGGLE) ^ 2u);
    set_ram8(g, WINDOW_TOGGLE, (uint8_t)g->a);
    if (timer_ran_out(g, TIMER)) {
        sigma_face_remove_beam(g);
        next_step(g);
    }
}

ROUTINE(sigma_face_beam_close_jaw) {
    if (close_jaw(g)) {
        set_a8(g, 2u);
        go_sub_state(g, 2u);
    }
}

ROUTINE(sigma_face_cling) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_face_cling_start(g); break;
    case 2u: sigma_face_cling_run(g); break;
    default: break;
    }
}

ROUTINE(sigma_face_cling_start) {
    set_ram8(g, CLING_PRESSES, 0x1Eu);
    next_step(g);
}

ROUTINE(sigma_face_cling_run) {
    set_obj8(g, ANGLE_Y, (uint8_t)(obj8(g, ANGLE_Y) + 3u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    g->a = ram16(g, WRAM_PLAYER_PAD_PRESSED);
    if (g->a == 0u) {
        return;
    }
    add_ram8(g, CLING_PRESSES, -1);
    if (face8(g, CLING_PRESSES) == 0u) {
        set_a8(g, 2u);
        go_sub_state(g, 2u);
    }
}

ROUTINE(sigma_face_dying) {
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: sigma_face_dying_freeze(g); break;
    case 0x02u: sigma_face_dying_unfreeze(g); break;
    case 0x04u: sigma_face_dying_wait_player(g); break;
    case 0x06u: sigma_face_dying_level(g); break;
    case 0x08u: sigma_face_dying_bounce(g); break;
    case 0x0Au: sigma_face_dying_return(g); break;
    case 0x0Cu: sigma_face_dying_reappear(g); break;
    case 0x0Eu: sigma_face_dying_open_jaw(g); break;
    case 0x10u: sigma_face_dying_close_jaw(g); break;
    case 0x12u: sigma_face_dying_repeat_jaw(g); break;
    case 0x14u: sigma_face_dying_open_wide(g); break;
    case 0x16u: sigma_face_dying_pause(g); break;
    case 0x18u: sigma_face_dying_shrink(g); break;
    case 0x1Au: sigma_face_dying_wait(g); break;
    case 0x1Cu: sigma_face_dying_talk(g); break;
    case 0x1Eu: sigma_face_dying_flash(g); break;
    case 0x20u: sigma_face_dying_wait_flash(g); break;
    case 0x22u: sigma_face_dying_end_stage(g); break;
    case 0x24u: sigma_face_dying_done(g); break;
    default: break;
    }
    set_a8(g, face8(g, GONE));
    if (face8(g, GONE) == 0u) {
        sigma_face_step_turns(g);
        sigma_face_sway(g);
        sigma_face_build_wireframe(g);
        sigma_face_draw(g);
    }
    sigma_face_spawn_blasts(g);
    set_a8(g, face8(g, RUMBLE));
    if (face8(g, RUMBLE) != 0u) {
        add_ram8(g, RUMBLE_TIMER, -1);
        if (face8(g, RUMBLE_TIMER) == 0u) {
            set_ram8(g, RUMBLE_TIMER, 0xBDu);
            sound(g, 0x7Bu);
        }
    }
}

ROUTINE(sigma_face_dying_freeze) {
    freeze_for_boss_death(g);
    set_a8(g, 0xF6u);
    g->y = 3u;
    sound_queue_long(g);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    set_ram8(g, SWAYING, 0u);
    set_ram8(g, TURN_FRAMES, 0u);
    set_ram8(g, TURN_FRAMES + 1u, 0u);
    set_ram8(g, TURN_FRAMES + 2u, 0u);
    set_a8(g, 0x78u);
    set_obj8(g, TIMER, 0x78u);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_unfreeze) {
    if (timer_ran_out(g, TIMER)) {
        add_ram8(g, SWAYING, 1);
        unfreeze_after_boss_death(g);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_wait_player) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    g->x = ram8(g, WRAM_PLAYER_X) >= 0x80u ? 0u : 0x40u;
    set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)g->x);
    sigma_face_remove_beam(g);
    sigma_face_turn_level(g);
    set_ram8(g, JAW, 0u);
    set_ram8(g, SWAYING, 0u);
    set_ram8(g, SWAY, 0u);
    set_obj8(g, DYING_UNUSED, 0u);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_level) {
    set_a8(g, face8(g, TURN_FRAMES) | face8(g, TURN_FRAMES + 1u) | face8(g, TURN_FRAMES + 2u));
    if (turning(g)) {
        return;
    }
    set_ram8(g, BOUNCE_SPEED, 0u);
    set_ram8(g, BOUNCE_SPEED + 1u, 0u);
    set_obj8(g, OBJ_ANIM_TIMER, 0u);
    set_obj8(g, TIMER, 0xFFu);
    add_ram8(g, RUMBLE, 1);
    set_a8(g, 1u);
    set_ram8(g, RUMBLE_TIMER, 1u);
    next_sub_state(g);
}

static void bounce_about(Game *g) {
    uint16_t speed = (uint16_t)(ram16(g, BOUNCE_SPEED) + 8u);
    if (speed >= 0x0600u) {
        speed = 0x0600u;
    }
    set_ram16(g, BOUNCE_SPEED, speed);
    g->x = (uint16_t)(uint8_t)(obj8(g, OBJ_ANIM_TIMER) << 1);
    g->y &= 0xFFu;
    polar_step(g, rom16(g, SIGMA_FACE_DYING_BOUNCE_DATA + g->x), ram16(g, BOUNCE_SPEED));
    sigma_face_keep_in_room(g);
    if (!g->z) {
        uint8_t flip = g->x == 1u ? 1u : 3u;
        g->x = (uint16_t)(uint8_t)(g->x - 1u);
        set_a8(g, obj8(g, OBJ_ANIM_TIMER) ^ flip);
        set_obj8(g, OBJ_ANIM_TIMER, (uint8_t)g->a);
    }
}

ROUTINE(sigma_face_dying_bounce) {
    add_obj8(g, ANGLE_X, 1);
    add_obj8(g, ANGLE_Y, 2);
    add_obj8(g, ANGLE_Z, 1);
    bounce_about(g);
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) != 0u) {
        add_obj8(g, TIMER, -1);
        return;
    }
    uint8_t level = face8(g, BRIGHTNESS);
    uint8_t next = (uint8_t)(level - 2u);
    if (level <= 2u) {
        set_obj8(g, SOLID, 0u);
        set_obj8(g, TIMER, 0x3Cu);
        next_sub_state(g);
        next = 1u;
    }
    set_a8(g, next);
    set_ram8(g, BRIGHTNESS, next);
}

ROUTINE(sigma_face_dying_return) {
    if (!timer_ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, OBJ_X, face8(g, HOME_X));
    set_a8(g, face8(g, HOME_Y));
    set_obj8(g, OBJ_Y, (uint8_t)g->a);
    level_angles(g);
    add_obj8(g, SOLID, 1);
    add_ram8(g, SWAYING, 1);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_reappear) {
    uint8_t level = (uint8_t)(face8(g, BRIGHTNESS) + 1u);
    set_a8(g, level);
    set_ram8(g, BRIGHTNESS, level);
    if (level < face8(g, BRIGHTNESS_TARGET)) {
        return;
    }
    set_a8(g, face8(g, BRIGHTNESS_TARGET));
    set_ram8(g, BRIGHTNESS, face8(g, BRIGHTNESS_TARGET));
    set_obj8(g, TIMER, 8u);
    set_ram8(g, JAW_SCRIPT, 0u);
    set_ram8(g, RUMBLE, 0u);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_open_jaw) {
    sound(g, 0x7Bu);
    g->x = face8(g, JAW_SCRIPT);
    if (open_jaw(g, rom8(g, SIGMA_FACE_DYING_OPEN_JAW_DATA + g->x))) {
        next_sub_state(g);
        set_a8(g, (uint8_t)((face8(g, JAW_SCRIPT) + 1u) & 3u));
        set_ram8(g, JAW_SCRIPT, (uint8_t)g->a);
    }
}

ROUTINE(sigma_face_dying_close_jaw) {
    if (close_jaw(g)) {
        next_sub_state(g);
        set_a8(g, 8u);
        set_obj8(g, SHORT_TIMER, 8u);
    }
}

ROUTINE(sigma_face_dying_repeat_jaw) {
    if (timer_ran_out(g, SHORT_TIMER)) {
        set_a8(g, timer_ran_out(g, TIMER) ? 0x14u : 0x0Eu);
        set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    }
}

ROUTINE(sigma_face_dying_open_wide) {
    if (open_jaw(g, 0xF4u)) {
        set_obj8(g, TIMER, 0x1Fu);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_pause) {
    if (timer_ran_out(g, TIMER)) {
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_shrink) {
    add_ram8(g, SCALE, -1);
    if (face8(g, SCALE) != 0u) {
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    add_ram8(g, GONE, 1);
    set_obj8(g, TIMER, 0xF0u);
    set_obj8(g, OBJ_X, 0x80u);
    set_obj8(g, OBJ_Y, 0x80u);
    add_ram8(g, BLASTING, 1);
    sound(g, 0x7Cu);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_wait) {
    if (timer_ran_out(g, TIMER)) {
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_talk) {
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_a8(g, 0x36u);
    open_message_window(g);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_flash) {
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    if (ram8(g, WRAM_MESSAGE_STATE) >= 0x80u) {
        return;
    }
    g->x = 0x20u;
    g->a = (uint16_t)TASK_FLASH_TO_WHITE;
    task_start_long(g);
    next_sub_state(g);
}

ROUTINE(sigma_face_dying_wait_flash) {
    set_a8(g, ram8(g, TASK_STATE));
    if (ram8(g, TASK_STATE) == 4u) {
        set_obj8(g, TIMER, 0x3Fu);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_end_stage) {
    if (timer_ran_out(g, TIMER)) {
        add_ram8(g, WRAM_STAGE_END, 1);
        set_a8(g, 5u);
        set_ram8(g, WRAM_FINAL_STAGE, 5u);
        next_sub_state(g);
    }
}

ROUTINE(sigma_face_dying_done) {
    (void)g;
}

static void random_blasts(Game *g, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t kind) {
    set_ram16(g, 0x0000u, x);
    set_ram16(g, 0x0002u, y);
    set_ram16(g, 0x0004u, width);
    set_ram16(g, 0x0006u, height);
    set_ram16(g, 0x0008u, kind);
    g->a = kind;
    spawn_random_explosions(g);
}

ROUTINE(sigma_face_spawn_blasts) {
    set_a8(g, face8(g, BLASTING));
    if (face8(g, BLASTING) == 0u) {
        return;
    }
    random_blasts(g, 0xFFE0u, 0xFFA0u, 0x003Fu, 0x0060u, 1u);
    random_blasts(g, 0xFFE0u, 0x0010u, 0x003Fu, 0x0028u, 3u);
}

ROUTINE(sigma_face_build_wireframe) {
    set_ram8(g, WIREFRAME, 4u);
    set_ram8(g, WIREFRAME + 1u, obj8(g, ANGLE_X));
    g->x = (uint16_t)(face8(g, SWAY) >> 1);
    g->y &= 0xFFu;
    uint8_t sway = rom8(g, SIGMA_FACE_BUILD_WIREFRAME_DATA + g->x);
    set_ram8(g, WIREFRAME + 2u, (uint8_t)(obj8(g, ANGLE_Y) + sway));
    set_ram8(g, WIREFRAME + 3u, obj8(g, ANGLE_Z));
    set_ram8(g, WIREFRAME + 4u, face8(g, SCALE));
    set_ram8(g, WIREFRAME + 5u, face8(g, SCALE_HIGH));
    set_ram8(g, WIREFRAME + 6u, 0x10u);
    set_ram8(g, WIREFRAME + 7u, face8(g, BRIGHTNESS));
    set_ram8(g, WIREFRAME + 8u, 8u);
    set_ram8(g, WIREFRAME + 9u, (uint8_t)(obj8(g, ANGLE_X) + face8(g, JAW)));
    set_ram8(g, WIREFRAME + 10u, (uint8_t)(obj8(g, ANGLE_Y) + sway));
    set_ram8(g, WIREFRAME + 11u, obj8(g, ANGLE_Z));
    set_ram8(g, WIREFRAME + 12u, face8(g, SCALE));
    set_ram8(g, WIREFRAME + 13u, face8(g, SCALE_HIGH));
    set_ram8(g, WIREFRAME + 14u, 0x10u);
    set_ram8(g, WIREFRAME + 15u, face8(g, JAW_BRIGHTNESS));
    set_ram16(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_a8(g, (uint8_t)(ram8(g, WIREFRAME_FRAME) + 0x10u));
    set_ram8(g, WIREFRAME_FRAME, (uint8_t)g->a);
}

ROUTINE(sigma_face_aim_at_player) {
    uint16_t across = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    set_ram16(g, AIM_X, across);
    reg_write16(g, CX4_X, across);
    uint16_t down = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
    set_ram16(g, AIM_Y, down);
    reg_write16(g, CX4_Y, down);
    call_cx4(g, 0x1Fu);
    set_obj8(g, OBJ_ANIM_STEP, reg_read8(g, 0x7F86u));
    set_a8(g, reg_read8(g, 0x7F87u));
    set_obj8(g, OBJ_ANIM_STEP + 1u, (uint8_t)g->a);
}

static void add_position(Game *g, uint32_t fraction, uint32_t source) {
    uint32_t sum = (uint32_t)obj8(g, fraction) + reg_read8(g, source);
    set_obj8(g, fraction, (uint8_t)sum);
    for (uint32_t i = 1u; i < 3u; i++) {
        sum = (uint32_t)obj8(g, fraction + i) + reg_read8(g, source + i) + (sum >> 8);
        set_obj8(g, fraction + i, (uint8_t)sum);
    }
    set_a8(g, (uint8_t)sum);
}

ROUTINE(move_by_angle_long) {
    move_by_angle(g);
}

ROUTINE(move_by_angle) {
    call_cx4(g, 0x10u);
    add_position(g, OBJ_X_SUB, 0x7F86u);
    add_position(g, OBJ_Y_SUB, CX4_X_SPEED);
}

ROUTINE(sigma_face_step_turns) {
    for (uint32_t axis = 0u; axis < 3u; axis++) {
        set_a8(g, face8(g, TURN_FRAMES + axis));
        if ((uint8_t)g->a != 0u) {
            add_ram8(g, TURN_FRAMES + axis, -1);
            add_obj8_clear_carry(g, ANGLE_X + axis, face8(g, TURN_STEPS + axis));
        }
    }
}

ROUTINE(sigma_face_turn_to) {
    uint8_t wanted = (uint8_t)g->a;
    uint8_t current = obj8(g, ANGLE_X + (uint32_t)g->x);
    uint8_t forward = (uint8_t)((wanted - current) & 0x7Fu);
    uint8_t back = (uint8_t)((current - wanted) & 0x7Fu);
    uint8_t step = 0xFEu;
    set_ram8(g, 0x0000u, wanted);
    set_ram8(g, 0x0002u, forward);
    if (back >= forward) {
        back = forward;
        step = 2u;
    }
    set_ram8(g, TURN_FRAMES + g->x, (uint8_t)(back >> 1));
    set_ram8(g, TURN_STEPS + g->x, step);
    set_a8(g, step);
    g->y = step;
}

ROUTINE(sigma_face_turn_level) {
    turn_to(g, 0u, 0u);
    turn_to(g, 0u, 1u);
    turn_to(g, 0u, 2u);
}

ROUTINE(sigma_face_set_colour_window) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0x20u);
    set_a8(g, 0x30u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x30u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
}

static void fill(Game *g, uint32_t at, const uint8_t *values, uint32_t count) {
    for (uint32_t i = 0u; i < count; i++) {
        set_ram8(g, at + i, values[i]);
    }
}

ROUTINE(sigma_face_set_beam_hdma) {
    static const uint8_t channel_red[5] = {0x00u, 0x31u, 0x72u, 0x09u, 0x00u};
    static const uint8_t channel_window[5] = {0x01u, 0x26u, 0x7Au, 0x09u, 0x00u};
    static const uint8_t table_a[7] = {0x78u, 0x00u, 0x48u, 0x33u, 0x01u, 0x00u, 0x00u};
    static const uint8_t table_b[10] = {0x78u, 0x00u, 0x00u, 0x48u, 0x00u, 0x00u, 0x01u, 0x00u, 0x00u, 0x00u};
    fill(g, WRAM_HDMA_CHANNELS + 22u, channel_red, 5u);
    fill(g, WRAM_HDMA_CHANNELS + 29u, channel_window, 5u);
    fill(g, 0x0972u, table_a, 7u);
    fill(g, 0x097Au, table_b, 10u);
    fill(g, 0x098Au, table_b, 10u);
    set_a8(g, 1u);
}

ROUTINE(sigma_face_spawn_beam) {
    set_ram16(g, BEAM_OBJECT, 0u);
    set_ram16(g, 0x097Eu, 0u);
    set_ram16(g, 0x098Eu, 0u);
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    uint16_t beam = g->x;
    set_ram16(g, BEAM_OBJECT, beam);
    add_ram8(g, beam + OBJ_ACTIVE, 1);
    set_ram8(g, beam + OBJ_TYPE, 0x2Du);
    set_ram16(g, beam + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, beam + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x0040u));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, 1u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 1u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 1u);
    set_ram8(g, WRAM_HDMA_ENABLE, 1u);
}

ROUTINE(sigma_face_sway) {
    set_a8(g, face8(g, SWAYING));
    if (face8(g, SWAYING) != 0u) {
        set_a8(g, (uint8_t)((face8(g, SWAY) + 1u) & 0x3Fu));
        set_ram8(g, SWAY, (uint8_t)g->a);
    }
}

ROUTINE(sigma_face_find_mouth) {
    reg_write16(g, 0x7F81u, 0u);
    reg_write16(g, 0x7F84u, 0x0028u);
    reg_write16(g, 0x7F87u, 0xFFE0u);
    reg_write8(g, 0x7F80u, 0u);
    reg_write8(g, 0x7F83u, 0u);
    reg_write8(g, 0x7F86u, 0u);
    reg_write8(g, 0x7F89u, obj8(g, ANGLE_X));
    reg_write8(g, 0x7F8Au, obj8(g, ANGLE_Y));
    reg_write8(g, 0x7F8Bu, obj8(g, ANGLE_Z));
    reg_write8(g, 0x7F8Fu, 0u);
    reg_write8(g, 0x7F90u, face8(g, SCALE));
    reg_write8(g, 0x7F91u, face8(g, SCALE_HIGH));
    reg_write8(g, 0x7F8Cu, 0u);
    reg_write8(g, 0x7F8Du, 0x10u);
    reg_write8(g, 0x7F8Eu, 0u);
    call_cx4(g, 0x2Du);
    set_ram16(g, MOUTH_X, (uint16_t)(obj16(g, OBJ_X) + reg_read16(g, 0x7F80u)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + reg_read16(g, 0x7F83u));
    set_ram16(g, MOUTH_Y, g->a);
}

ROUTINE(sigma_face_spawn_spit) {
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    uint16_t shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x2Cu);
    set_ram16(g, shot + OBJ_X, ram16(g, MOUTH_X));
    set_ram16(g, shot + OBJ_Y, ram16(g, MOUTH_Y));
    set_ram16(g, shot + 0x33u,
              (uint16_t)((rom16(g, SIGMA_FACE_SPAWN_SPIT_DATA + g->y) + obj16(g, OBJ_ANIM_STEP)) & 0x01FFu));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    sound(g, 0x2Fu);
}

ROUTINE(sigma_face_keep_in_room) {
    uint8_t moved = 0u;
    if (obj16(g, OBJ_X) < 0x0E20u) {
        set_obj16(g, OBJ_X, 0x0E21u);
        moved = 1u;
    } else if (obj16(g, OBJ_X) >= 0x0EE0u) {
        set_obj16(g, OBJ_X, 0x0EDFu);
        moved = 1u;
    }
    if (obj16(g, OBJ_Y) < 0x0D20u) {
        set_obj16(g, OBJ_Y, 0x0D21u);
        moved = 2u;
    } else if (obj16(g, OBJ_Y) >= 0x0D90u) {
        set_obj16(g, OBJ_Y, 0x0D8Fu);
        moved = 2u;
    }
    g->x = moved;
    set_a8(g, moved);
    g->z = moved == 0u;
}

ROUTINE(sigma_face_touch) {
    static const uint8_t thresholds[6] = {0x35u, 0x2Du, 0x21u, 0x19u, 0x11u, 0x09u};
    set_a8(g, face8(g, HIDDEN));
    if (face8(g, HIDDEN) != 0u) {
        return;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (g->z) {
        return;
    }
    bool dead = g->n;
    set_obj8(g, OBJ_WEAKNESS, 5u);
    set_ram8(g, HURT_TIMER, 0x1Eu);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    uint8_t stage = 0u;
    while (stage < 6u && health < thresholds[stage]) {
        stage++;
    }
    g->x = stage;
    set_a8(g, stage);
    sigma_face_set_colours(g);
    set_ram8(g, MOSAIC_STEP, 8u);
    sound(g, 0x21u);
    if (dead) {
        set_obj8(g, OBJ_STATE, 4u);
        go_sub_state(g, 0u);
        set_ram8(g, WRAM_BOSS_BEATEN, 1u);
        set_a8(g, 0xFFu);
        set_ram8(g, WRAM_CLEAR_ENEMIES, 0xFFu);
    }
}

ROUTINE(sigma_face_flash) {
    set_a8(g, face8(g, HURT_TIMER));
    if (face8(g, HURT_TIMER) != 0u) {
        add_ram8(g, HURT_TIMER, -1);
        if (face8(g, HURT_TIMER) == 0u) {
            set_a8(g, 0x1Cu);
            set_obj8(g, OBJ_WEAKNESS, 0x1Cu);
        }
    }
}

ROUTINE(sigma_face_mosaic) {
    set_a8(g, face8(g, MOSAIC_STEP));
    if (face8(g, MOSAIC_STEP) == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_MISSED_FRAMES) & 3u);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    add_ram8(g, MOSAIC_STEP, -1);
    g->x = face8(g, MOSAIC_STEP);
    set_a8(g, rom8(g, SIGMA_FACE_MOSAIC_MOSAIC + g->x));
    set_ram8(g, WRAM_MOSAIC, (uint8_t)g->a);
}

ROUTINE(sigma_face_remove_beam) {
    uint16_t beam = ram16(g, BEAM_OBJECT);
    g->a = beam;
    if (beam == 0u) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    uint16_t dp = g->dp;
    g->dp = beam;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    remove_enemy(g);
    g->dp = dp;
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 0u);
    set_ram8(g, WRAM_HDMA_ENABLE, (uint8_t)(ram8(g, WRAM_HDMA_ENABLE) & 0xEDu));
    set_a8(g, 0xFFu);
}

ROUTINE(sigma_face_draw) {
    set_a8(g, obj8(g, SOLID));
    if (obj8(g, SOLID) == 0u) {
        set_a8(g, 0x13u);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        return;
    }
    place_surface_layer_long(g);
}

ROUTINE(sigma_face_set_colours) {
    g->x = (uint16_t)(uint8_t)((uint8_t)g->a << 3);
    g->y &= 0xFFu;
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, SIGMA_FACE_SET_COLOURS_PALETTE + g->x));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, SIGMA_FACE_SET_COLOURS_PALETTE_2 + g->x));
    g->a = rom16(g, SIGMA_FACE_SET_COLOURS_PALETTE_3 + g->x);
    set_ram16(g, WRAM_PALETTE + 6u, g->a);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}
