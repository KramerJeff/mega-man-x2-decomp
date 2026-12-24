#include "helpers.h"

#define LOID_FACING 0x33u
#define LOID_TIMER 0x34u
#define LOID_HIT_TIMER 0x35u
#define LOID_PUSH_X_SPEED 0x36u
#define LOID_SAVED_Y_SPEED 0x38u
#define LOID_HIT_SIDE 0x3Au
#define LOID_LAST_HEALTH 0x3Bu
#define LOID_DASH_UNUSED OBJ_TILE_SET
#define LOID_KNOCKBACK 0x32u
#define RIDING 0x40u
#define TURN_AROUND 0x80u
#define VEHICLE_GROUP (WRAM_VEHICLE_ACTIVE + OBJ_GROUP)
#define VEHICLE_FACING (WRAM_VEHICLE_ACTIVE + 0x33u)
#define VEHICLE_SUB_STATE (WRAM_VEHICLE_ACTIVE + OBJ_SUB_STATE)
#define VEHICLE_STEP (WRAM_VEHICLE_ACTIVE + OBJ_STEP)
#define PUNCH_HITBOXES 0xCDA8u
#define BODY_HITBOX 0xCD9Eu

static void set_phase(Game *g, uint8_t phase) {
    set_a8(g, phase);
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool first_time(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static bool touching(const Game *g, uint8_t sides) {
    return (obj8(g, OBJ_TERRAIN_TOUCH) & sides) != 0u;
}

static bool frame_marked(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static bool dashes_right(const Game *g) {
    return (obj8(g, LOID_FACING) & 0x40u) != 0u;
}

static void stop_vertical(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static void start_falling(Game *g) {
    stop_vertical(g);
    set_phase(g, 0x16u);
}

static void mark_turn_round(Game *g) {
    set_obj8(g, OBJ_GROUP, (uint8_t)(obj8(g, OBJ_GROUP) | TURN_AROUND));
}

static bool player_nearer_than(Game *g, uint8_t distance) {
    g->a = distance;
    ride_loid_compare_player_distance(g);
    return !g->c;
}

ROUTINE(update_ride_loid) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ride_loid_start(g); break;
    case 2u: ride_loid_run(g); break;
    case 4u: ride_loid_die(g); break;
    default: break;
    }
}

static void place_vehicle(Game *g) {
    uint16_t x = (uint16_t)(obj16(g, OBJ_X) + 0x0020u);
    add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
    set_ram8(g, WRAM_VEHICLE_TYPE, 0u);
    set_ram8(g, VEHICLE_FACING, 0u);
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        set_ram16(g, VEHICLE_FACING, (uint16_t)(ram16(g, VEHICLE_FACING) | 0x0040u));
        x = (uint16_t)(obj16(g, OBJ_X) + 0xFFE0u + 1u);
    }
    set_ram16(g, WRAM_VEHICLE_X, x);
    set_ram16(g, WRAM_VEHICLE_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFF0u));
    set_ram16(g, WRAM_VEHICLE_STATE, 0u);
    set_ram16(g, VEHICLE_STEP, 0u);
    g->x &= 0xFFu;
}

