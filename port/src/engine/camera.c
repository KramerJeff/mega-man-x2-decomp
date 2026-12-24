#include "helpers.h"

#define CAMERA_PAGE 0x1E58u
#define CAMERA_DRAWN (CAMERA_PAGE + OBJ_ACTIVE)
#define CAMERA_STATE (CAMERA_PAGE + OBJ_STATE)
#define CAMERA_BOUND_STEP (CAMERA_PAGE + 0x0Au)
#define CAMERA_TOP_SPEED (CAMERA_PAGE + 0x0Cu)
#define CAMERA_BACK_SPEED (CAMERA_PAGE + 0x1Au)
#define SHAKE_X 0x01u
#define SHAKE_Y 0x02u
#define SHAKE_TIME 0x31u
#define SHAKE_PERIOD 0x36u
#define SHAKE_COUNT 0x38u
#define SHAKE_SIZE 0x3Au
#define SHAKE_SIDE 0x3Cu
#define NEAR_EDGE 4u

#define BACK_PAGE 0x1E98u
#define BACK_DRAWN (BACK_PAGE + OBJ_ACTIVE)
#define BACK_STATE WRAM_BACK_LAYER_STATE
#define BACK_STEP (BACK_PAGE + OBJ_SUB_STATE)
#define BACK_NEXT_STATE (BACK_PAGE + OBJ_STEP)
#define BACK_OFFSET_X (BACK_PAGE + 0x0Au)
#define BACK_OFFSET_Y (BACK_PAGE + 0x0Cu)
#define BACK_REDRAW_X (BACK_PAGE + 0x0Eu)
#define BACK_REDRAW_Y (BACK_PAGE + 0x10u)
#define BACK_KEEP_LAST (BACK_PAGE + 0x12u)
#define BACK_PROGRESS (BACK_PAGE + 0x1Cu)
#define BACK_TOP_SPEED 0x10u
#define BACK_JUMP 0x108u
#define SCREEN_SIZE 0x100u

#define DRAW_X 0x0000u
#define DRAW_Y 0x0002u

enum {
    BACK_START = 0x00,
    BACK_HALF_SPEED = 0x02,
    BACK_LOCKED = 0x04,
    BACK_SCROLL_IN = 0x06,
    BACK_REDRAW = 0x08,
    BACK_FREE = 0x0A,
    BACK_IDLE = 0x0C,
    BACK_HALF_X = 0x0E,
    BACK_HALF_Y = 0x10
};

static bool is_less(uint16_t a, uint16_t b) {
    return (uint16_t)(a - b) >= 0x8000u;
}

ROUTINE(update_camera) {
    uint16_t page = g->dp;
    g->dp = CAMERA_PAGE;
    switch (ram8(g, CAMERA_STATE)) {
    case 0u: camera_start(g); break;
    case 2u: camera_follow(g); break;
    case 4u: camera_hold(g); break;
    default: break;
    }
    if ((ram8(g, WRAM_CAMERA_SHAKE) & SHAKE_X) != 0u) {
        shake_camera_x(g);
    }
    if ((ram8(g, WRAM_CAMERA_SHAKE) & SHAKE_Y) != 0u) {
        shake_camera_y(g);
    }
    ease_camera_bounds(g);
    if (ram8(g, CAMERA_DRAWN) != 0u) {
        draw_front_edges(g);
    }
    set_ram16(g, WRAM_BG1_X, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, WRAM_BG1_Y, ram16(g, WRAM_CAMERA_Y));
    g->dp = page;
}

static void keep_last_camera(Game *g) {
    set_ram16(g, WRAM_CAMERA_LAST_X, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, WRAM_CAMERA_LAST_Y, ram16(g, WRAM_CAMERA_Y));
}

ROUTINE(camera_start) {
    keep_last_camera(g);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_MIN_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_MAX_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_MIN_Y));
    set_ram16(g, CAMERA_BOUND_STEP, 2u);
    set_ram16(g, CAMERA_TOP_SPEED, 8u);
    set_ram8(g, CAMERA_STATE, 2u);
}

ROUTINE(camera_hold) {
    (void)g;
}

