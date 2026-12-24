#include "common.h"

#define OBJ_LIFE OBJ_GROUP
#define OBJ_FALLING OBJ_PARAM
#define OBJ_TURN_TIMER OBJ_X_ACCEL
#define OBJ_TURN OBJ_Y_ACCEL
#define CIRCLING 0x80u
#define TURNS_END 0x30u
#define SCRATCH_RISE 0x0000u

ROUTINE(speed_burner_effect_next_turn) {
    add_obj8(g, OBJ_TURN_TIMER, -1);
    if (obj8(g, OBJ_TURN_TIMER) != 0u) {
        return;
    }
    g->x = obj8(g, OBJ_TURN);
    set_obj8(g, OBJ_TURN_TIMER, rom8(g, SPEED_BURNER_EFFECT_NEXT_TURN_X_ACCEL + g->x));
    set_obj8(g, OBJ_LAYER, rom8(g, SPEED_BURNER_EFFECT_NEXT_TURN_LAYER + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SPEED_BURNER_EFFECT_NEXT_TURN_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SPEED_BURNER_EFFECT_NEXT_TURN_Y_SPEED + g->x));
    uint8_t next = (uint8_t)(g->x + 6u);
    set_obj8(g, OBJ_TURN, next < TURNS_END ? next : 0u);
}

ROUTINE(speed_burner_effect_follow_shot) {
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, owner + OBJ_X) - ram16(g, owner + OBJ_LAST_X) + obj16(g, OBJ_X)));
    g->x = owner & 0xFFu;
}

ROUTINE(spawn_speed_burner_effect_puff) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x31u);
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        set_ram8(g, g->x + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x04u));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

static void start_ember(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_obj8(g, OBJ_TILE_BASE, 0x0Au);
    set_obj8(g, OBJ_LAYER, 4u);
    uint16_t speed = random8(g);
    set_obj16(g, OBJ_X_SPEED, faces_right(g) ? (uint16_t)(0u - speed) : speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, (uint16_t)((random8(g) & 0x07u) + 0x04u));
    set_ram16(g, SCRATCH_RISE, random8(g) & 0x1Fu);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFF0u + ram16(g, SCRATCH_RISE)));
    set_obj8(g, OBJ_FALLING, random8(g) & 0x01u);
    set_obj8(g, OBJ_LIFE, 0x20u);
    set_obj8(g, OBJ_SPRITE_SET, 0x25u);
    start_anim(g, (uint8_t)((random8(g) & 0x01u) + 0x03u));
}

static void update_ember(Game *g) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        start_ember(g);
    }
    add_obj8(g, OBJ_LIFE, -1);
    if (obj8(g, OBJ_LIFE) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        remove_object(g);
        return;
    }
    if (obj8(g, OBJ_FALLING) != 0u) {
        move_speed_y_brake_x(g);
    } else {
        move_brake_both(g);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
}

static void start_circling(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    set_obj8(g, OBJ_TURN, rom8(g, UPDATE_SPEED_BURNER_EFFECT_Y_ACCEL + g->x));
    set_obj8(g, OBJ_TURN_TIMER, 1u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    add_obj16(g, OBJ_Y, (obj8(g, OBJ_PARAM) & 1u) != 0u ? -3 : 3);
    set_obj8(g, OBJ_SPRITE_SET, 0x25u);
    start_anim(g, 0x06u);
}

static void update_circling(Game *g) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        start_circling(g);
    }
    g->x = obj16(g, OBJ_SPAWN_FLAG);
    uint8_t owner_alive = ram8(g, g->x);
    g->x &= 0xFFu;
    if (owner_alive == 0u || obj8(g, OBJ_VISIBLE) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        remove_object(g);
        return;
    }
    speed_burner_effect_next_turn(g);
    move_object(g);
    speed_burner_effect_follow_shot(g);
    spawn_speed_burner_effect_puff(g);
    draw_on_screen(g);
}

ROUTINE(update_speed_burner_effect) {
    if (obj8(g, OBJ_PARAM) >= CIRCLING) {
        update_circling(g);
    } else {
        update_ember(g);
    }
}