ROUTINE(ride_loid_start) {
    uint8_t kind;
    if (obj8(g, OBJ_PARAM) != 1u) {
        list_same_enemies(g);
        if ((uint8_t)g->y != 0u) {
            remove_and_respawn(g);
            return;
        }
    }
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, LOID_FACING, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, LOID_LAST_HEALTH, 3u);
    set_obj8(g, LOID_HIT_TIMER, 0u);
    set_obj8(g, OBJ_GROUP, 0u);
    set_obj8(g, LOID_KNOCKBACK, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_LOID_START_HITBOX);
    set_obj16(g, LOID_PUSH_X_SPEED, 0u);
    set_obj16(g, LOID_SAVED_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    kind = obj8(g, OBJ_PARAM);
    if (!(kind & 0x80u)) {
        if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
            place_vehicle(g);
            if (obj8(g, OBJ_PARAM) != 0u) {
                remove_and_respawn(g);
            }
            return;
        }
        if (kind != 0u) {
            remove_and_respawn(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_HEALTH, 0x30u);
    add_obj16(g, OBJ_Y, -16);
}

static void react_to_hit(Game *g) {
    uint8_t shot;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    if (!(obj8(g, OBJ_GROUP) & RIDING)) {
        return;
    }
    set_obj8(g, LOID_HIT_SIDE, ram8(g, WRAM_HIT_SIDE));
    set_obj8(g, LOID_FACING, ram8(g, WRAM_HIT_SIDE));
    set_a8(g, 0x13u);
    spawn_ride_armour_effect(g);
    shot = ram8(g, WRAM_HIT_SHOT_TYPE);
    play_sound_here(g, shot == 0x19u || shot == 0x1Au ? 0x34u : 0x0Du);
    set_obj8(g, LOID_HIT_TIMER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 5u);
    set_obj8(g, LOID_KNOCKBACK, 2u);
}

ROUTINE(ride_loid_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 37u) | obj8(g, LOID_FACING)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: ride_loid_on_foot(g); break;
    case 0x02u: ride_loid_jump_to_armour(g); break;
    case 0x04u: ride_loid_board(g); break;
    case 0x06u: ride_loid_stand(g); break;
    case 0x08u: ride_loid_punch(g); break;
    case 0x0Au: ride_loid_walk(g); break;
    case 0x0Cu: ride_loid_jump(g); break;
    case 0x0Eu: ride_loid_air_punch(g); break;
    case 0x10u: ride_loid_dash(g); break;
    case 0x12u: ride_loid_dash_punch(g); break;
    case 0x14u: ride_loid_shoot(g); break;
    case 0x16u: ride_loid_fall(g); break;
    case 0x18u: ride_loid_land(g); break;
    case 0x1Au: ride_loid_dash_end(g); break;
    default: break;
    }
    draw_on_screen(g);
    set_obj8(g, LOID_LAST_HEALTH, obj8(g, OBJ_HEALTH) & 0x7Fu);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_a8(g, (obj8(g, OBJ_GROUP) & RIDING) ? 4u : 6u);
            drop_random_item(g);
            return;
        }
        react_to_hit(g);
    }
    ride_loid_count_hit_time(g);
    ride_loid_knockback(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, LOID_FACING)));
    hurt_player_on_touch(g);
    collide_terrain(g);
}

ROUTINE(ride_loid_on_foot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: ride_loid_on_foot_start(g); break;
    case 2u: ride_loid_on_foot_wait(g); break;
    case 4u: ride_loid_on_foot_pause(g); break;
    default: break;
    }
    ride_loid_check_armour_taken(g);
}

ROUTINE_RETURNS(ride_loid_on_foot_start, OUT_A8) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x1Du);
    ride_loid_on_foot_wait(g);
}

ROUTINE_RETURNS(ride_loid_on_foot_wait, OUT_A8) {
    g->a = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X) + 0x0060u);
    if (g->a < 0x00C0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, LOID_TIMER, 0x3Cu);
    }
    ride_loid_check_hurt(g);
    step_anim(g);
}

ROUTINE_RETURNS(ride_loid_on_foot_pause, OUT_A8) {
    ride_loid_check_hurt(g);
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) == 0u) {
        set_phase(g, 2u);
        return;
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_loid_check_hurt, OUT_A8) {
    set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a != 3u) {
        set_phase(g, 2u);
    }
}

ROUTINE(ride_loid_jump_to_armour) {
    if (first_time(g)) {
        uint16_t speed = 0x0100u;
        set_obj8(g, LOID_FACING, 0x40u);
        if (ram16(g, WRAM_VEHICLE_X) < obj16(g, OBJ_X)) {
            set_obj16(g, LOID_FACING, (uint16_t)(obj16(g, LOID_FACING) & ~0x0040u));
            speed = 0xFF00u;
        }
        set_obj16(g, OBJ_X_SPEED, speed);
        set_obj16(g, OBJ_Y_SPEED, 0x0500u);
        g->x &= 0xFFu;
        set_obj8(g, OBJ_TERRAIN_TOUCH, (uint8_t)(obj8(g, OBJ_TERRAIN_TOUCH) & ~4u));
        start_anim(g, 0x1Fu);
    }
    if (touching(g, 4u)) {
        ride_loid_check_armour_taken(g);
        if (g->z) {
            set_obj8(g, OBJ_GROUP, (uint8_t)(obj8(g, OBJ_GROUP) | RIDING));
            set_obj8(g, OBJ_HEALTH, 0x30u);
            set_ram8(g, WRAM_VEHICLE_ACTIVE, 0u);
            set_ram8(g, WRAM_VEHICLE_STATE, 0u);
            set_ram8(g, VEHICLE_SUB_STATE, 0u);
            set_ram8(g, VEHICLE_STEP, 0u);
            add_obj16(g, OBJ_Y, -8);
            set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_LOID_JUMP_TO_ARMOUR_HITBOX);
            set_phase(g, 4u);
            return;
        }
    }
    move_brake_both(g);
}

