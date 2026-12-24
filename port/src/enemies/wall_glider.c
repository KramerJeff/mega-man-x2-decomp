#include "helpers.h"

#define GLIDER_ATTR 0x33u
#define GLIDER_HOP_Y 0x34u
#define GLIDER_WILL_SHOOT 0x36u
#define GLIDER_TIMER 0x37u
#define GLIDER_AIM 0x38u
#define GLIDER_SHOT 0x39u
#define GLIDER_FLAME 0x3Bu
#define BODY_BOXES 0xC805u
#define FLAME_BOXES 0xC84Bu
#define TOO_LOW 0x04F0u

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void turn_around(Game *g) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
}

static void begin_hop(Game *g) {
    set_obj8(g, GLIDER_WILL_SHOOT, 0u);
    if ((random8(g) & 0x0Fu) < 4u) {
        add_obj8(g, GLIDER_WILL_SHOOT, 1);
    }
    set_phase(g, 2u);
    anim(g, 8u);
}

static bool animation_over(Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

ROUTINE(update_wall_glider) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: wall_glider_start(g); break;
    case 2u: wall_glider_run(g); break;
    case 4u: wall_glider_destroyed(g); break;
    case 6u: wall_glider_left_behind(g); break;
    default: break;
    }
}

ROUTINE(wall_glider_start) {
    uint8_t attr;
    init_object(g);
    attr = (uint8_t)((obj8(g, OBJ_ATTR) & 0xBFu) | obj8(g, OBJ_PARAM));
    set_obj8(g, GLIDER_ATTR, attr);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_phase(g, 0u);
}

ROUTINE(wall_glider_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    wall_glider_check_too_low(g);
    if (g->c) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, GLIDER_ATTR));
    wall_glider_set_body_box(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: wall_glider_begin_glide(g); break;
    case 2u: wall_glider_glide(g); break;
    case 4u: wall_glider_hop(g); break;
    case 6u: wall_glider_shoot(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            set_a8(g, 3u);
            drop_random_item(g);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    wall_glider_set_flame_box(g);
    draw_on_screen(g);
}

ROUTINE(wall_glider_begin_glide) {
    wall_glider_set_glide_speed(g);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
    begin_hop(g);
}

ROUTINE(wall_glider_glide) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wall_glider_glide_look_ahead(g); break;
    case 2u: wall_glider_glide_to_wall(g); break;
    case 4u: wall_glider_cling(g); break;
    case 6u: wall_glider_push_off(g); break;
    default: break;
    }
}

ROUTINE(wall_glider_glide_look_ahead) {
    wall_glider_move(g);
    set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x20u : 0xE0u);
    set_obj8(g, OBJ_PROBE_Y, 0x18u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0x3Bu) {
        g->x = obj8(g, GLIDER_WILL_SHOOT);
        anim(g, g->x == 0u ? 9u : 0x0Au);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(wall_glider_glide_to_wall) {
    uint8_t touch;
    wall_glider_move(g);
    collide_terrain(g);
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 4u) {
        set_phase(g, 4u);
        return;
    }
    if (touch & 3u) {
        g->x = obj8(g, GLIDER_WILL_SHOOT);
        anim(g, g->x == 0u ? 0u : 1u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(wall_glider_cling) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        return;
    }
    if (obj8(g, GLIDER_WILL_SHOOT) != 0u) {
        anim(g, 2u);
        set_obj8(g, GLIDER_TIMER, 0x1Eu);
        set_phase(g, 6u);
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    wall_glider_set_glide_speed(g);
}

ROUTINE(wall_glider_push_off) {
    wall_glider_move(g);
    if (!animation_over(g)) {
        return;
    }
    turn_around(g);
    begin_hop(g);
}

ROUTINE(wall_glider_hop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wall_glider_hop_begin(g); break;
    case 2u: wall_glider_hop_wait(g); break;
    case 4u: wall_glider_hop_fly(g); break;
    case 6u: wall_glider_hop_land(g); break;
    default: break;
    }
}

ROUTINE(wall_glider_hop_begin) {
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & 0x40u) ? 0xFE00u : 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0x0380u);
    set_obj16(g, GLIDER_HOP_Y, obj16(g, OBJ_Y));
    g->x = obj8(g, OBJ_Y);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    anim(g, 6u);
    set_obj8(g, GLIDER_TIMER, 0x1Eu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(wall_glider_hop_wait) {
    step_anim(g);
    add_obj8(g, GLIDER_TIMER, -1);
    if (obj8(g, GLIDER_TIMER) == 0u) {
        anim(g, 0x0Bu);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

static void land(Game *g) {
    anim(g, 7u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(wall_glider_hop_fly) {
    uint8_t touch;
    step_anim(g);
    move_brake_both(g);
    collide_terrain(g);
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 3u) {
        turn_around(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
            land(g);
        } else {
            set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
        }
        return;
    }
    if (touch & 4u) {
        land(g);
        return;
    }
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) && obj16(g, OBJ_Y) >= obj16(g, GLIDER_HOP_Y)) {
        set_phase(g, 0u);
    }
}

ROUTINE(wall_glider_hop_land) {
    step_anim(g);
    if (animation_over(g)) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(wall_glider_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wall_glider_shoot_aim(g); break;
    case 2u: wall_glider_shoot_fire(g); break;
    case 4u: wall_glider_shoot_recover(g); break;
    case 6u: wall_glider_shoot_end(g); break;
    default: break;
    }
}

static uint8_t aim_from_table(Game *g, uint8_t direction) {
    g->x = direction;
    return rom8(g, WALL_GLIDER_SHOOT_AIM_DATA + direction);
}

static uint8_t pick_aim(Game *g) {
    uint8_t direction;
    direction_to_player(g);
    direction = (uint8_t)g->a;
    if (!(obj8(g, OBJ_ATTR) & 0x40u)) {
        if (direction & 0x10u) {
            direction = (uint8_t)(((direction & 0x0Fu) ^ 0x0Fu) + 1u);
        }
        return aim_from_table(g, direction);
    }
    if (direction == 0u) {
        return 0x1Eu;
    }
    if (direction == 0x10u) {
        return 0x16u;
    }
    if (!(direction & 0x10u)) {
        direction = (uint8_t)(((direction ^ 0x0Fu) + 1u) | 0x10u);
    }
    return aim_from_table(g, direction);
}

ROUTINE(wall_glider_shoot_aim) {
    add_obj8(g, GLIDER_TIMER, -1);
    if (obj8(g, GLIDER_TIMER) == 0u) {
        anim(g, 3u);
        set_obj8(g, GLIDER_AIM, pick_aim(g));
        set_obj8(g, GLIDER_SHOT, 0u);
        set_obj8(g, GLIDER_SHOT + 1u, 0u);
        set_obj8(g, OBJ_STEP, 2u);
    }
    step_anim(g);
}

static void fire_shot(Game *g) {
    uint16_t shot = g->x;
    uint8_t index = obj8(g, GLIDER_SHOT);
    uint8_t attr;
    uint16_t offset;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x0Eu);
    set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, shot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        index = (uint8_t)-index;
    }
    set_ram8(g, shot + OBJ_PARAM, (uint8_t)(index + obj8(g, GLIDER_AIM) + (g->c ? 1u : 0u)));
    attr = obj8(g, OBJ_ATTR) ^ 0x40u;
    set_ram8(g, shot + OBJ_ATTR, attr);
    g->y = obj8(g, GLIDER_SHOT);
    offset = rom16(g, WALL_GLIDER_SHOOT_FIRE_DATA + g->y);
    if (!(attr & 0x40u)) {
        offset = (uint16_t)-offset;
    }
    set_ram16(g, shot + OBJ_X, (uint16_t)(offset + obj16(g, OBJ_X)));
    set_ram16(g, shot + OBJ_Y,
              (uint16_t)(rom16(g, WALL_GLIDER_SHOOT_FIRE_DATA_2 + g->y) + obj16(g, OBJ_Y)));
}

