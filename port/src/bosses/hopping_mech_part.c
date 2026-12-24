#include "hopping_mech_common.h"

#define BLINKING 0x37u
#define DEBRIS_COUNT 0x35u
#define DEBRIS_TIMER 0x36u

static uint8_t history_place(const Game *g, uint8_t lag) {
    return (uint8_t)((ram8(g, MECH_HISTORY_HEAD) - lag) & 0x0Fu);
}

static void follow_history(Game *g, uint8_t lag) {
    g->x = history_place(g, lag);
    set_obj16(g, OBJ_X, ram16(g, MECH_HISTORY_X + g->x));
    set_obj16(g, OBJ_Y, ram16(g, MECH_HISTORY_Y + g->x));
}

static void take_parent_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(parent8(g, OBJ_ATTR) | 0x01u));
}

static void touch_hurts(Game *g, bool can_be_shot) {
    uint8_t flags = parent8(g, MECH_FLAGS);
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
    set_a8(g, flags);
    if (flags == 0u) {
        hurt_player_on_touch(g);
        if (can_be_shot) {
            take_shot_hits(g);
        }
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

static void start_part(Game *g, uint8_t animation) {
    set_obj8(g, BLINKING, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    start_anim(g, animation);
}

static void start_solid_part(Game *g, uint32_t hitbox, uint8_t animation) {
    init_object(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    start_part(g, animation);
}

static void follow_pose_request(Game *g, uint32_t field) {
    uint8_t pose = parent8(g, MECH_POSE);
    if (pose != parent8(g, MECH_LAST_POSE)) {
        set_obj8(g, field, pose);
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

static void take_pose(Game *g, uint8_t animation, uint32_t field) {
    start_anim(g, animation);
    set_obj8(g, field, 0u);
}

ROUTINE(update_hopping_mech_part) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0x0u: mech_part_0(g); break;
    case 0x2u: mech_part_2(g); break;
    case 0x4u: mech_part_4(g); break;
    case 0x6u: mech_part_6(g); break;
    case 0x8u: mech_part_8(g); break;
    case 0xAu: mech_part_a(g); break;
    case 0xCu: mech_rear_cover(g); break;
    default: break;
    }
}

ROUTINE(mech_part_0) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_0_start(g); break;
    case 2u: mech_part_0_run(g); break;
    case 4u: mech_part_break_off(g); break;
    default: break;
    }
    draw_mech_part(g);
}

ROUTINE(mech_part_0_start) {
    start_solid_part(g, MECH_PART_0_START_HITBOX, 0x19u);
    mech_part_0_run(g);
}

ROUTINE(mech_part_0_run) {
    follow_history(g, 4u);
    take_parent_attr(g);
    touch_hurts(g, true);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: mech_part_0_wait_seen(g); break;
    case 2u: mech_part_0_enter_dust(g); break;
    case 4u: mech_part_0_follow_pose(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_0_wait_seen) {
    if (parent8(g, OBJ_VISIBLE) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, DEBRIS_COUNT, 0u);
        set_obj8(g, DEBRIS_TIMER, 1u);
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

ROUTINE(mech_part_0_enter_dust) {
    bool landed = parent16(g, OBJ_STATE) == 0x0602u;
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
    if (landed) {
        go_sub_state(g, 4u);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x01u) == 0u) {
        spawn_mech_dust(g);
        spawn_mech_debris_timed(g);
    }
}

ROUTINE(mech_part_0_follow_pose) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: mech_part_0_wait_pose(g); break;
    case 0x2u: mech_part_0_pose_stand(g); break;
    case 0x4u: mech_part_0_pose_crouch(g); break;
    case 0x6u: mech_part_0_pose_rise(g); break;
    case 0x8u: mech_part_0_pose_fall(g); break;
    case 0xAu: mech_part_0_pose_land(g); break;
    default: break;
    }
}

ROUTINE(mech_part_0_wait_pose) {
    follow_pose_request(g, OBJ_STEP);
}

ROUTINE(mech_part_0_pose_stand) {
    take_pose(g, 0x19u, OBJ_STEP);
}

ROUTINE(mech_part_0_pose_crouch) {
    take_pose(g, 0x0Au, OBJ_STEP);
}

ROUTINE(mech_part_0_pose_rise) {
    take_pose(g, 0x0Bu, OBJ_STEP);
}

ROUTINE(mech_part_0_pose_fall) {
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(mech_part_0_pose_land) {
    take_pose(g, 0x0Cu, OBJ_STEP);
}

ROUTINE(mech_rear_cover) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_rear_cover_start(g); break;
    case 2u: mech_rear_cover_run(g); break;
    case 4u: mech_rear_cover_remove(g); break;
    default: break;
    }
    draw_mech_part(g);
}

