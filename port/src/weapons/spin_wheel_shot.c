#include "common.h"

#define OBJ_SPIN 0x37u
#define OBJ_WEAR 0x38u
#define OBJ_LAST_WEAR 0x39u
#define OBJ_KEPT_SUB_STATE 0x3Au
#define OBJ_KEPT_STEP 0x3Bu
#define OBJ_HIT_TIMER 0x3Cu
#define OBJ_TIMER 0x3Du
#define OBJ_SPARKS 0x3Eu
#define SPARKS_PLAYING 0x03u
#define SPARKS_ANIM 0x0Bu
#define SOLID_TILE 0x33u
#define ON_WALL 0x03u
#define ON_FLOOR 0x04u
#define GLIDE_STAGE 0x0Eu
#define CEILING_HEIGHT 0x00A8u
#define TOP_SPIN 0x0400u
#define FALL_LIMIT 0xFC00u
#define SCRATCH_SPIN 0x0000u

static void spin_down(Game *g, uint16_t amount) {
    set_obj16(g, OBJ_SPIN, (uint16_t)(obj16(g, OBJ_SPIN) - amount));
}

static void stop_fall(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static void begin_break(Game *g) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void next_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(spin_wheel_set_x_speed) {
    uint16_t speed = obj16(g, OBJ_SPIN);
    set_obj16(g, OBJ_X_SPEED, obj8(g, OBJ_X_ACCEL) == 0u ? speed : (uint16_t)(0u - speed));
}

ROUTINE(spin_wheel_add_slope_speed) {
    slope_to_facing_frame(g);
    g->x = (uint8_t)(g->a * 2u);
    set_ram16(g, SCRATCH_SPIN, obj16(g, OBJ_SPIN));
    uint16_t speed = (uint16_t)(obj16(g, OBJ_SPIN) + rom16(g, SPIN_WHEEL_ADD_SLOPE_SPEED_DATA + g->x));
    if (speed >= 0x8000u || speed < TOP_SPIN) {
        set_obj16(g, OBJ_SPIN, speed);
    }
}

ROUTINE(spin_wheel_place_sparks) {
    uint16_t sparks = obj16(g, OBJ_SPARKS);
    set_ram16(g, sparks + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, sparks + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x000Au));
    uint8_t attr = ram8(g, sparks + OBJ_ATTR);
    attr = obj8(g, OBJ_X_ACCEL) == 0u ? (uint8_t)(attr | FACING_RIGHT) : (uint8_t)(attr & ~FACING_RIGHT);
    set_ram8(g, sparks + OBJ_ATTR, attr);
    g->x = sparks & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spin_wheel_show_sparks) {
    g->x = obj16(g, OBJ_SPARKS);
    if (g->x != 0u) {
        set_ram8(g, g->x + SPARKS_PLAYING, 1u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spin_wheel_hide_sparks) {
    g->x = obj16(g, OBJ_SPARKS);
    if (g->x != 0u) {
        set_ram8(g, g->x + SPARKS_PLAYING, 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spin_wheel_change_sparks) {
    g->x = obj16(g, OBJ_SPARKS);
    if (g->x != 0u) {
        g->y = obj8(g, OBJ_WEAR);
        set_ram8(g, g->x + SPARKS_ANIM, rom8(g, SPIN_WHEEL_CHANGE_SPARKS_DATA + g->y));
        set_ram8(g, g->x + SPARKS_PLAYING, 1u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spin_wheel_set_damage_look) {
    g->x = obj8(g, OBJ_WEAR);
    if (g->x >= 0x80u) {
        return;
    }
    start_anim(g, rom8(g, SPIN_WHEEL_SET_DAMAGE_LOOK_DATA + g->x));
    spin_wheel_change_sparks(g);
}

ROUTINE(spin_wheel_apply_gravity) {
    move_fall(g);
    uint16_t speed = obj16(g, OBJ_Y_SPEED);
    if (speed >= 0x8000u && speed < FALL_LIMIT) {
        set_obj16(g, OBJ_Y_SPEED, FALL_LIMIT);
    }
}

static void fall_and_collide(Game *g, uint8_t snap_off) {
    spin_wheel_apply_gravity(g);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, snap_off);
    collide_terrain(g);
}

ROUTINE(spin_wheel_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_obj8(g, OBJ_X_ACCEL, faces_right(g) ? 0u : 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIN_WHEEL_START_TILE_SET);
    set_hitbox(g, SPIN_WHEEL_START_HITBOX);
    set_obj16(g, OBJ_SPIN, TOP_SPIN);
    set_obj16(g, OBJ_SPARKS, 0u);
    set_obj8(g, OBJ_KEPT_SUB_STATE, 0u);
    set_obj8(g, OBJ_KEPT_STEP, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x46u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_FRAME, (uint8_t)(obj8(g, OBJ_FRAME) | 0x80u));
}

ROUTINE(spin_wheel_appear) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        play_sound_here(g, 0x4Du);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_phase(g, 2u);
    }
}

ROUTINE(spin_wheel_drop_begin) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= SOLID_TILE) {
        set_obj8(g, OBJ_WEAR, 0xFFu);
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_TIMER, 0x0Au);
    start_anim(g, 0x01u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void land_with_sparks(Game *g) {
    find_shot_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_obj16(g, OBJ_SPARKS, slot);
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x07u);
        set_ram8(g, slot + OBJ_PARAM, 0u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x0008u));
        set_ram8(g, slot + OBJ_STATE, 0u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0x0Cu);
        set_ram8(g, slot + OBJ_STEP, 0x0Cu);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    play_sound_here(g, 0x50u);
    set_obj8(g, OBJ_TIMER, 0x1Eu);
    stop_fall(g);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(spin_wheel_drop_fall) {
    fall_and_collide(g, 1u);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) == 0u && (ram8(g, WRAM_STAGE) != GLIDE_STAGE || obj16(g, OBJ_Y) < CEILING_HEIGHT)) {
        return;
    }
    land_with_sparks(g);
}