ROUTINE(wall_glider_shoot_fire) {
    step_anim(g);
    if (animation_over(g)) {
        anim(g, 4u);
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 1u)) {
        return;
    }
    play_sound_here(g, 0x39u);
    find_enemy_shot_slot(g);
    if (g->z) {
        fire_shot(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    add_obj8(g, GLIDER_SHOT, 2);
}

ROUTINE(wall_glider_shoot_recover) {
    step_anim(g);
    if (animation_over(g)) {
        anim(g, 2u);
        set_obj8(g, GLIDER_TIMER, 0x0Fu);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(wall_glider_shoot_end) {
    add_obj8(g, GLIDER_TIMER, -1);
    if (obj8(g, GLIDER_TIMER) != 0u) {
        step_anim(g);
        return;
    }
    wall_glider_set_glide_speed(g);
    turn_around(g);
    begin_hop(g);
}

ROUTINE(wall_glider_destroyed) {
    remove_object(g);
}

ROUTINE(wall_glider_left_behind) {
    remove_and_respawn(g);
}

ROUTINE(wall_glider_move) {
    uint8_t attr;
    step_anim(g);
    attr = obj8(g, OBJ_ATTR);
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 6u) {
        attr ^= 0x40u;
    }
    if (attr & 0x40u) {
        move_speed_both(g);
    } else {
        move_speed_y_brake_x(g);
    }
}

ROUTINE(wall_glider_set_glide_speed) {
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & 0x40u) ? 0xFF80u : 0x0080u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    g->x = 0u;
    set_obj8(g, OBJ_X_ACCEL, 0x10u);
    set_obj8(g, OBJ_Y_ACCEL, 0x08u);
}

ROUTINE_RETURNS(wall_glider_set_body_box, OUT_A8) {
    uint8_t box;
    set_obj8(g, GLIDER_FLAME, 0u);
    g->x = obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu;
    box = rom8(g, WALL_GLIDER_SET_BODY_BOX_DATA + g->x) & 0x0Fu;
    set_ram8(g, 0x0000u, box);
    g->a = (uint16_t)((uint8_t)(box * 10u) + BODY_BOXES);
    set_obj16(g, OBJ_HITBOX, g->a);
}

ROUTINE(wall_glider_set_flame_box) {
    uint8_t box;
    set_obj8(g, GLIDER_FLAME, 1u);
    g->x = obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu;
    box = rom8(g, WALL_GLIDER_SET_BODY_BOX_DATA + g->x) >> 4;
    set_ram8(g, 0x0000u, box);
    g->a = (uint16_t)((uint8_t)(box * 5u) + FLAME_BOXES);
    set_obj16(g, OBJ_HITBOX, g->a);
}

ROUTINE_RETURNS(wall_glider_check_too_low, OUT_CARRY) {
    g->c = obj16(g, OBJ_Y) >= TOO_LOW;
}