ROUTINE(mech_rear_cover_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, 0x28u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    mech_rear_cover_run(g);
}

ROUTINE(mech_rear_cover_run) {
    copy_parent_place(g);
    take_parent_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    g->y &= 0xFFu;
    switch (g->x) {
    case 0u: mech_rear_cover_wait(g); break;
    case 2u: mech_rear_cover_open(g); break;
    case 4u: mech_rear_cover_remove(g); break;
    default: break;
    }
}

ROUTINE(mech_rear_cover_wait) {
    g->x = obj16(g, MECH_PARENT);
    if (parent8(g, OBJ_VISIBLE) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    if (parent8(g, OBJ_ACTIVE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(mech_rear_cover_open) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(mech_rear_cover_remove) {
    remove_object(g);
}

ROUTINE(mech_part_2) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_2_start(g); break;
    case 2u: mech_part_2_run(g); break;
    case 4u: mech_part_break_off(g); break;
    default: break;
    }
    draw_mech_part(g);
}

ROUTINE(mech_part_2_start) {
    init_object(g);
    start_part(g, 0x1Au);
    mech_part_2_run(g);
}

ROUTINE(mech_part_2_run) {
    follow_history(g, 4u);
    take_parent_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    g->y &= 0xFFu;
    switch (g->x) {
    case 0x0u: mech_part_2_wait_pose(g); break;
    case 0x2u: mech_part_2_pose_stand(g); break;
    case 0x4u: mech_part_2_pose_crouch(g); break;
    case 0x6u: mech_part_2_pose_rise(g); break;
    case 0x8u: mech_part_2_pose_fall(g); break;
    case 0xAu: mech_part_2_pose_land(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_2_wait_pose) {
    follow_pose_request(g, OBJ_SUB_STATE);
}

ROUTINE(mech_part_2_pose_stand) {
    take_pose(g, 0x1Au, OBJ_SUB_STATE);
}

ROUTINE(mech_part_2_pose_crouch) {
    take_pose(g, 0x0Du, OBJ_SUB_STATE);
}

ROUTINE(mech_part_2_pose_rise) {
    take_pose(g, 0x0Eu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_2_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_part_2_pose_land) {
    take_pose(g, 0x0Fu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_4) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_4_start(g); break;
    case 2u: mech_part_4_run(g); break;
    case 4u: mech_part_break_off(g); break;
    default: break;
    }
    draw_mech_part(g);
}

ROUTINE(mech_part_4_start) {
    init_object(g);
    start_part(g, 0x1Bu);
    mech_part_4_run(g);
}

ROUTINE(mech_part_4_run) {
    follow_history(g, 4u);
    take_parent_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    g->y &= 0xFFu;
    switch (g->x) {
    case 0x0u: mech_part_4_wait_pose(g); break;
    case 0x2u: mech_part_4_pose_stand(g); break;
    case 0x4u: mech_part_4_pose_crouch(g); break;
    case 0x6u: mech_part_4_pose_rise(g); break;
    case 0x8u: mech_part_4_pose_fall(g); break;
    case 0xAu: mech_part_4_pose_land(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_4_wait_pose) {
    follow_pose_request(g, OBJ_SUB_STATE);
}

ROUTINE(mech_part_4_pose_stand) {
    take_pose(g, 0x1Bu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_4_pose_crouch) {
    take_pose(g, 0x10u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_4_pose_rise) {
    take_pose(g, 0x11u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_4_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_part_4_pose_land) {
    take_pose(g, 0x12u, OBJ_SUB_STATE);
}

static void hurt_again(Game *g) {
    if (parent8(g, MECH_FLAGS) == 0u) {
        hurt_player_on_touch(g);
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

ROUTINE(mech_part_6) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_6_start(g); break;
    case 2u: mech_part_6_run(g); break;
    case 4u: mech_part_break_off(g); break;
    default: break;
    }
    hurt_again(g);
    draw_mech_part(g);
}

ROUTINE(mech_part_6_start) {
    start_solid_part(g, MECH_PART_6_START_HITBOX, 0x1Cu);
    mech_part_6_run(g);
}

ROUTINE(mech_part_6_run) {
    follow_history(g, 8u);
    take_parent_attr(g);
    touch_hurts(g, false);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: mech_part_6_wait_pose(g); break;
    case 0x2u: mech_part_6_pose_stand(g); break;
    case 0x4u: mech_part_6_pose_crouch(g); break;
    case 0x6u: mech_part_6_pose_rise(g); break;
    case 0x8u: mech_part_6_pose_fall(g); break;
    case 0xAu: mech_part_6_pose_land(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_6_wait_pose) {
    follow_pose_request(g, OBJ_SUB_STATE);
}

ROUTINE(mech_part_6_pose_stand) {
    take_pose(g, 0x1Cu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_6_pose_crouch) {
    take_pose(g, 0x13u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_6_pose_rise) {
    take_pose(g, 0x14u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_6_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_part_6_pose_land) {
    take_pose(g, 0x15u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_8) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_8_start(g); break;
    case 2u: mech_part_8_run(g); break;
    case 4u: mech_part_break_off(g); break;
    default: break;
    }
    hurt_again(g);
    draw_mech_part(g);
}

ROUTINE(mech_part_8_start) {
    start_solid_part(g, MECH_PART_8_START_HITBOX, 0x1Du);
    mech_part_8_run(g);
}

ROUTINE(mech_part_8_run) {
    follow_history(g, 8u);
    take_parent_attr(g);
    touch_hurts(g, false);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: mech_part_8_wait_pose(g); break;
    case 0x2u: mech_part_8_pose_stand(g); break;
    case 0x4u: mech_part_8_pose_crouch(g); break;
    case 0x6u: mech_part_8_pose_rise(g); break;
    case 0x8u: mech_part_8_pose_fall(g); break;
    case 0xAu: mech_part_8_pose_land(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_8_wait_pose) {
    follow_pose_request(g, OBJ_SUB_STATE);
}

ROUTINE(mech_part_8_pose_stand) {
    take_pose(g, 0x1Du, OBJ_SUB_STATE);
}

ROUTINE(mech_part_8_pose_crouch) {
    take_pose(g, 0x16u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_8_pose_rise) {
    take_pose(g, 0x17u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_8_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_part_8_pose_land) {
    take_pose(g, 0x18u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_break_off) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: mech_part_break_start(g); break;
    case 2u: mech_part_break_fall(g); break;
    default: break;
    }
}

ROUTINE(mech_part_break_start) {
    add_obj8(g, BLINKING, 1);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    mech_part_break_fall(g);
}

ROUTINE(mech_part_break_fall) {
    move_fall(g);
    step_anim(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
    }
}

ROUTINE(mech_part_a) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_part_a_start(g); break;
    case 2u: mech_part_a_run(g); break;
    case 4u: mech_part_a_remove(g); break;
    default: break;
    }
    draw_mech_part(g);
}

ROUTINE(mech_part_a_start) {
    start_solid_part(g, MECH_PART_A_START_HITBOX, 0x29u);
    mech_part_a_run(g);
}

ROUTINE(mech_part_a_run) {
    if (parent16(g, OBJ_STATE) == 0x0604u) {
        set_obj16(g, OBJ_STATE, 0x0C02u);
    }
    copy_parent_place(g);
    take_parent_attr(g);
    touch_hurts(g, true);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: mech_part_a_wait_pose(g); break;
    case 0x2u: mech_part_a_pose_stand(g); break;
    case 0x4u: mech_part_a_pose_crouch(g); break;
    case 0x6u: mech_part_a_pose_rise(g); break;
    case 0x8u: mech_part_a_pose_fall(g); break;
    case 0xAu: mech_part_a_land_debris(g); break;
    case 0xCu: mech_part_a_destroyed_dust(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_part_a_wait_pose) {
    follow_pose_request(g, OBJ_SUB_STATE);
}

ROUTINE(mech_part_a_pose_stand) {
    take_pose(g, 0x29u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_a_pose_crouch) {
    take_pose(g, 0x1Eu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_a_pose_rise) {
    take_pose(g, 0x22u, OBJ_SUB_STATE);
}

ROUTINE(mech_part_a_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_part_a_land_debris) {
    spawn_mech_debris(g);
    spawn_mech_debris(g);
    spawn_mech_debris(g);
    g->x = obj16(g, MECH_PARENT);
    bool stomped = parent8(g, OBJ_STEP) == 0x06u;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (stomped) {
        spawn_mech_debris(g);
        spawn_mech_debris(g);
    }
    take_pose(g, 0x1Fu, OBJ_SUB_STATE);
}

ROUTINE(mech_part_a_destroyed_dust) {
    if (parent16(g, OBJ_STATE) != 0x0604u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x01u) == 0u) {
        spawn_mech_dust(g);
    }
}

ROUTINE(mech_part_a_remove) {
    remove_object(g);
}

ROUTINE(spawn_mech_dust) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t dust = g->x;
        add_ram8(g, dust + OBJ_ACTIVE, 1);
        set_ram8(g, dust + OBJ_TYPE, 0x16u);
        set_ram8(g, dust + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, dust + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint8_t chance = (uint8_t)(random8(g) & 0x07u);
        set_ram8(g, dust + OBJ_PARAM, chance);
        uint16_t spread = rom16(g, SPAWN_MECH_DUST_DATA + chance * 2u);
        set_ram16(g, dust + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + spread));
        set_ram16(g, dust + OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00C0u));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_mech_debris_timed) {
    add_obj8(g, DEBRIS_TIMER, -1);
    if (obj8(g, DEBRIS_TIMER) == 0u) {
        g->x = obj8(g, DEBRIS_COUNT);
        uint8_t wait = rom8(g, SPAWN_MECH_DEBRIS_TIMED_DATA + g->x);
        if ((wait & 0x80u) == 0u) {
            set_obj8(g, DEBRIS_TIMER, wait);
            spawn_mech_debris(g);
            return;
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_mech_debris) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t debris = g->x;
        add_ram8(g, debris + OBJ_ACTIVE, 1);
        set_ram8(g, debris + OBJ_TYPE, 0x2Bu);
        uint32_t kind = (uint32_t)(random8(g) & 0x07u) * 8u;
        set_ram16(g, debris + OBJ_X_SPEED, rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_2 + kind));
        set_ram16(g, debris + OBJ_Y_SPEED, rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_3 + kind));
        set_ram16(g, debris + OBJ_X,
                  (uint16_t)(obj16(g, OBJ_X) + rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_4 + kind)));
        set_ram16(g, debris + OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00C0u));
        set_ram16(g, debris + OBJ_SPAWN_FLAG, 0u);
        set_ram8(g, debris + OBJ_ATTR,
                 (uint8_t)(obj8(g, OBJ_ATTR) | rom8(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_5 + kind)));
        uint8_t look = (uint8_t)(random8(g) & 0x07u);
        set_ram8(g, debris + OBJ_PARAM, rom8(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA + look));
        set_ram8(g, debris + OBJ_X_ACCEL, 0u);
        set_ram8(g, debris + OBJ_Y_ACCEL, 0x40u);
        add_obj8(g, DEBRIS_COUNT, 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(draw_mech_part) {
    if (obj8(g, BLINKING) == 0u || (ram8(g, WRAM_FRAME_COUNTER) & 0x01u) == 0u) {
        draw_on_screen(g);
    }
}
