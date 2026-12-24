#include "helpers.h"

#define DRONE_HEADING 0x33u
#define DRONE_TARGET_X 0x34u
#define DRONE_TARGET_Y 0x36u
#define DRONE_PALETTE 0x38u
#define DRONE_COURSE_STEP 0x39u
#define DRONE_TIMER 0x39u
#define DRONE_COURSE_TIMER 0x3Au
#define SHOT_HEADING 0x38u
#define MIRRORED 0x40u
#define MULTIPLY_A 0x4202u
#define MULTIPLY_B 0x4203u
#define PRODUCT_HIGH 0x4217u
#define CX4_X 0x7F80u
#define CX4_X_HIGH 0x7F82u
#define CX4_Y 0x7F83u
#define CX4_Y_HIGH 0x7F85u
#define CX4_SPEED 0x7F86u
#define CX4_X_SPEED 0x7F89u
#define CX4_Y_SPEED 0x7F8Cu

static void next_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void run_cx4(Game *g, uint8_t command) {
    set_a8(g, 2u);
    g->y = command;
    cx4_run(g);
}

static void clear_cx4_high_bytes(Game *g) {
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
}

ROUTINE(update_circling_drone) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: circling_drone_start(g); break;
    case 2u: circling_drone_run(g); break;
    case 4u: circling_drone_shut_down(g); break;
    default: break;
    }
}

ROUTINE(circling_drone_start) {
    init_object(g);
    set_obj8(g, DRONE_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CIRCLING_DRONE_START_HITBOX);
    set_obj16(g, DRONE_HEADING, 0x0004u);
    circling_drone_run(g);
}

ROUTINE(circling_drone_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, DRONE_PALETTE)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: circling_drone_launch(g); break;
    case 2u: circling_drone_attack(g); break;
    default: break;
    }
    if (ram8(g, WRAM_SCENE_VARS) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    draw_on_screen(g);
}

ROUTINE(circling_drone_launch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: circling_drone_launch_start(g); break;
    case 2u: circling_drone_launch_turn(g); break;
    default: break;
    }
}

ROUTINE(circling_drone_launch_start) {
    next_step(g, 2u);
    set_obj16(g, OBJ_X, 0x0BB0u);
    set_obj16(g, OBJ_Y, 0x038Cu);
    circling_drone_set_facing(g);
    circling_drone_set_speed(g);
    set_obj8(g, DRONE_COURSE_STEP, 0u);
    set_obj8(g, DRONE_COURSE_TIMER, 0u);
    add_obj8(g, DRONE_COURSE_TIMER, 1);
    circling_drone_launch_turn(g);
}

ROUTINE(circling_drone_launch_turn) {
    uint8_t wait;
    add_obj8(g, DRONE_COURSE_TIMER, -1);
    if (obj8(g, DRONE_COURSE_TIMER) == 0u) {
        g->x = obj8(g, DRONE_COURSE_STEP);
        wait = rom8(g, CIRCLING_DRONE_LAUNCH_TURN_DATA + g->x);
        if (wait & 0x80u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        set_obj8(g, DRONE_COURSE_TIMER, wait);
        add_obj8(g, DRONE_COURSE_STEP, 1);
        set_obj8(g, DRONE_HEADING, (uint8_t)(obj8(g, DRONE_HEADING) - 1u) & 0x1Fu);
    }
    move_object(g);
    circling_drone_set_facing(g);
    circling_drone_set_speed(g);
    step_anim(g);
}

ROUTINE(circling_drone_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: circling_drone_attack_start(g); break;
    case 2u: circling_drone_fly(g); break;
    case 4u: circling_drone_pick_target(g); break;
    default: break;
    }
}

ROUTINE(circling_drone_attack_start) {
    next_step(g, 4u);
    set_obj8(g, DRONE_TIMER, 0u);
    set_obj8(g, DRONE_COURSE_TIMER, 0u);
    add_obj8(g, DRONE_TIMER, 1);
    circling_drone_fly(g);
}

static void leave_exhaust(Game *g) {
    uint8_t heading;
    set_ram8(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0u);
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    spawn_drone_exhaust(g);
    heading = obj8(g, DRONE_HEADING) & 0xFEu;
    g->y = heading;
    set_ram8(g, (uint16_t)(g->x + OBJ_X_SPEED), rom8(g, CIRCLING_DRONE_FLY_DATA + heading));
    g->x &= 0xFFu;
}

ROUTINE(circling_drone_fly) {
    move_object(g);
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        leave_exhaust(g);
    }
    add_obj16(g, DRONE_TIMER, -1);
    if (obj16(g, DRONE_TIMER) == 0u) {
        circling_drone_fire(g);
        set_obj8(g, DRONE_TIMER, 0x30u);
        next_step(g, 4u);
    }
    step_anim(g);
}

static uint16_t random_point(Game *g, uint8_t range, uint32_t camera) {
    uint16_t edge;
    unsigned carry;
    random(g);
    reg_write8(g, MULTIPLY_A, (uint8_t)g->a);
    reg_write8(g, MULTIPLY_B, range);
    edge = (uint16_t)(ram16(g, camera) + 0x10u);
    carry = (unsigned)ram16(g, camera) + 0x10u > 0xFFFFu ? 1u : 0u;
    set_ram16(g, 0x0000u, edge);
    return (uint16_t)((reg_read16(g, PRODUCT_HIGH) & 0xFFu) + edge + carry);
}

