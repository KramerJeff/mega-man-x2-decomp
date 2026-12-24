#include "helpers.h"

#define STEM 0x33u
#define ORB 0x35u
#define HOME_Y 0x37u
#define BASE_ATTR 0x39u
#define TIMER 0x3Bu
#define CHARGE 0x3Cu
#define SHOTS_FIRED 0x3Eu
#define SPEED_SCRATCH 0x0000u
#define WAKE_DISTANCE 0x0080u
#define HOVER_HEIGHT 0x0040u

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool animation_over(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void clear_slot(Game *g, uint16_t slot) {
    set_ram16(g, slot, 0u);
    set_ram16(g, (uint16_t)(slot + 2u), 0u);
}

static void clear_orb_if_any(Game *g) {
    g->x = obj16(g, ORB);
    if (g->x != 0u) {
        clear_slot(g, g->x);
    }
}

ROUTINE(update_sole_solar) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sole_solar_start(g); break;
    case 2u: sole_solar_run(g); break;
    case 4u: sole_solar_destroyed(g); break;
    default: break;
    }
}

ROUTINE(sole_solar_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, BASE_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    anim(g, 0u);
    set_obj8(g, SHOTS_FIRED, 0u);
    set_obj8(g, CHARGE, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0xAEu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SOLE_SOLAR_START_HITBOX);
    set_obj16(g, ORB, 0u);
    set_obj16(g, STEM, 0u);
    set_obj16(g, HOME_Y, obj16(g, OBJ_Y));
}

ROUTINE(sole_solar_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: sole_solar_spawn_stem(g); break;
    case 0x02u: sole_solar_wake(g); break;
    case 0x04u: sole_solar_charge(g); break;
    case 0x06u: sole_solar_big_shot(g); break;
    case 0x08u: sole_solar_rapid_shot(g); break;
    case 0x0Au: sole_solar_close(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            if (obj8(g, OBJ_PARAM) != 0u) {
                set_obj8(g, OBJ_Y_ACCEL, 0xAFu);
            }
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sole_solar_spawn_stem) {
    uint16_t stem;
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    stem = g->x;
    set_obj16(g, STEM, stem);
    set_ram16(g, stem + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, stem + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x0020u));
    add_ram8(g, stem + OBJ_ACTIVE, 1);
    set_ram8(g, stem + OBJ_TYPE, 0x10u);
    set_ram8(g, stem + OBJ_PARAM, 9u);
    set_ram8(g, stem + OBJ_STATE, 0u);
    set_ram8(g, stem + OBJ_SUB_STATE, 0x0Cu);
    set_ram8(g, stem + OBJ_STEP, 0x0Cu);
    set_ram8(g, stem + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_phase(g, 2u);
}

ROUTINE(sole_solar_wake) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sole_solar_wait_player(g); break;
    case 2u: sole_solar_open(g); break;
    case 4u: sole_solar_rise(g); break;
    default: break;
    }
}

ROUTINE(sole_solar_wait_player) {
    uint16_t distance;
    sole_solar_check_weather(g);
    if (g->c) {
        return;
    }
    distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (distance & 0x8000u) {
        distance = (uint16_t)-distance;
    }
    if (distance >= WAKE_DISTANCE) {
        return;
    }
    sole_solar_face_player(g);
    anim(g, 1u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sole_solar_open) {
    if (!animation_over(g)) {
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    set_obj8(g, TIMER, 0x40u);
    set_obj8(g, OBJ_STEP, 4u);
}

static void carry_if_on_top(Game *g) {
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
    }
}

ROUTINE(sole_solar_rise) {
    sole_solar_push_player(g);
    move_object_y(g);
    sole_solar_place_parts(g);
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) == 0u) {
        anim(g, 2u);
        set_phase(g, 4u);
    }
    carry_if_on_top(g);
}

ROUTINE(sole_solar_charge) {
    sole_solar_push_player(g);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sole_solar_charge_begin(g); break;
    case 2u: sole_solar_charge_step(g); break;
    default: break;
    }
    carry_if_on_top(g);
}

