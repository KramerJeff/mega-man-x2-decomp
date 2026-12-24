#include "helpers.h"

#define FISH_PALETTE 0x33u
#define FISH_CHOICE_TIMER 0x34u
#define FISH_PHASE 0x35u
#define FISH_UPWARD 0x36u
#define FISH_DEPTH 0x37u
#define FISH_VEER_TIMER 0x39u
#define FISH_CHOICES 0x3Au
#define FISH_AT_WALL 0x3Bu
#define FISH_HOME_Y 0x3Cu
#define FISH_DEPTH_RANGE 0x48u
#define FACING_RIGHT 0x40u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool facing_right(const Game *g) {
    return (obj8(g, OBJ_ATTR) & FACING_RIGHT) != 0u;
}

static void choose_again(Game *g) {
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, FISH_PHASE, 0u);
}

static void swim_and_animate(Game *g) {
    move_object(g);
    collide_terrain(g);
    step_anim(g);
}

static void reverse_y_speed(Game *g) {
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)-obj16(g, OBJ_Y_SPEED));
}

static void swim_level_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0200u : 0xFE00u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static uint8_t probe_ahead(Game *g, uint8_t offset) {
    set_obj8(g, OBJ_PROBE_X, facing_right(g) ? (uint8_t)-offset : offset);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    return (uint8_t)g->a;
}

static bool below_solid(uint8_t kind) {
    return ((uint8_t)(kind - 0x0Eu) & 0x80u) != 0u;
}

ROUTINE(update_fishern) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: fishern_start(g); break;
    case 2u: fishern_run(g); break;
    case 4u: fishern_destroyed(g); break;
    default: break;
    }
}

ROUTINE(fishern_start) {
    init_object(g);
    set_obj16(g, FISH_HOME_Y, obj16(g, OBJ_Y));
    if (obj8(g, OBJ_PARAM) != 0u && !((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u)) {
        add_obj16(g, OBJ_X, -0x120);
    }
    set_obj8(g, FISH_PALETTE, (uint8_t)(obj8(g, OBJ_ATTR) & 0x0Eu));
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, FISH_CHOICES, 0u);
    set_obj8(g, FISH_AT_WALL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FISHERN_START_HITBOX);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | FACING_RIGHT));
    if (!((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~FACING_RIGHT));
    }
    set_obj8(g, FISH_CHOICE_TIMER, 0x14u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    fishern_run(g);
}

static bool fish_dies(Game *g) {
    uint8_t clear = ram8(g, WRAM_CLEAR_ENEMIES);
    if (clear != 0u) {
        if (clear & 0x80u) {
            return true;
        }
        set_obj16(g, OBJ_TILE_SET, (uint16_t)(obj16(g, OBJ_TILE_SET) - 1u));
        if (obj16(g, OBJ_TILE_SET) == 0u) {
            return true;
        }
    }
    if (obj8(g, OBJ_SUB_STATE) != 4u && obj8(g, FISH_CHOICE_TIMER) == 0u) {
        fishern_choose_move(g);
        set_obj8(g, FISH_CHOICE_TIMER, 0x14u);
    }
    take_shot_hits(g);
    if (g->z) {
        return false;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    return (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
}

ROUTINE(fishern_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FISH_PALETTE)));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: fishern_swim_start(g); break;
    case 2u: fishern_swim(g); break;
    case 4u: fishern_turn(g); break;
    default: break;
    }
    fishern_stay_under_water(g);
    fishern_keep_depth_range(g);
    if (fish_dies(g)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    }
}

ROUTINE(fishern_swim_start) {
    set_phase(g, 2u);
    set_obj8(g, FISH_PHASE, 0u);
    start_anim(g, 0u);
    fishern_swim(g);
}

ROUTINE(fishern_swim) {
    uint8_t touch;
    bool wall;
    move_object(g);
    collide_terrain(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: fishern_swim_level(g); break;
    case 2u: fishern_swim_to_depth(g); break;
    case 4u: fishern_veer_short(g); break;
    case 6u: fishern_veer_long(g); break;
    case 8u: fishern_veer_away_short(g); break;
    case 10u: fishern_veer_away_long(g); break;
    default: break;
    }
    wall = !below_solid(probe_ahead(g, 0xC0u));
    if (!wall) {
        if (below_solid(probe_ahead(g, 0xF0u))) {
            set_obj8(g, FISH_AT_WALL, 0u);
            return;
        }
    }
    if (obj8(g, FISH_AT_WALL) == 0u) {
        set_phase(g, 4u);
        set_obj8(g, FISH_AT_WALL, 0u);
        return;
    }
    if (obj8(g, OBJ_STEP) == 2u) {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, FISH_PHASE, 0u);
    }
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & 0x0Cu) && (touch & 0x03u)) {
        set_phase(g, 4u);
    }
}

ROUTINE(fishern_swim_level) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_swim_level_start(g); break;
    case 2u: fishern_swim_level_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_swim_level_start) {
    swim_level_speed(g);
    start_anim(g, 0u);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_swim_level_step(g);
}

ROUTINE(fishern_swim_level_step) {
    add_obj8(g, FISH_CHOICE_TIMER, -1);
    step_anim(g);
}

ROUTINE(fishern_swim_to_depth) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_swim_to_depth_start(g); break;
    case 2u: fishern_swim_to_depth_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_swim_to_depth_start) {
    fishern_set_diagonal_speed(g);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_swim_to_depth_step(g);
}

ROUTINE(fishern_swim_to_depth_step) {
    uint16_t off = (uint16_t)(obj16(g, OBJ_Y) - obj16(g, FISH_DEPTH));
    if (off & 0x8000u) {
        off = (uint16_t)-off;
    }
    if ((off & 0xFFF8u) == 0u) {
        choose_again(g);
    }
    step_anim(g);
}