ROUTINE(circling_drone_pick_target) {
    uint16_t time;
    add_obj8(g, DRONE_TIMER, -1);
    if (obj8(g, DRONE_TIMER) == 0u) {
        set_obj16(g, DRONE_TARGET_X, random_point(g, 0xA0u, WRAM_CAMERA_X));
        set_obj16(g, DRONE_TARGET_Y, random_point(g, 0x60u, WRAM_CAMERA_Y));
        circling_drone_face_player(g);
        circling_drone_set_facing(g);
        circling_drone_aim_at_target(g);
        reg_write16(g, CX4_X, (uint16_t)(obj16(g, DRONE_TARGET_X) - obj16(g, OBJ_X)));
        reg_write16(g, CX4_Y, (uint16_t)(obj16(g, DRONE_TARGET_Y) - obj16(g, OBJ_Y)));
        clear_cx4_high_bytes(g);
        run_cx4(g, 0x15u);
        time = (uint16_t)(reg_read16(g, CX4_X) >> 2);
        set_obj16(g, DRONE_TIMER, time);
        if (time == 0u) {
            set_obj16(g, DRONE_TIMER, 0x0010u);
        }
        next_step(g, 2u);
    }
    step_anim(g);
}

ROUTINE(circling_drone_shut_down) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: circling_drone_shut_down_start(g); break;
    case 2u: circling_drone_shut_down_wait(g); break;
    case 4u: circling_drone_fall(g); break;
    default: break;
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        draw_on_screen(g);
    }
}

ROUTINE(circling_drone_shut_down_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    circling_drone_shut_down_wait(g);
}

ROUTINE(circling_drone_shut_down_wait) {
    if (ram8(g, WRAM_SCENE_VARS) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(circling_drone_fall) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        spawn_explosion(g);
        remove_object(g);
    }
}

static uint16_t sign_extended(Game *g, uint32_t scratch, uint8_t value) {
    set_ram8(g, scratch, value);
    set_ram8(g, scratch + 1u, (value & 0x80u) ? 0xFFu : 0u);
    return ram16(g, scratch);
}

ROUTINE(circling_drone_fire) {
    uint16_t shot;
    uint8_t heading;
    uint16_t offset_x;
    uint16_t offset_y;
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x24u);
    set_ram8(g, shot + OBJ_PARAM, 0u);
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    heading = obj8(g, DRONE_HEADING) & 0x1Eu;
    g->y = heading;
    offset_x = sign_extended(g, 0x0002u, rom8(g, CIRCLING_DRONE_FIRE_DATA + heading));
    offset_y = sign_extended(g, 0x0004u, rom8(g, CIRCLING_DRONE_FIRE_DATA_2 + heading));
    set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + offset_x));
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + offset_y));
    set_ram8(g, shot + SHOT_HEADING, obj8(g, DRONE_HEADING));
}

ROUTINE(spawn_drone_exhaust) {
    uint16_t puff;
    uint16_t offset;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    puff = g->x;
    add_ram8(g, puff + OBJ_ACTIVE, 1);
    set_ram8(g, puff + OBJ_TYPE, 0x3Au);
    set_ram8(g, puff + OBJ_PARAM, ram8(g, 0x0000u));
    set_ram8(g, puff + OBJ_ATTR, ram8(g, 0x0006u));
    offset = ram16(g, 0x0002u);
    if (obj16(g, OBJ_GROUP) & 0x4000u) {
        offset = (uint16_t)-offset;
    }
    set_ram16(g, puff + OBJ_X, (uint16_t)(offset + obj16(g, OBJ_X)));
    set_ram16(g, puff + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u)));
}

ROUTINE(circling_drone_set_facing) {
    uint8_t heading = obj8(g, DRONE_HEADING) & 0xFEu;
    set_ram8(g, 0x0000u, heading);
    g->x = heading;
    start_anim(g, rom8(g, CIRCLING_DRONE_FLY_DATA + heading));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRRORED));
    g->x = ram8(g, 0x0000u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | rom8(g, CIRCLING_DRONE_SET_FACING_DATA + g->x)));
}

ROUTINE(circling_drone_face_player) {
    reg_write16(g, CX4_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, DRONE_TARGET_X)));
    reg_write16(g, CX4_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, DRONE_TARGET_Y)));
    clear_cx4_high_bytes(g);
    run_cx4(g, 0x1Fu);
    set_obj8(g, DRONE_HEADING, (uint8_t)(reg_read16(g, CX4_SPEED) >> 4));
}

ROUTINE(circling_drone_set_speed) {
    reg_write16(g, CX4_X, (uint16_t)(obj8(g, DRONE_HEADING) << 4));
    reg_write16(g, CX4_Y, 0x0400u);
    clear_cx4_high_bytes(g);
    run_cx4(g, 0x10u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)-reg_read16(g, CX4_X_SPEED));
}

ROUTINE(circling_drone_aim_at_target) {
    reg_write16(g, CX4_SPEED, 0x0400u);
    reg_write16(g, CX4_X, (uint16_t)(obj16(g, DRONE_TARGET_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(obj16(g, OBJ_Y) - obj16(g, DRONE_TARGET_Y)));
    run_cx4(g, 0x0Du);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, reg_read16(g, CX4_Y_SPEED));
}