ROUTINE(camera_follow) {
    keep_last_camera(g);
    set_ram16(g, CAMERA_BACK_SPEED, (uint16_t)-ram16(g, CAMERA_TOP_SPEED));
    camera_track_y(g);
    camera_track_x(g);
    camera_limit_x_speed(g);
    camera_limit_y_speed(g);
    camera_keep_in_bounds(g);
}

static void limit_camera_speed(Game *g, uint32_t place, uint32_t last) {
    uint16_t before = ram16(g, last);
    uint16_t moved = (uint16_t)(ram16(g, place) - before);
    uint16_t top = ram16(g, CAMERA_TOP_SPEED);
    uint16_t back = ram16(g, CAMERA_BACK_SPEED);
    if (moved < 0x8000u) {
        moved = is_less(moved, top) ? moved : top;
    } else {
        moved = is_less(moved, back) ? back : moved;
    }
    set_ram16(g, place, (uint16_t)(before + moved));
}

ROUTINE(camera_limit_y_speed) {
    limit_camera_speed(g, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_Y);
}

ROUTINE(camera_limit_x_speed) {
    limit_camera_speed(g, WRAM_CAMERA_X, WRAM_CAMERA_LAST_X);
}

static void track_player(Game *g, uint32_t player, uint32_t place, uint32_t first_edge, uint32_t last_edge) {
    uint16_t on_screen = (uint16_t)(ram16(g, player) - ram16(g, place));
    int16_t before_first = (int16_t)(uint16_t)(on_screen - ram16(g, first_edge));
    int16_t after_last = (int16_t)(uint16_t)(on_screen - ram16(g, last_edge));
    if (before_first < 0) {
        add_ram16(g, place, before_first);
    } else if (after_last > 0) {
        add_ram16(g, place, after_last);
    }
}

ROUTINE(camera_track_x) {
    track_player(g, WRAM_PLAYER_X, WRAM_CAMERA_X, WRAM_CAMERA_WINDOW_LEFT, WRAM_CAMERA_WINDOW_RIGHT);
}

ROUTINE(camera_track_y) {
    track_player(g, WRAM_PLAYER_Y, WRAM_CAMERA_Y, WRAM_CAMERA_WINDOW_TOP, WRAM_CAMERA_WINDOW_BOTTOM);
}

static void run_back_layer(Game *g, uint8_t state) {
    switch (state) {
    case BACK_START: back_layer_start(g); break;
    case BACK_HALF_SPEED: back_layer_half_speed(g); break;
    case BACK_LOCKED: back_layer_locked(g); break;
    case BACK_SCROLL_IN: back_layer_scroll_in(g); break;
    case BACK_REDRAW: back_layer_redraw_step(g); break;
    case BACK_FREE: back_layer_free(g); break;
    case BACK_IDLE: back_layer_idle(g); break;
    case BACK_HALF_X: back_layer_half_x(g); break;
    case BACK_HALF_Y: back_layer_half_y(g); break;
    default: break;
    }
}

static void keep_last_back_layer(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
}

ROUTINE(update_back_layer) {
    uint16_t page = g->dp;
    g->dp = BACK_PAGE;
    if (ram8(g, BACK_KEEP_LAST) == 0u) {
        keep_last_back_layer(g);
    }
    run_back_layer(g, ram8(g, BACK_STATE));
    if (ram8(g, BACK_DRAWN) != 0u) {
        draw_back_edges(g);
    }
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BG2_Y, ram16(g, WRAM_BACK_LAYER_Y));
    g->dp = page;
}

ROUTINE(back_layer_start) {
    set_ram8(g, BACK_STATE, BACK_HALF_SPEED);
}

ROUTINE(back_layer_idle) {
    (void)g;
}

ROUTINE(back_layer_half_speed) {
    back_layer_y_half(g);
    back_layer_x_half(g);
    back_layer_limit_speed(g);
}