ROUTINE(spin_wheel_spin_up) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x50u);
    }
    spin_wheel_place_sparks(g);
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        next_phase(g, 4u);
    }
}

ROUTINE(spin_wheel_drop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: spin_wheel_drop_begin(g); break;
    case 2u: spin_wheel_drop_fall(g); break;
    case 4u: spin_wheel_spin_up(g); break;
    default: break;
    }
}

ROUTINE(spin_wheel_roll_begin) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    play_sound_here(g, 0x4Eu);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    spin_wheel_show_sparks(g);
    if (ram8(g, WRAM_STAGE) == GLIDE_STAGE) {
        stop_fall(g);
        set_obj8(g, OBJ_STEP, 6u);
    } else {
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(spin_wheel_roll_ground) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (obj8(g, OBJ_WEAR) >= 0x80u) {
        next_phase(g, 6u);
        return;
    }
    spin_wheel_add_slope_speed(g);
    spin_wheel_set_x_speed(g);
    fall_and_collide(g, 0u);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & ON_WALL) != 0u) {
        next_phase(g, 6u);
        return;
    }
    if ((touch & ON_FLOOR) != 0u) {
        stop_fall(g);
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)((uint16_t)(obj16(g, OBJ_LAST_Y) - obj16(g, OBJ_Y)) << 8));
    play_sound_here(g, 0x50u);
    set_obj8(g, OBJ_STEP, 4u);
    spin_wheel_hide_sparks(g);
}

static void climb_wall(Game *g) {
    spin_wheel_show_sparks(g);
    next_phase(g, 6u);
}

static void land_rolling(Game *g) {
    spin_wheel_change_sparks(g);
    uint16_t speed = (uint16_t)((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1);
    set_obj16(g, OBJ_Y_SPEED, speed);
    if (speed >= 0x0600u && obj8(g, OBJ_FLOOR_TILE) >= SOLID_TILE) {
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(spin_wheel_roll_air) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (obj8(g, OBJ_WEAR) >= 0x80u) {
        climb_wall(g);
        return;
    }
    spin_wheel_set_x_speed(g);
    fall_and_collide(g, 1u);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & ON_FLOOR) != 0u) {
        if ((touch & ON_WALL) != 0u) {
            climb_wall(g);
        } else {
            land_rolling(g);
        }
        return;
    }
    if ((touch & ON_WALL) == 0u) {
        spin_down(g, 0x0004u);
        spin_wheel_hide_sparks(g);
        return;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~FACING_RIGHT));
    if (obj8(g, OBJ_X_ACCEL) == 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | FACING_RIGHT));
    }
    spin_down(g, 0x0010u);
}

ROUTINE(spin_wheel_roll_straight) {
    spin_wheel_set_x_speed(g);
    move_object(g);
}

ROUTINE(spin_wheel_roll) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: spin_wheel_roll_begin(g); break;
    case 2u: spin_wheel_roll_ground(g); break;
    case 4u: spin_wheel_roll_air(g); break;
    case 6u: spin_wheel_roll_straight(g); break;
    default: break;
    }
    spin_wheel_place_sparks(g);
}