static void start_orb(Game *g) {
    uint16_t orb = g->x;
    set_obj16(g, ORB, orb);
    add_ram8(g, orb + OBJ_ACTIVE, 1);
    set_ram8(g, orb + OBJ_TYPE, 0x10u);
    set_ram8(g, orb + OBJ_PARAM, 0x0Au);
    set_ram8(g, orb + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_ram8(g, orb + OBJ_STATE, 0u);
    set_ram8(g, orb + OBJ_STEP, 0u);
    set_ram8(g, orb + OBJ_SUB_STATE, 0x0Cu);
    set_ram8(g, orb + OBJ_STEP, 0x0Cu);
    set_ram16(g, orb + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, orb + OBJ_Y, obj16(g, OBJ_Y));
    g->x &= 0xFFu;
}

ROUTINE(sole_solar_charge_begin) {
    sole_solar_check_weather(g);
    if (g->c) {
        set_phase(g, 0x0Au);
        return;
    }
    if (!animation_over(g)) {
        return;
    }
    set_obj8(g, OBJ_X_ACCEL, ram8(g, WRAM_SCENE_VARS));
    sole_solar_face_player(g);
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    start_orb(g);
    set_obj8(g, CHARGE, 0u);
    anim(g, 3u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void hover(Game *g) {
    uint16_t speed;
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_ram8(g, SPEED_SCRATCH, 0u);
    set_ram8(g, SPEED_SCRATCH + 1u, 1u);
    if (ram8(g, WRAM_SCENE_VARS) != 0u) {
        set_ram8(g, SPEED_SCRATCH + 1u, 0u);
        set_ram8(g, SPEED_SCRATCH, 0x80u);
    }
    speed = ram16(g, SPEED_SCRATCH);
    if (!(obj8(g, OBJ_CONTACT) & 0x7Fu)) {
        uint16_t player = ram16(g, WRAM_PLAYER_Y);
        if (player > obj16(g, OBJ_Y)) {
            set_obj16(g, OBJ_Y_SPEED, (uint16_t)-speed);
        } else if (player < obj16(g, OBJ_Y)) {
            set_obj16(g, OBJ_Y_SPEED, speed);
        }
    } else if (obj8(g, OBJ_X_SPEED) == 0u) {
        if (obj16(g, HOME_Y) < obj16(g, OBJ_Y)) {
            set_obj8(g, OBJ_X_SPEED, 1u);
        } else {
            set_obj16(g, OBJ_Y_SPEED, (uint16_t)-speed);
        }
    } else if ((uint16_t)(obj16(g, HOME_Y) - HOVER_HEIGHT) >= obj16(g, OBJ_Y)) {
        set_obj8(g, OBJ_X_SPEED, 0u);
    } else {
        set_obj16(g, OBJ_Y_SPEED, speed);
    }
    sole_solar_limit_height(g);
    move_object_y(g);
    sole_solar_place_parts(g);
}

ROUTINE(sole_solar_charge_step) {
    uint32_t charge;
    sole_solar_check_weather(g);
    if (g->c) {
        set_phase(g, 0x0Au);
        return;
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    g->x = ram16(g, WRAM_SCENE_VARS);
    charge = (uint32_t)obj8(g, CHARGE) + rom8(g, SOLE_SOLAR_CHARGE_STEP_DATA + g->x);
    set_obj8(g, CHARGE, (uint8_t)charge);
    if (charge <= 0xFFu) {
        hover(g);
        return;
    }
    g->x = obj16(g, ORB);
    clear_slot(g, g->x);
    set_obj16(g, ORB, 0u);
    set_phase(g, obj8(g, OBJ_PARAM) == 0u ? 6u : 8u);
}

ROUTINE(sole_solar_big_shot) {
    sole_solar_push_player(g);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sole_solar_big_shot_aim(g); break;
    case 2u: sole_solar_big_shot_fire(g); break;
    case 4u: sole_solar_big_shot_end(g); break;
    default: break;
    }
    carry_if_on_top(g);
}

static bool below_firing_height(const Game *g) {
    return (uint16_t)(obj16(g, HOME_Y) - 0x0010u) < obj16(g, OBJ_Y);
}

ROUTINE(sole_solar_big_shot_aim) {
    if (below_firing_height(g)) {
        hover(g);
        return;
    }
    anim(g, 5u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sole_solar_big_shot_fire) {
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu)) {
        return;
    }
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        bool right;
        set_ram8(g, shot + OBJ_ACTIVE, 1u);
        set_ram8(g, shot + OBJ_TYPE, 7u);
        set_ram8(g, shot + OBJ_PARAM, (uint8_t)(obj8(g, OBJ_X_ACCEL) * 2u));
        set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        right = (obj8(g, OBJ_ATTR) & 0x40u) != 0u;
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + (right ? 8 : -8)));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 5u));
        set_ram16(g, shot + OBJ_Y_SPEED, 0u);
        set_ram16(g, shot + OBJ_X_SPEED, right ? 0x0400u : 0xFC00u);
        g->x &= 0xFFu;
        play_sound_here(g, 0x5Eu);
    }
    g->x &= 0xFFu;
    set_obj8(g, OBJ_STEP, 4u);
}