static void limit_back_speed(Game *g, uint32_t place, uint32_t last) {
    uint16_t before = ram16(g, last);
    uint16_t moved = (uint16_t)(ram16(g, place) - before);
    int way = moved < 0x8000u ? 1 : -1;
    uint16_t distance = way > 0 ? moved : (uint16_t)-moved;
    if (is_less(distance, BACK_TOP_SPEED)) {
        return;
    }
    if (is_less(distance, BACK_JUMP)) {
        set_ram16(g, place, (uint16_t)(before + way * (int)BACK_TOP_SPEED));
    } else {
        add_ram16(g, place, -way * (int)SCREEN_SIZE);
    }
}

ROUTINE(back_layer_limit_speed) {
    limit_back_speed(g, WRAM_BACK_LAYER_X, WRAM_BACK_LAYER_LAST_X);
    limit_back_speed(g, WRAM_BACK_LAYER_Y, WRAM_BACK_LAYER_LAST_Y);
}

static void lock_back_x(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + ram16(g, BACK_OFFSET_X)));
}

static void lock_back_y(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + ram16(g, BACK_OFFSET_Y)));
}

ROUTINE(back_layer_locked) {
    lock_back_x(g);
    lock_back_y(g);
    back_layer_limit_speed(g);
}

ROUTINE(back_layer_half_x) {
    back_layer_x_half(g);
    lock_back_y(g);
    back_layer_limit_speed(g);
}

ROUTINE(back_layer_half_y) {
    lock_back_x(g);
    back_layer_y_half(g);
    back_layer_limit_speed(g);
}

ROUTINE(back_layer_scroll_in) {
    switch (ram8(g, BACK_STEP)) {
    case 0u: back_layer_scroll_in_start(g); break;
    case 2u: back_layer_scroll_in_step(g); break;
    default: break;
    }
}

ROUTINE(back_layer_scroll_in_start) {
    set_ram16(g, BACK_PROGRESS, ram16(g, WRAM_BACK_LAYER_Y));
    add_ram16(g, WRAM_BACK_LAYER_Y, SCREEN_SIZE);
    set_ram8(g, BACK_STEP, 2u);
}

static void go_to_next_state(Game *g) {
    set_ram8(g, BACK_STATE, ram8(g, BACK_NEXT_STATE));
    set_ram8(g, BACK_STEP, 0u);
    set_ram8(g, BACK_NEXT_STATE, 0u);
}

ROUTINE(back_layer_scroll_in_step) {
    add_ram16(g, WRAM_BACK_LAYER_Y, -(int)BACK_TOP_SPEED);
    if (ram16(g, WRAM_BACK_LAYER_Y) == ram16(g, BACK_PROGRESS)) {
        go_to_next_state(g);
        set_ram16(g, WRAM_BACK_LAYER_BUSY, 0u);
    }
}

ROUTINE(back_layer_hold) {
    set_ram8(g, BACK_STATE, BACK_IDLE);
    set_ram8(g, BACK_KEEP_LAST, BACK_IDLE);
    set_ram8(g, BACK_DRAWN, 0u);
}

ROUTINE(back_layer_redraw_long) {
    back_layer_redraw(g);
}

ROUTINE(back_layer_redraw) {
    uint8_t state = ram8(g, BACK_STATE);
    if (state != BACK_SCROLL_IN) {
        set_ram8(g, BACK_NEXT_STATE, state);
    }
    set_ram8(g, BACK_STATE, BACK_SCROLL_IN);
    set_ram8(g, BACK_STEP, 0u);
    set_ram8(g, WRAM_BACK_LAYER_BUSY, BACK_SCROLL_IN);
}

ROUTINE(back_layer_redraw_step) {
    switch (ram8(g, BACK_STEP)) {
    case 0u: back_layer_redraw_start(g); break;
    case 2u: back_layer_redraw_row(g); break;
    default: break;
    }
}

ROUTINE(back_layer_redraw_start) {
    set_ram16(g, BACK_PROGRESS, 0u);
    set_ram16(g, BACK_REDRAW_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, BACK_REDRAW_Y, ram16(g, WRAM_BACK_LAYER_Y));
    set_ram8(g, BACK_STEP, 2u);
}

