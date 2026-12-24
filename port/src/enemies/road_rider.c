#include "helpers.h"

#define RIDER_FACING 0x33u
#define RIDER_SLOPE 0x35u
#define RIDER_LAST_SLOPE 0x36u
#define RIDER_BOOSTING 0x3Du
#define RIDER_TOUCH OBJ_ANIM_FLAGS
#define RIDER_UPHILL_FLAG 0x04u
#define FACE_RIGHT 0x40u
#define VEHICLE_GROUP (WRAM_VEHICLE_ACTIVE + OBJ_GROUP)
#define VEHICLE_BOOSTING (WRAM_VEHICLE_ACTIVE + 0x3Du)

static void show(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim_short(g);
}

static void change_phase(Game *g, uint8_t phase) {
    set_a8(g, phase);
    object_set_sub_state(g);
}

static bool vehicle_boosting(const Game *g) {
    return (ram8(g, VEHICLE_GROUP) & 0x40u) != 0u;
}

ROUTINE(update_road_rider) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: road_rider_start(g); break;
    case 2u: road_rider_run(g); break;
    default: break;
    }
}

static void enter_from_behind(Game *g) {
    uint16_t offset = 0xFF00u;
    uint16_t speed = 0x0300u;
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        offset = 0x0100u;
        speed = 0xFD00u;
    }
    add_obj16(g, OBJ_X, offset);
    set_obj16(g, OBJ_X_SPEED, speed);
}

static void choose_facing(Game *g) {
    uint8_t facing = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0u : FACE_RIGHT;
    if (!vehicle_boosting(g)) {
        facing ^= FACE_RIGHT;
    }
    set_obj8(g, RIDER_FACING, facing);
    if (!(obj8(g, OBJ_PARAM) & 0x80u)) {
        return;
    }
    set_obj8(g, RIDER_FACING, (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) ? 0u : FACE_RIGHT);
    if (vehicle_boosting(g) && ram8(g, VEHICLE_BOOSTING) != 0u) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(obj16(g, OBJ_X_SPEED) << 1));
    }
}

ROUTINE(road_rider_start) {
    list_same_enemies(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    if (obj16(g, OBJ_TYPE) & 0x8000u) {
        enter_from_behind(g);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_CHASER_START_HITBOX);
    set_obj16(g, OBJ_Y_ACCEL, 0x2000u);
    choose_facing(g);
    collide_terrain(g);
    slope_to_frame(g);
    set_obj8(g, RIDER_SLOPE, (uint8_t)g->a);
    set_obj8(g, RIDER_LAST_SLOPE, (uint8_t)g->a);
    set_obj8(g, RIDER_BOOSTING, 0u);
    set_obj8(g, OBJ_GROUP, 0u);
    show(g, 0u);
    spawn_road_rider_driver(g);
    if (g->z) {
        road_rider_run(g);
    } else {
        remove_and_respawn(g);
    }
}

static void wreck(Game *g) {
    spawn_ride_chaser_debris(g);
    spawn_road_rider_debris(g);
    set_a8(g, 3u);
    drop_random_item(g);
    spawn_explosion(g);
    remove_and_respawn(g);
}

ROUTINE(road_rider_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 35u));
    set_obj8(g, RIDER_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: road_rider_drive(g); break;
    case 2u: road_rider_rise(g); break;
    case 4u: road_rider_fall(g); break;
    case 6u: road_rider_rise(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            wreck(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    collide_terrain(g);
    if (obj8(g, RIDER_TOUCH) & 3u) {
        wreck(g);
        return;
    }
    set_obj8(g, RIDER_LAST_SLOPE, obj8(g, RIDER_SLOPE));
    slope_to_frame(g);
    set_obj8(g, RIDER_SLOPE, (uint8_t)g->a);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, RIDER_FACING)));
    draw_on_screen(g);
}

static void drive_along_slope(Game *g) {
    slope_to_frame(g);
    g->x = (uint8_t)(g->a * 2u);
    g->y = obj8(g, RIDER_BOOSTING);
    set_obj8(g, OBJ_GROUP, (uint8_t)(obj8(g, OBJ_GROUP) & ~RIDER_UPHILL_FLAG));
    switch (g->x) {
    case 0u: ride_chaser_drive_rise_right_steep(g); break;
    case 2u: ride_chaser_drive_rise_left_steep(g); break;
    case 4u: ride_chaser_drive_rise_right_gentle(g); break;
    case 6u: ride_chaser_drive_rise_left_gentle(g); break;
    case 8u: ride_chaser_drive_flat(g); break;
    default: break;
    }
}

ROUTINE(road_rider_drive) {
    spawn_ride_chaser_exhaust(g);
    if (!(obj8(g, RIDER_TOUCH) & 4u)) {
        change_phase(g, 4u);
        return;
    }
    road_rider_chase_player(g);
    road_rider_tilt_to_slope(g);
    ride_chaser_check_ramp(g);
    set_obj8(g, RIDER_BOOSTING, 0u);
    if (vehicle_boosting(g)) {
        set_obj8(g, RIDER_BOOSTING, ram8(g, VEHICLE_BOOSTING));
        spawn_ride_chaser_boost_exhaust(g);
    }
    drive_along_slope(g);
}

static void begin_air(Game *g, uint8_t pose) {
    add_obj8(g, OBJ_STEP, 1);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    show(g, pose);
}

ROUTINE(road_rider_rise) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        begin_air(g, 2u);
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    if (obj8(g, RIDER_TOUCH) & 8u) {
        change_phase(g, 4u);
    } else {
        move_brake_both(g);
        if (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) {
            change_phase(g, 4u);
        }
    }
    step_anim(g);
}

ROUTINE(road_rider_fall) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        begin_air(g, 0u);
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    if (obj8(g, RIDER_TOUCH) & 4u) {
        change_phase(g, 0u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x2000u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    move_brake_both(g);
    if (!((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    step_anim(g);
}

ROUTINE(road_rider_tilt_to_slope) {
    if (obj8(g, RIDER_SLOPE) == obj8(g, RIDER_LAST_SLOPE)) {
        return;
    }
    show(g, obj8(g, RIDER_SLOPE) == 4u ? 0u : 2u);
}

ROUTINE(spawn_road_rider_driver) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x30u);
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        g->y = 0u;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(road_rider_chase_player) {
    uint8_t wanted = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? FACE_RIGHT : 0u;
    g->x = wanted;
    if (wanted == obj8(g, RIDER_FACING)) {
        return;
    }
    if ((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0400u) < 0x0800u) {
        return;
    }
    add_obj16(g, OBJ_X_SPEED, (obj8(g, RIDER_FACING) & 0x40u) ? -0x60 : 0x60);
}

ROUTINE(spawn_road_rider_debris) {
    for (int i = 2; i >= 0; i--) {
        uint16_t piece;
        g->y = (uint16_t)i;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)((i + 0x77) | 0x80));
        set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF0u);
        copy_position(g);
        g->y = (uint16_t)(i - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