ROUTINE(spin_wheel_wall_begin) {
    spin_wheel_show_sparks(g);
    set_obj8(g, OBJ_TIMER, 0x1Eu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(spin_wheel_wall_grind) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (obj8(g, OBJ_WEAR) >= 0x80u) {
        begin_break(g);
        return;
    }
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) != 0u) {
        spin_down(g, 0x0008u);
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_SPIN));
    spin_wheel_hide_sparks(g);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(spin_wheel_wall_climb) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (obj8(g, OBJ_WEAR) >= 0x80u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_STEP, 6u);
        spin_wheel_hide_sparks(g);
        return;
    }
    spin_wheel_apply_gravity(g);
    set_obj16(g, OBJ_SPIN, obj16(g, OBJ_Y_SPEED));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_WALL) == 0u) {
        next_phase(g, 4u);
    }
}

ROUTINE(spin_wheel_unused_end) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(spin_wheel_wall_fall) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    fall_and_collide(g, 1u);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) != 0u) {
        begin_break(g);
    }
}

ROUTINE(spin_wheel_wall) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: spin_wheel_wall_begin(g); break;
    case 2u: spin_wheel_wall_grind(g); break;
    case 4u: spin_wheel_wall_climb(g); break;
    case 6u: spin_wheel_wall_fall(g); break;
    default: break;
    }
    spin_wheel_place_sparks(g);
}

ROUTINE(spin_wheel_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_SPIN, 0xFFu);
        set_obj8(g, OBJ_WEAR, 0xFFu);
        begin_break(g);
        return;
    }
    set_obj8(g, OBJ_LAST_WEAR, obj8(g, OBJ_WEAR));
    set_obj8(g, OBJ_STEP, obj8(g, OBJ_KEPT_STEP));
    g->x = obj8(g, OBJ_KEPT_SUB_STATE);
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
    switch (g->x) {
    case 0u: spin_wheel_appear(g); break;
    case 2u: spin_wheel_drop(g); break;
    case 4u: spin_wheel_roll(g); break;
    case 6u: spin_wheel_wall(g); break;
    default: break;
    }
    set_obj8(g, OBJ_KEPT_SUB_STATE, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, OBJ_KEPT_STEP, obj8(g, OBJ_STEP));
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if (obj8(g, OBJ_WEAR) != obj8(g, OBJ_LAST_WEAR)) {
        spin_wheel_set_damage_look(g);
    }
}

ROUTINE(spin_wheel_hit_begin) {
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    stop_fall(g);
    set_obj8(g, OBJ_HIT_TIMER, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(spin_wheel_hit_wait) {
    spin_down(g, 0x0008u);
    if (obj16(g, OBJ_SPIN) >= 0x8000u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    add_obj8(g, OBJ_HIT_TIMER, -1);
    if (obj8(g, OBJ_HIT_TIMER) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_HIT_TIMER, 0x0Au);
        set_obj8(g, OBJ_STATE, 2u);
    }
}

ROUTINE(spin_wheel_hit) {
    set_obj8(g, OBJ_LAST_WEAR, obj8(g, OBJ_WEAR));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: spin_wheel_hit_begin(g); break;
    case 2u: spin_wheel_hit_wait(g); break;
    default: break;
    }
    if (obj8(g, OBJ_WEAR) != obj8(g, OBJ_LAST_WEAR)) {
        spin_wheel_set_damage_look(g);
    }
}

ROUTINE(spin_wheel_break_begin) {
    g->x = obj16(g, OBJ_SPARKS);
    if (g->x != 0u) {
        set_ram16(g, g->x, 0u);
        set_ram16(g, g->x + 2u, 0u);
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(spin_wheel_remove) {
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) != 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    }
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    remove_enemy(g);
}

ROUTINE(spin_wheel_break_fall) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        spin_wheel_remove(g);
        return;
    }
    spin_wheel_apply_gravity(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a < SOLID_TILE) {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) == 0u) {
            return;
        }
    }
    stop_fall(g);
}

ROUTINE(spin_wheel_break) {
    if (obj8(g, OBJ_WEAR) < 0x80u) {
        spin_wheel_hit(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: spin_wheel_break_begin(g); break;
    case 2u: spin_wheel_break_fall(g); break;
    case 4u: spin_wheel_remove(g); break;
    default: break;
    }
}

ROUTINE(update_spin_wheel_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: spin_wheel_start(g); break;
    case 0x02u: spin_wheel_run(g); break;
    case 0x04u:
    case 0x06u: spin_wheel_hit(g); break;
    case 0x08u: spin_wheel_break(g); break;
    default: break;
    }
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}