ROUTINE(ride_loid_board) {
    if (first_time(g)) {
        set_obj8(g, LOID_FACING, obj8(g, LOID_FACING) ^ 0x40u);
        start_anim(g, 9u);
    }
    if (frame_marked(g)) {
        set_phase(g, 6u);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 1u) {
        spawn_ride_armour_step_spark(g);
    }
    step_anim(g);
}

ROUTINE(ride_loid_stand) {
    if (first_time(g)) {
        set_obj8(g, OBJ_GROUP, (uint8_t)(obj8(g, OBJ_GROUP) | RIDING));
        set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_LOID_JUMP_TO_ARMOUR_HITBOX);
        set_obj8(g, LOID_TIMER, random8(g) & 0x3Fu);
        start_anim(g, 0u);
    }
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) == 0u) {
        set_phase(g, 0x0Au);
        return;
    }
    if (!touching(g, 4u)) {
        start_falling(g);
    }
}

ROUTINE(ride_loid_punch) {
    if (first_time(g)) {
        start_anim(g, 2u);
    }
    if (frame_marked(g)) {
        set_phase(g, 6u);
        return;
    }
    ride_loid_punch_hit(g);
    step_anim(g);
}

ROUTINE(ride_loid_walk) {
    uint8_t footfall;
    if (first_time(g)) {
        start_anim(g, 1u);
    }
    if (!touching(g, 4u)) {
        start_falling(g);
        return;
    }
    ride_loid_set_walk_speed(g);
    move_object_x(g);
    if (!player_nearer_than(g, 0x70u)) {
        set_phase(g, 0x10u);
        return;
    }
    ride_loid_check_dodge(g);
    if (g->c) {
        set_phase(g, 0x0Cu);
        return;
    }
    if (touching(g, 3u)) {
        mark_turn_round(g);
        set_phase(g, 0x0Cu);
        return;
    }
    if (player_nearer_than(g, 0x35u)) {
        set_phase(g, 8u);
        return;
    }
    step_anim(g);
    footfall = obj8(g, OBJ_FRAME_FLAGS) & 3u;
    if (footfall != 0u) {
        play_sound_here(g, (uint8_t)(footfall + 0x31u));
    }
}

ROUTINE(ride_loid_jump) {
    if (first_time(g)) {
        if (!(obj8(g, OBJ_GROUP) & TURN_AROUND) && !(random8(g) & 1u)) {
            set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
        }
        set_obj8(g, OBJ_GROUP, (uint8_t)(obj8(g, OBJ_GROUP) & ~TURN_AROUND));
        set_obj8(g, OBJ_Y_SPEED, 0x53u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 5u);
        play_sound_here(g, 0x31u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 8u);
        set_a8(g, 0x12u);
        spawn_ride_armour_effect(g);
        start_anim(g, 3u);
    }
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) || touching(g, 8u)) {
        set_phase(g, 0x16u);
        return;
    }
    if (player_nearer_than(g, 0x35u)) {
        set_phase(g, 0x0Eu);
        return;
    }
    move_brake_both(g);
}

ROUTINE(ride_loid_air_punch) {
    if (first_time(g)) {
        start_anim(g, 5u);
    }
    if (touching(g, 8u)) {
        stop_vertical(g);
    }
    if (touching(g, 4u)) {
        set_phase(g, 0x18u);
        return;
    }
    if (frame_marked(g)) {
        set_a8(g, (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) ? 0x0Cu : 0x16u);
        set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
        return;
    }
    ride_loid_punch_hit(g);
    move_brake_both(g);
    step_anim(g);
}

ROUTINE(ride_loid_dash) {
    if (first_time(g)) {
        set_obj16(g, OBJ_X_SPEED, dashes_right(g) ? 0x0400u : 0xFC00u);
        set_obj8(g, LOID_DASH_UNUSED, 0u);
        play_sound_here(g, 0x30u);
        set_obj8(g, LOID_TIMER, 0x40u);
        start_anim(g, 6u);
    }
    spawn_ride_armour_slide_dust(g);
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) == 0u) {
        set_phase(g, 0x1Au);
        return;
    }
    if (!touching(g, 4u)) {
        start_falling(g);
        return;
    }
    if (touching(g, 3u)) {
        mark_turn_round(g);
        set_phase(g, 0x0Cu);
        return;
    }
    if (player_nearer_than(g, 0x50u)) {
        set_phase(g, 0x12u);
        return;
    }
    move_object_x(g);
    step_anim(g);
}