ROUTINE(back_layer_redraw_row) {
    set_ram16(g, DRAW_X, ram16(g, BACK_REDRAW_X));
    set_ram16(g, DRAW_Y, (uint16_t)(ram16(g, BACK_REDRAW_Y) + ram16(g, BACK_PROGRESS)));
    draw_back_row(g);
    run_back_layer(g, ram8(g, BACK_NEXT_STATE));
    add_ram16(g, BACK_PROGRESS, 0x10);
    if (!is_less(ram16(g, BACK_PROGRESS), SCREEN_SIZE)) {
        go_to_next_state(g);
    }
}

ROUTINE(back_layer_free) {
    back_layer_limit_speed(g);
}

ROUTINE(back_layer_x_half) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) >> 1) + ram16(g, BACK_OFFSET_X)));
}

ROUTINE(back_layer_y_half) {
    set_ram16(g, WRAM_BACK_LAYER_Y, (uint16_t)((ram16(g, WRAM_CAMERA_Y) >> 1) + ram16(g, BACK_OFFSET_Y)));
}

static void keep_in_x_bounds(Game *g) {
    uint16_t last = ram16(g, WRAM_CAMERA_MAX_X);
    uint16_t first = ram16(g, WRAM_CAMERA_MIN_X);
    if (is_less(last, ram16(g, WRAM_CAMERA_X))) {
        set_ram16(g, WRAM_CAMERA_X, last);
        if (!is_less((uint16_t)(ram16(g, WRAM_PLAYER_X) + 8u), (uint16_t)(last + SCREEN_SIZE))) {
            set_ram16(g, WRAM_PLAYER_X, (uint16_t)(last + SCREEN_SIZE - 8u));
        }
    }
    if (!is_less(first, ram16(g, WRAM_CAMERA_X))) {
        set_ram16(g, WRAM_CAMERA_X, first);
        if (is_less((uint16_t)(ram16(g, WRAM_PLAYER_X) - 8u), first)) {
            set_ram16(g, WRAM_PLAYER_X, (uint16_t)(first + 8u));
        }
    }
}

static bool keep_above_bottom(Game *g) {
    uint16_t last = ram16(g, WRAM_CAMERA_MAX_Y);
    if (!is_less(last, ram16(g, WRAM_CAMERA_Y))) {
        return true;
    }
    set_ram16(g, WRAM_CAMERA_Y, last);
    if (is_less((uint16_t)(ram16(g, WRAM_PLAYER_Y) - 0x20u), (uint16_t)(last + 0xE0u))) {
        return false;
    }
    g->a = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    if (g->a == 0u) {
        return false;
    }
    g->x = 0x7Fu;
    set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
    damage_player_push_hold(g);
    return true;
}

ROUTINE(camera_keep_in_bounds) {
    keep_in_x_bounds(g);
    if (keep_above_bottom(g)) {
        uint16_t first = ram16(g, WRAM_CAMERA_MIN_Y);
        if (!is_less(first, ram16(g, WRAM_CAMERA_Y))) {
            set_ram16(g, WRAM_CAMERA_Y, first);
        }
    }
}

static void shake_camera(Game *g, uint32_t axis, uint32_t place, uint8_t flag) {
    add_obj8(g, SHAKE_TIME + axis, -1);
    if (obj8(g, SHAKE_TIME + axis) == 0u) {
        set_ram8(g, WRAM_CAMERA_SHAKE, ram8(g, WRAM_CAMERA_SHAKE) & (uint8_t)~flag);
        return;
    }
    add_obj8(g, SHAKE_COUNT + axis, -1);
    if (obj8(g, SHAKE_COUNT + axis) == 0u) {
        set_obj8(g, SHAKE_SIDE + axis, obj8(g, SHAKE_SIDE + axis) ^ 0x80u);
        set_obj8(g, SHAKE_COUNT + axis, obj8(g, SHAKE_PERIOD + axis));
    }
    if (obj8(g, SHAKE_SIDE + axis) < 0x80u) {
        add_ram16(g, place, obj8(g, SHAKE_SIZE + axis));
    }
}

ROUTINE(shake_camera_x) {
    shake_camera(g, 0u, WRAM_CAMERA_X, SHAKE_X);
}

ROUTINE(shake_camera_y) {
    shake_camera(g, 1u, WRAM_CAMERA_Y, SHAKE_Y);
}