static void rest_after_shooting(Game *g) {
    if (!animation_over(g)) {
        return;
    }
    set_obj8(g, CHARGE, 0u);
    set_phase(g, 4u);
}

ROUTINE(sole_solar_big_shot_end) {
    rest_after_shooting(g);
}

ROUTINE(sole_solar_rapid_shot) {
    sole_solar_push_player(g);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sole_solar_rapid_shot_aim(g); break;
    case 2u: sole_solar_rapid_shot_ready(g); break;
    case 4u: sole_solar_rapid_shot_fire(g); break;
    case 6u: sole_solar_rapid_shot_wait(g); break;
    case 8u: sole_solar_rapid_shot_end(g); break;
    default: break;
    }
    carry_if_on_top(g);
}

ROUTINE(sole_solar_rapid_shot_aim) {
    if (below_firing_height(g)) {
        hover(g);
        return;
    }
    anim(g, 6u);
    g->x = obj8(g, OBJ_X_ACCEL);
    set_obj8(g, TIMER, rom8(g, SOLE_SOLAR_RAPID_SHOT_AIM_DATA + g->x));
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sole_solar_rapid_shot_ready) {
    if (!animation_over(g)) {
        return;
    }
    anim(g, 0x0Au);
    set_obj8(g, OBJ_STEP, 4u);
}

static void stop_volley(Game *g) {
    g->x &= 0xFFu;
    set_obj8(g, TIMER, 1u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(sole_solar_rapid_shot_fire) {
    uint16_t shot;
    if (obj8(g, SHOTS_FIRED) >= 5u) {
        stop_volley(g);
        return;
    }
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu)) {
        return;
    }
    find_enemy_shot_slot(g);
    if (!g->z) {
        stop_volley(g);
        return;
    }
    shot = g->x;
    set_ram8(g, shot + OBJ_ACTIVE, 1u);
    set_ram8(g, shot + OBJ_TYPE, 8u);
    set_ram8(g, shot + OBJ_PARAM, 8u);
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        set_ram8(g, shot + OBJ_PARAM, 0xFFu);
    }
    set_ram16(g, shot + 0x37u, g->dp);
    set_ram16(g, shot + OBJ_Y_SPEED, 0u);
    set_ram16(g, shot + OBJ_X_SPEED, 0xFC00u);
    set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x000Cu));
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 5u));
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x000Cu));
        set_ram16(g, shot + OBJ_X_SPEED, 0x0400u);
    }
    g->x &= 0xFFu;
    play_sound_here(g, 0x13u);
    add_obj8(g, SHOTS_FIRED, 1);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(sole_solar_rapid_shot_wait) {
    if (!animation_over(g)) {
        return;
    }
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    anim(g, 0x24u);
    set_obj8(g, OBJ_STEP, 8u);
}

ROUTINE(sole_solar_rapid_shot_end) {
    rest_after_shooting(g);
}