ROUTINE(ride_loid_dash_punch) {
    if (first_time(g)) {
        start_anim(g, 8u);
    }
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) != 0u) {
        if (!touching(g, 4u)) {
            start_falling(g);
            return;
        }
        if (!touching(g, 3u)) {
            ride_loid_punch_hit(g);
            move_object_x(g);
            step_anim(g);
            return;
        }
    }
    set_phase(g, 0x1Au);
}

ROUTINE(ride_loid_dash_end) {
    if (first_time(g)) {
        start_anim(g, 7u);
    }
    if (frame_marked(g)) {
        set_phase(g, 0x0Au);
        return;
    }
    step_anim(g);
}

ROUTINE(ride_loid_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: ride_loid_shoot_start(g); break;
    case 2u: ride_loid_shoot_fire(g); break;
    case 4u: ride_loid_shoot_wait(g); break;
    default: break;
    }
}

ROUTINE(ride_loid_shoot_wait) {
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) == 0u) {
        ride_loid_shoot_start(g);
    }
}

ROUTINE(ride_loid_shoot_start) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x1Eu);
    ride_loid_face_player(g);
    ride_loid_shoot_fire(g);
}

ROUTINE(ride_loid_shoot_fire) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t shot = g->x;
            add_ram8(g, shot + OBJ_ACTIVE, 1);
            set_ram8(g, shot + OBJ_TYPE, 0x21u);
            set_ram8(g, shot + OBJ_ATTR, obj8(g, LOID_FACING));
            set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFFAu));
            set_ram16(g, shot + OBJ_X, (uint16_t)((dashes_right(g) ? 0x0013u : 0xFFEDu) + obj16(g, OBJ_X)));
        }
    }
    if (frame_marked(g)) {
        set_obj8(g, LOID_TIMER, 0x3Cu);
        start_anim(g, 0x1Du);
        set_obj8(g, OBJ_STEP, 4u);
    }
    step_anim(g);
}

ROUTINE(ride_loid_fall) {
    if (first_time(g)) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 8u);
        start_anim(g, 3u);
    }
    if (touching(g, 4u)) {
        set_phase(g, 0x18u);
        return;
    }
    if (!((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    move_brake_both(g);
}

ROUTINE(ride_loid_land) {
    if (first_time(g)) {
        g->x = 2u;
        g->y = 1u;
        set_a8(g, 0x0Au);
        start_shake_y_with(g);
        play_sound_here(g, 0x32u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        spawn_ride_armour_step_spark(g);
        spawn_ride_armour_landing_dust(g);
        start_anim(g, 4u);
    }
    if (frame_marked(g)) {
        set_phase(g, 0x0Au);
        return;
    }
    step_anim(g);
}

ROUTINE(ride_loid_die) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, LOID_TIMER, 1u);
        if (obj8(g, OBJ_GROUP) & RIDING) {
            set_obj8(g, LOID_TIMER, 0x1Eu);
            spawn_ride_armour_debris(g);
            spawn_ride_armour_pieces(g);
            spawn_ride_armour_scraps(g);
        }
        return;
    }
    add_obj8(g, LOID_TIMER, -1);
    if (obj8(g, LOID_TIMER) == 0u) {
        spawn_explosion(g);
        remove_and_respawn(g);
        return;
    }
    set_ram16(g, 0x0000u, 0xFFF0u);
    set_ram16(g, 0x0002u, 0xFFE0u);
    set_ram16(g, 0x0004u, 0x001Fu);
    set_ram16(g, 0x0006u, 0x003Fu);
    set_ram8(g, 0x0008u, 7u);
    spawn_random_explosions(g);
}

ROUTINE_RETURNS(ride_loid_check_armour_taken, OUT_ZERO) {
    if (ram8(g, VEHICLE_GROUP) & RIDING) {
        set_phase(g, 0x14u);
        g->z = false;
    } else {
        set_a8(g, 0u);
        g->z = true;
    }
}

ROUTINE_RETURNS(ride_loid_face_player, OUT_A8) {
    g->a = ram16(g, WRAM_PLAYER_X);
    g->x = g->a >= obj16(g, OBJ_X) ? 0x40u : 0u;
    set_obj8(g, LOID_FACING, (uint8_t)g->x);
}