ROUTINE(fishern_veer_short) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_veer_short_start(g); break;
    case 2u: fishern_veer_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_veer_short_start) {
    fishern_set_diagonal_speed(g);
    set_obj8(g, FISH_VEER_TIMER, 6u);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_veer_long(g);
}

ROUTINE(fishern_veer_long) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_veer_long_start(g); break;
    case 2u: fishern_veer_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_veer_long_start) {
    set_obj8(g, FISH_VEER_TIMER, 0x0Eu);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_veer_away_short(g);
}

ROUTINE(fishern_veer_away_short) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_veer_away_short_start(g); break;
    case 2u: fishern_veer_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_veer_away_short_start) {
    fishern_set_diagonal_speed(g);
    reverse_y_speed(g);
    set_obj8(g, FISH_VEER_TIMER, 6u);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_veer_away_long(g);
}

ROUTINE(fishern_veer_away_long) {
    switch (obj8(g, FISH_PHASE)) {
    case 0u: fishern_veer_away_long_start(g); break;
    case 2u: fishern_veer_step(g); break;
    default: break;
    }
}

ROUTINE(fishern_veer_away_long_start) {
    fishern_set_diagonal_speed(g);
    reverse_y_speed(g);
    set_obj8(g, FISH_VEER_TIMER, 0x0Eu);
    set_obj8(g, FISH_PHASE, 2u);
    fishern_veer_step(g);
}

ROUTINE(fishern_veer_step) {
    add_obj8(g, FISH_VEER_TIMER, -1);
    if (obj8(g, FISH_VEER_TIMER) == 0u) {
        choose_again(g);
    }
    step_anim(g);
}

ROUTINE(fishern_turn) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: fishern_turn_start(g); break;
    case 2u: fishern_turn_brake(g); break;
    case 4u: fishern_turn_flip(g); break;
    case 6u: fishern_turn_speed_up(g); break;
    default: break;
    }
}

ROUTINE(fishern_turn_start) {
    swim_level_speed(g);
    add_obj8(g, FISH_AT_WALL, 1);
    start_anim(g, 1u);
    set_obj8(g, OBJ_STEP, 2u);
    fishern_turn_brake(g);
}

ROUTINE(fishern_turn_brake) {
    uint16_t speed = (uint16_t)(obj16(g, OBJ_X_SPEED) + 0x20u);
    bool stopped;
    if (obj16(g, OBJ_GROUP) & 0x4000u) {
        speed = (uint16_t)(speed - 0x40u);
        stopped = speed == 0u;
    } else {
        stopped = (speed & obj16(g, OBJ_GROUP)) == 0u;
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    if (stopped) {
        start_anim(g, 2u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    swim_and_animate(g);
}

ROUTINE(fishern_turn_flip) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ FACING_RIGHT));
        start_anim(g, 1u);
        set_obj8(g, OBJ_STEP, 6u);
    }
    step_anim(g);
}

ROUTINE(fishern_turn_speed_up) {
    uint16_t speed = (uint16_t)(obj16(g, OBJ_X_SPEED) + 0x20u);
    if (!(obj16(g, OBJ_GROUP) & 0x4000u)) {
        speed = (uint16_t)(speed - 0x40u);
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    if (speed == 0x0200u || speed == 0xFE00u) {
        set_phase(g, 2u);
    }
    swim_and_animate(g);
}

ROUTINE(fishern_destroyed) {
    set_a8(g, 3u);
    drop_random_item(g);
    spawn_explosion(g);
    remove_and_respawn(g);
}

ROUTINE(fishern_choose_move) {
    uint16_t away;
    uint16_t depth;
    add_obj8(g, FISH_CHOICES, 1);
    if (obj8(g, FISH_CHOICES) == 3u) {
        away = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
        if (obj16(g, OBJ_GROUP) & 0x4000u) {
            away = (uint16_t)-away;
        }
        set_obj8(g, FISH_CHOICES, 0u);
        if (!(away & 0x8000u)) {
            set_phase(g, 4u);
            return;
        }
    }
    random(g);
    g->x = g->a & 0x0Fu;
    set_obj8(g, FISH_UPWARD, 0xFFu);
    depth = ram16(g, WRAM_PLAYER_Y);
    set_obj16(g, FISH_DEPTH, depth);
    depth = (uint16_t)(depth - obj16(g, OBJ_Y));
    if (depth & 0x8000u) {
        add_obj16(g, FISH_UPWARD, 1);
        depth = (uint16_t)-depth;
    }
    if ((uint16_t)(depth - 0x38u) & 0x8000u) {
        set_obj8(g, OBJ_STEP, rom8(g, FISHERN_CHOOSE_MOVE_DATA + g->x));
    } else {
        set_obj8(g, OBJ_STEP, rom8(g, FISHERN_CHOOSE_MOVE_STEP + g->x));
    }
    set_obj8(g, FISH_PHASE, 0u);
}

ROUTINE(fishern_set_diagonal_speed) {
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0100u : 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, obj8(g, FISH_UPWARD) != 0u ? 0xFE00u : 0x0200u);
}

ROUTINE(fishern_stay_under_water) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0xF0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0x0Eu && !(obj16(g, OBJ_Y_SPEED) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}

ROUTINE(fishern_keep_depth_range) {
    uint16_t y = obj16(g, OBJ_Y);
    uint16_t home = obj16(g, FISH_HOME_Y);
    bool past_bottom = ((uint16_t)(home + FISH_DEPTH_RANGE - y) & 0x8000u) != 0u;
    if (past_bottom || !((uint16_t)(home - FISH_DEPTH_RANGE - y) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}