ROUTINE(sole_solar_close) {
    sole_solar_push_player(g);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sole_solar_close_begin(g); break;
    case 2u: sole_solar_close_wait(g); break;
    case 4u: sole_solar_sink(g); break;
    default: break;
    }
    carry_if_on_top(g);
}

ROUTINE(sole_solar_close_begin) {
    clear_orb_if_any(g);
    if (g->x != 0u) {
        set_obj16(g, ORB, 0u);
    }
    g->x &= 0xFFu;
    anim(g, 4u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sole_solar_close_wait) {
    if (!animation_over(g)) {
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(sole_solar_sink) {
    if (obj16(g, OBJ_Y) < obj16(g, HOME_Y)) {
        move_object_y(g);
        sole_solar_place_parts(g);
        return;
    }
    set_phase(g, 2u);
}

ROUTINE(sole_solar_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sole_solar_destroyed_begin(g); break;
    case 2u: sole_solar_explode(g); break;
    case 4u: sole_solar_wreck_sink(g); break;
    case 6u: sole_solar_remove(g); break;
    case 8u: sole_solar_remove(g); break;
    default: break;
    }
}

ROUTINE(sole_solar_destroyed_begin) {
    set_ram8(g, (uint16_t)(obj16(g, STEM) + 0x0Bu), 0x1Du);
    clear_orb_if_any(g);
    set_obj16(g, TIMER, 4u);
    set_obj16(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sole_solar_explode) {
    do {
        find_effect_slot(g);
        if (g->z) {
            uint16_t blast = g->x;
            add_ram8(g, blast + OBJ_ACTIVE, 1);
            set_ram8(g, blast + OBJ_TYPE, 0x2Bu);
            set_ram8(g, blast + OBJ_PARAM, (uint8_t)(obj8(g, TIMER) + obj8(g, OBJ_Y_ACCEL)));
            set_ram8(g, blast + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_ram8(g, blast + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            set_ram16(g, blast + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, blast + OBJ_Y, obj16(g, OBJ_Y));
            set_ram16(g, blast + OBJ_SPAWN_FLAG, 0u);
        }
        add_obj8(g, TIMER, -1);
    } while (!(obj8(g, TIMER) & 0x80u));
    set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    g->x &= 0xFFu;
    set_obj8(g, TIMER, 0x40u);
    spawn_explosion(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(sole_solar_wreck_sink) {
    move_object_y(g);
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) == 0u) {
        sole_solar_remove(g);
        return;
    }
    sole_solar_place_parts(g);
}

ROUTINE(sole_solar_remove) {
    clear_slot(g, obj16(g, STEM));
    clear_orb_if_any(g);
    g->x &= 0xFFu;
    set_a8(g, 3u);
    drop_random_item(g);
    if (obj8(g, OBJ_SUB_STATE) == 8u) {
        remove_and_respawn(g);
        return;
    }
    remove_object(g);
}

ROUTINE(sole_solar_place_parts) {
    uint16_t stem = obj16(g, STEM);
    uint16_t orb = obj16(g, ORB);
    set_ram16(g, (uint16_t)(stem + 8u), (uint16_t)(obj16(g, OBJ_Y) + 0x0020u));
    set_ram16(g, (uint16_t)(stem + 5u), obj16(g, OBJ_X));
    g->x = orb;
    if (orb != 0u) {
        set_ram16(g, (uint16_t)(orb + 5u), obj16(g, OBJ_X));
        set_ram16(g, (uint16_t)(orb + 8u), obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(sole_solar_limit_height) {
    uint16_t home = obj16(g, HOME_Y);
    if (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) {
        if (home < obj16(g, OBJ_Y)) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
        }
    } else if ((uint16_t)(home - HOVER_HEIGHT) >= obj16(g, OBJ_Y)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}

ROUTINE(sole_solar_face_player) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
}

ROUTINE(sole_solar_push_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
}

ROUTINE_RETURNS(sole_solar_check_weather, OUT_CARRY) {
    uint8_t needed = obj8(g, OBJ_PARAM) == 0u ? 2u : 3u;
    g->c = ram8(g, WRAM_SCENE_VARS) >= needed;
}