typedef struct {
    uint32_t player;
    uint32_t player_last;
    uint32_t place;
    uint32_t target_min;
    uint32_t min;
    uint32_t first_edge;
    uint32_t target_max;
    uint32_t max;
    uint32_t last_edge;
} CameraAxis;

static const CameraAxis ACROSS = {
    WRAM_PLAYER_X, WRAM_PLAYER_LAST_X, WRAM_CAMERA_X,
    WRAM_CAMERA_TARGET_MIN_X, WRAM_CAMERA_MIN_X, WRAM_CAMERA_WINDOW_LEFT,
    WRAM_CAMERA_TARGET_MAX_X, WRAM_CAMERA_MAX_X, WRAM_CAMERA_WINDOW_RIGHT
};

static const CameraAxis DOWN = {
    WRAM_PLAYER_Y, WRAM_PLAYER_LAST_Y, WRAM_CAMERA_Y,
    WRAM_CAMERA_TARGET_MIN_Y, WRAM_CAMERA_MIN_Y, WRAM_CAMERA_WINDOW_TOP,
    WRAM_CAMERA_TARGET_MAX_Y, WRAM_CAMERA_MAX_Y, WRAM_CAMERA_WINDOW_BOTTOM
};

static bool is_player_at_edge(const Game *g, const CameraAxis *axis, uint32_t edge_place) {
    uint16_t on_screen = (uint16_t)(ram16(g, axis->player) - ram16(g, axis->place));
    uint16_t edge = ram16(g, edge_place);
    return (uint16_t)(on_screen - edge + 2u + (on_screen >= edge ? 1u : 0u)) < NEAR_EDGE;
}

static uint16_t player_moved(const Game *g, const CameraAxis *axis) {
    return (uint16_t)(ram16(g, axis->player) - ram16(g, axis->player_last));
}

static void ease_min(Game *g, const CameraAxis *axis) {
    uint16_t target = ram16(g, axis->target_min);
    uint16_t place = ram16(g, axis->place);
    uint16_t step = ram16(g, CAMERA_BOUND_STEP);
    uint16_t bound = target;
    if (target == ram16(g, axis->min)) {
        return;
    }
    if (!is_less(target, place)) {
        uint16_t eased = (uint16_t)(place + step);
        bound = is_less(eased, target) ? eased : target;
    } else if (!is_player_at_edge(g, axis, axis->first_edge)) {
        uint16_t moved = player_moved(g, axis);
        uint16_t eased = (uint16_t)((moved < 0x8000u ? 0u : moved) + place - step);
        bound = is_less(eased, target) ? target : eased;
    }
    set_ram16(g, axis->min, bound);
}

static void ease_max(Game *g, const CameraAxis *axis) {
    uint16_t target = ram16(g, axis->target_max);
    uint16_t place = ram16(g, axis->place);
    uint16_t step = ram16(g, CAMERA_BOUND_STEP);
    uint16_t bound = target;
    if (target == ram16(g, axis->max)) {
        return;
    }
    if (is_less(target, place)) {
        uint16_t eased = (uint16_t)(place - step);
        bound = is_less(eased, target) ? target : eased;
    } else if (!is_player_at_edge(g, axis, axis->last_edge)) {
        uint16_t moved = player_moved(g, axis);
        uint16_t eased = (uint16_t)((moved < 0x8000u ? moved : 0u) + place + step);
        bound = is_less(eased, target) ? eased : target;
    }
    set_ram16(g, axis->max, bound);
}

ROUTINE(ease_camera_bounds) {
    ease_min(g, &ACROSS);
    ease_max(g, &ACROSS);
    ease_min(g, &DOWN);
    ease_max(g, &DOWN);
}

ROUTINE(back_layer_follow_object) {
    uint8_t busy = ram8(g, WRAM_BACK_LAYER_BUSY);
    if (busy != 0u) {
        set_a8(g, busy);
        return;
    }
    keep_last_back_layer(g);
    set_ram16(g, WRAM_BACK_LAYER_OBJECT, g->dp);
    g->a = g->dp;
}