ROUTINE(ride_loid_set_walk_speed) {
    ride_loid_face_player(g);
    g->a = dashes_right(g) ? 0x0178u : 0xFE88u;
    set_obj16(g, OBJ_X_SPEED, g->a);
}

ROUTINE_RETURNS(ride_loid_compare_player_distance, OUT_CARRY) {
    uint16_t limit = g->a;
    uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    set_ram16(g, 0x0000u, limit);
    if (distance & 0x8000u) {
        distance = (uint16_t)-distance;
    }
    g->a = distance;
    g->c = distance >= limit;
}

ROUTINE_RETURNS(ride_loid_check_dodge, OUT_CARRY) {
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    if (obj16(g, OBJ_Y) >= player_y && (uint16_t)(obj16(g, OBJ_Y) - player_y) >= 0x0018u) {
        mark_turn_round(g);
        g->c = true;
        return;
    }
    g->c = ram8(g, WRAM_RIDE_ARMOUR_PUNCHING) != 0u &&
           (ram8(g, WRAM_PLAYER_ATTR) & 0x40u) != obj8(g, LOID_FACING);
}

ROUTINE(ride_loid_punch_hit) {
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x40u)) {
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)(((obj16(g, OBJ_FRAME_FLAGS) & 0x0030u) >> 2) + PUNCH_HITBOXES));
    set_obj8(g, OBJ_DAMAGE, 4u);
    hurt_player_on_touch(g);
    if (!g->z) {
        play_sound_here(g, 0x34u);
    }
    set_obj16(g, OBJ_HITBOX, BODY_HITBOX);
    set_obj8(g, OBJ_DAMAGE, 3u);
}

ROUTINE(ride_loid_count_hit_time) {
    if (obj8(g, LOID_HIT_TIMER) != 0u) {
        add_obj8(g, LOID_HIT_TIMER, -1);
        if (obj8(g, LOID_HIT_TIMER) == 0u) {
            set_obj8(g, OBJ_WEAKNESS, 3u);
        }
    }
}

ROUTINE(ride_loid_knockback) {
    g->x = obj8(g, LOID_KNOCKBACK);
    switch (g->x) {
    case 0u: ride_loid_knockback_none(g); break;
    case 2u: ride_loid_knockback_start(g); break;
    case 4u: ride_loid_knockback_slide(g); break;
    default: break;
    }
}

ROUTINE(ride_loid_knockback_start) {
    uint16_t push;
    set_obj8(g, LOID_KNOCKBACK, 4u);
    set_obj8(g, LOID_DASH_UNUSED, 0u);
    set_ram8(g, 0x0000u, obj8(g, OBJ_HEALTH) & 0x7Fu);
    push = (uint16_t)((uint8_t)(obj8(g, LOID_LAST_HEALTH) - ram8(g, 0x0000u)) << 8);
    if (push >= 0x0800u) {
        push = 0x0700u;
    }
    if (obj8(g, LOID_HIT_SIDE) & 0x40u) {
        push = (uint16_t)-push;
    }
    g->a = push;
    set_obj16(g, LOID_PUSH_X_SPEED, push);
}

ROUTINE(ride_loid_knockback_none) {
    (void)g;
}

static void swap_speed(Game *g) {
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    set_obj16(g, OBJ_X_SPEED, obj16(g, LOID_PUSH_X_SPEED));
    set_obj16(g, LOID_PUSH_X_SPEED, speed);
}

ROUTINE(ride_loid_knockback_slide) {
    uint16_t speed;
    swap_speed(g);
    set_obj16(g, LOID_SAVED_Y_SPEED, obj16(g, OBJ_Y_SPEED));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x4040u);
    g->x &= 0xFFu;
    if (touching(g, 4u)) {
        spawn_ride_armour_slide_dust(g);
    }
    set_obj8(g, LOID_FACING, obj8(g, LOID_HIT_SIDE));
    if (obj8(g, LOID_HIT_SIDE) & 0x40u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    speed = obj16(g, OBJ_X_SPEED);
    if (speed & 0x8000u) {
        speed = (uint16_t)-speed;
    }
    if (speed < 0x0040u) {
        set_obj8(g, LOID_KNOCKBACK, 0u);
    }
    swap_speed(g);
    set_obj16(g, OBJ_Y_SPEED, obj16(g, LOID_SAVED_Y_SPEED));
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    g->x &= 0xFFu;
}
