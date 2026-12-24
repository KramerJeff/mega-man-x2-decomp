#include "game.h"

static bool is_within(Game *g, uint16_t margin_x, uint16_t width, uint16_t margin_y, uint16_t height) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + margin_x);
    g->c = g->a >= width;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + margin_y);
        g->c = g->a >= height;
    }
    return !g->c;
}

static void add_to_list(Game *g, uint32_t number, uint32_t list) {
    uint8_t count = ram8(g, WRAM_DRAW_COUNTS + number);
    set_a8(g, count);
    if (count < 0x20u) {
        g->x = (uint8_t)(count * 2u);
        g->a = g->dp;
        set_ram16(g, list + g->x, g->dp);
        set_ram8(g, WRAM_DRAW_COUNTS + number, (uint8_t)(count + 1u));
    }
}

ROUTINE(add_to_list_0) {
    add_to_list(g, 0u, WRAM_DRAW_LIST_0);
}

ROUTINE(add_to_list_1) {
    add_to_list(g, 1u, WRAM_DRAW_LIST_1);
}

ROUTINE(add_to_list_2) {
    add_to_list(g, 2u, WRAM_DRAW_LIST_2);
}

ROUTINE(add_to_list_3) {
    add_to_list(g, 3u, WRAM_DRAW_LIST_3);
}

ROUTINE(add_to_list_4) {
    add_to_list(g, 4u, WRAM_DRAW_LIST_4);
}

ROUTINE(add_to_list_5) {
    add_to_list(g, 5u, WRAM_DRAW_LIST_5);
}

ROUTINE(add_to_draw_list) {
    set_obj8(g, OBJ_VISIBLE, 0x81u);
    g->x = obj8(g, OBJ_LAYER);
    g->y &= 0xFFu;
    if (g->x >= 0x80u) {
        g->x = 0x0Au;
    }
    switch (g->x) {
    case 0x00u: add_to_list_1(g); break;
    case 0x02u: add_to_list_2(g); break;
    case 0x04u: add_to_list_3(g); break;
    case 0x06u: add_to_list_4(g); break;
    case 0x08u: add_to_list_5(g); break;
    case 0x0Au: add_to_list_0(g); break;
    default: break;
    }
}

ROUTINE(check_far_off_screen) {
    is_within(g, 0x40u, 0x180u, 0x40u, 0x160u);
}

ROUTINE(draw_near_screen) {
    if (is_within(g, 0x60u, 0x1C0u, 0x50u, 0x180u)) {
        add_to_draw_list(g);
    } else {
        set_obj8(g, OBJ_VISIBLE, 0u);
    }
}

ROUTINE(draw_on_screen) {
    if (is_within(g, 0x20u, 0x140u, 0x10u, 0x100u)) {
        add_to_draw_list(g);
    } else {
        set_obj8(g, OBJ_VISIBLE, 0u);
    }
}

static void add_to_speed(Game *g, uint32_t speed, uint32_t accel) {
    set_obj16(g, speed, (uint16_t)(obj16(g, speed) + obj8(g, accel)));
}

static void take_from_speed(Game *g, uint32_t speed, uint32_t accel) {
    set_obj16(g, speed, (uint16_t)(obj16(g, speed) - obj8(g, accel)));
}

static uint32_t position(const Game *g, uint32_t fraction) {
    return obj8(g, fraction) | ((uint32_t)obj16(g, fraction + 1u) << 8);
}

static void set_position(Game *g, uint32_t fraction, uint32_t value) {
    set_obj8(g, fraction, (uint8_t)value);
    set_obj16(g, fraction + 1u, (uint16_t)(value >> 8));
}

static uint32_t signed_speed(const Game *g, uint32_t speed) {
    return (uint32_t)(int32_t)(int16_t)obj16(g, speed);
}

ROUTINE(move_object_x) {
    uint32_t before = position(g, OBJ_X_SUB);
    uint32_t speed = signed_speed(g, OBJ_X_SPEED) & 0xFFFFFFu;
    set_position(g, OBJ_X_SUB, before + speed);
    g->a = (uint16_t)(((before + speed) & 0xFF00u) | obj8(g, OBJ_X + 1u));
}

ROUTINE(move_object_y) {
    uint32_t before = position(g, OBJ_Y_SUB);
    uint32_t speed = signed_speed(g, OBJ_Y_SPEED) & 0xFFFFFFu;
    set_position(g, OBJ_Y_SUB, before - speed);
    g->a = (uint16_t)(((before - speed) & 0xFF00u) | obj8(g, OBJ_Y + 1u));
}

ROUTINE(move_object) {
    move_object_x(g);
    move_object_y(g);
    set_ram8(g, 0u, (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) ? 0xFFu : 0u);
}

ROUTINE(move_brake_both) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    take_from_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_brake_y_speed_x) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    add_to_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_speed_y_brake_x) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    take_from_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_speed_both) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    add_to_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_fall) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    move_object(g);
}

ROUTINE(move_rise) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    move_object(g);
}
