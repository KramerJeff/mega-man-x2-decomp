#include "common.h"

#define GATOR_SHOTS_OUT (WRAM_SCENE_VARS + 2u)
#define GATOR_SPIT_KIND (WRAM_SCENE_VARS + 3u)
#define GATOR_WAVE_PHASE (WRAM_SCENE_VARS + 4u)
#define CX4_SURFACE 0x6B00u
#define WHEEL_LIFE 0x37u
#define WHEEL_TIMER 0x38u
#define WHEEL_SURFACED 0x39u

static void set_tile_attr(Game *g, uint32_t set, uint8_t add) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + set)) + add));
}

static void one_fewer(Game *g) {
    set_ram8(g, GATOR_SHOTS_OUT, (uint8_t)(ram8(g, GATOR_SHOTS_OUT) - 1u));
}

static void one_more(Game *g) {
    set_ram8(g, GATOR_SHOTS_OUT, (uint8_t)(ram8(g, GATOR_SHOTS_OUT) + 1u));
}

static void drop_out(Game *g) {
    one_fewer(g);
    remove_enemy(g);
}

static void roll_on(Game *g) {
    hurt_player_on_touch(g);
    step_anim(g);
}

static void roll_and_draw(Game *g) {
    roll_on(g);
    draw_on_screen(g);
}

static bool below_camera(Game *g, uint16_t depth) {
    return ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + depth - obj16(g, OBJ_Y)) & 0x8000u) != 0u;
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, WHEEL_TIMER, -1);
    return (obj8(g, WHEEL_TIMER) & 0x80u) != 0u;
}

static void dress_wheel(Game *g) {
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WHEEL_GATOR_LOAD_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GATOR_HIDDEN_WHEEL_PLACE_HITBOX);
}

static void show_wheel(Game *g, uint8_t timer) {
    set_obj8(g, WHEEL_LIFE, 0x60u);
    set_obj8(g, WHEEL_TIMER, timer);
    set_obj8(g, OBJ_SPRITE_SET, 0x62u);
    start_anim(g, 1u);
    load_frame_tiles(g);
}

ROUTINE(update_wheel_gator_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: gator_splash(g); break;
    case 2u: gator_hidden_wheel(g); break;
    case 4u: gator_near_wheel(g); break;
    case 6u: gator_far_wheel(g); break;
    case 8u: gator_spit_level(g); break;
    case 10u: gator_spit_up(g); break;
    case 12u: gator_surface_wheel(g); break;
    default: break;
    }
}

ROUTINE(gator_splash) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_splash_start(g); break;
    case 2u: gator_splash_run(g); break;
    default: break;
    }
}

ROUTINE(gator_splash_start) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    one_more(g);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_tile_attr(g, 99u, 4u);
    set_obj8(g, OBJ_GROUP, 0x63u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WHEEL_GATOR_LOAD_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x62u);
    start_anim(g, 2u);
    load_frame_tiles(g);
    gator_splash_run(g);
}

ROUTINE(gator_splash_run) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        drop_out(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

static void leave_when_far(Game *g) {
    if (obj8(g, OBJ_STATE) != 0u && far_off_screen(g)) {
        drop_out(g);
    }
}

ROUTINE(gator_hidden_wheel) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_hidden_wheel_start(g); break;
    case 2u: gator_hidden_wheel_place(g); break;
    case 4u: gator_hidden_wheel_ready(g); break;
    case 6u: gator_wheel_rise(g); break;
    case 8u: gator_wheel_pause(g); break;
    case 10u: gator_wheel_cross(g); break;
    case 12u: gator_wheel_drop(g); break;
    default: break;
    }
    leave_when_far(g);
}

ROUTINE(gator_hidden_wheel_start) {
    one_more(g);
    set_obj8(g, OBJ_STATE, 2u);
    gator_hidden_wheel_place(g);
}

ROUTINE(gator_hidden_wheel_place) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    gator_wheel_init(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj16(g, OBJ_X, (uint16_t)((ram16(g, WRAM_PLAYER_X) & 0xFFF0u) + 8u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00C0u));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0340u);
    dress_wheel(g);
    show_wheel(g, 0x10u);
    gator_hidden_wheel_ready(g);
}

ROUTINE(gator_hidden_wheel_ready) {
    set_obj8(g, OBJ_STATE, 6u);
    gator_wheel_rise(g);
}

ROUTINE(gator_wheel_rise) {
    move_object(g);
    add_obj8(g, WHEEL_LIFE, -1);
    if (timer_ran_out(g)) {
        add_obj8(g, WHEEL_TIMER, 1);
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) {
            uint16_t middle = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u);
            uint16_t speed = 0x0340u;
            set_obj16(g, OBJ_Y_SPEED, 0u);
            if ((uint16_t)(middle - obj16(g, OBJ_X)) & 0x8000u) {
                speed = 0xFCC0u;
            }
            set_obj16(g, OBJ_X_SPEED, speed);
            g->x = speed & 0xFFu;
            g->y &= 0xFFu;
            set_obj8(g, WHEEL_TIMER, 0x0Au);
            set_obj8(g, OBJ_STATE, 8u);
        }
    }
    roll_and_draw(g);
}

ROUTINE(gator_wheel_pause) {
    add_obj8(g, WHEEL_LIFE, -1);
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    roll_and_draw(g);
}

ROUTINE(gator_wheel_cross) {
    move_object(g);
    add_obj8(g, WHEEL_LIFE, -1);
    if (obj8(g, WHEEL_LIFE) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_STATE, 0x0Cu);
    }
    roll_and_draw(g);
}

ROUTINE(gator_wheel_drop) {
    move_fall(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

static void thrown_wheel(Game *g, bool far_one) {
    uint8_t state;
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_thrown_wheel_start(g); break;
    case 2u: if (far_one) { gator_far_wheel_load(g); } else { gator_near_wheel_load(g); } break;
    case 4u: gator_thrown_wheel_fly(g); break;
    case 6u: gator_thrown_wheel_bounce(g); break;
    case 8u: gator_thrown_wheel_wall(g); break;
    case 10u: gator_thrown_wheel_climb(g); break;
    case 12u: gator_thrown_wheel_fall(g); break;
    default: break;
    }
    state = obj8(g, OBJ_STATE);
    if (state == 0u || state == 2u) {
        return;
    }
    if (far_off_screen(g)) {
        drop_out(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(gator_near_wheel) {
    thrown_wheel(g, false);
}

ROUTINE(gator_far_wheel) {
    thrown_wheel(g, true);
}

ROUTINE(gator_thrown_wheel_start) {
    one_more(g);
    set_obj8(g, OBJ_STATE, 2u);
}

static void load_thrown_wheel(Game *g, uint8_t layer) {
    set_obj8(g, OBJ_LAYER, layer);
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    gator_wheel_init(g);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0280u : 0xFD80u);
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
    dress_wheel(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    show_wheel(g, 0x14u);
    gator_thrown_wheel_fly(g);
}

ROUTINE(gator_far_wheel_load) {
    load_thrown_wheel(g, 6u);
}

ROUTINE(gator_near_wheel_load) {
    load_thrown_wheel(g, 0u);
}

static void note_wall(Game *g) {
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj8(g, OBJ_STATE, 8u);
    }
    roll_on(g);
}

ROUTINE(gator_thrown_wheel_fly) {
    add_obj8(g, WHEEL_LIFE, -1);
    move_fall(g);
    if (obj16(g, OBJ_Y_SPEED) & 0x8000u) {
        set_obj8(g, OBJ_STATE, 6u);
    }
    note_wall(g);
}

ROUTINE(gator_thrown_wheel_bounce) {
    add_obj8(g, WHEEL_LIFE, -1);
    move_fall(g);
    if (below_camera(g, 0x00B8u)) {
        set_obj16(g, OBJ_Y_SPEED, 0x0500u);
        set_obj8(g, OBJ_STATE, 4u);
    }
    note_wall(g);
}

ROUTINE(gator_thrown_wheel_wall) {
    add_obj8(g, WHEEL_LIFE, -1);
    add_obj8(g, WHEEL_TIMER, -1);
    if (obj8(g, WHEEL_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj16(g, OBJ_Y_SPEED, 0x0340u);
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    }
    roll_on(g);
}

ROUTINE(gator_thrown_wheel_climb) {
    bool stop;
    add_obj8(g, WHEEL_LIFE, -1);
    stop = obj8(g, WHEEL_LIFE) == 0u;
    if (!stop) {
        move_object_y(g);
        collide_terrain(g);
        stop = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) != 0u;
    }
    if (stop) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    }
    roll_on(g);
}

ROUTINE(gator_thrown_wheel_fall) {
    move_fall(g);
    if (below_camera(g, 0x00F0u)) {
        drop_out(g);
    }
    hurt_player_on_touch(g);
}

ROUTINE(gator_spit_level) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_spit_level_start(g); break;
    case 2u: gator_spit_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(gator_spit_up) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_spit_up_start(g); break;
    case 2u: gator_spit_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
}

static void start_spit(Game *g, uint16_t rise) {
    set_obj16(g, OBJ_Y_SPEED, rise);
    set_obj8(g, OBJ_STATE, 2u);
    set_tile_attr(g, 98u, 4u);
    set_obj8(g, OBJ_GROUP, 0x62u);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0400u : 0xFC00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GATOR_SPIT_LEVEL_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x61u);
    g->x = ram8(g, GATOR_SPIT_KIND);
    start_anim(g, rom8(g, GATOR_SPIT_LEVEL_START_DATA + g->x));
    gator_spit_fly(g);
}

ROUTINE(gator_spit_up_start) {
    start_spit(g, 0x0280u);
}

ROUTINE(gator_spit_level_start) {
    start_spit(g, 0u);
}

ROUTINE(gator_spit_fly) {
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) {
        spawn_explosion(g);
        remove_enemy(g);
        return;
    }
    roll_on(g);
}

ROUTINE(gator_surface_wheel) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gator_surface_wheel_start(g); break;
    case 2u: gator_surface_wheel_load(g); break;
    case 4u: gator_surface_wheel_roll(g); break;
    case 6u: gator_wheel_rise(g); break;
    case 8u: gator_wheel_pause(g); break;
    case 10u: gator_wheel_cross(g); break;
    case 12u: gator_wheel_drop(g); break;
    default: break;
    }
    leave_when_far(g);
}

ROUTINE(gator_surface_wheel_start) {
    uint16_t edge;
    one_more(g);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00C0u));
    edge = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0020u);
    if (((uint16_t)(edge - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_X, edge);
    }
    edge = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x00E0u);
    if ((uint16_t)(edge - obj16(g, OBJ_X)) & 0x8000u) {
        set_obj16(g, OBJ_X, edge);
    }
    set_obj8(g, OBJ_STATE, 2u);
    gator_surface_wheel_load(g);
}

ROUTINE(gator_surface_wheel_load) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    gator_wheel_init(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, WHEEL_SURFACED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0340u);
    dress_wheel(g);
    show_wheel(g, 0x10u);
    gator_surface_wheel_roll(g);
}

ROUTINE(gator_surface_wheel_roll) {
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj8(g, OBJ_STATE, 6u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0340u);
    } else {
        bool follow;
        g->x = obj8(g, OBJ_X);
        g->y = obj8(g, OBJ_Y);
        gator_wheel_compare_surface(g);
        follow = obj8(g, WHEEL_SURFACED) != 0u;
        if (!follow && g->c) {
            wheel_gator_face_player(g);
            set_obj16(g, OBJ_X_SPEED, 0xFCC0u);
            if (facing_right(g)) {
                set_obj16(g, OBJ_X_SPEED, 0x0340u);
            }
            add_obj8(g, WHEEL_SURFACED, 1);
            follow = true;
        }
        if (follow) {
            set_obj8(g, OBJ_Y, ram8(g, 0x0002u));
        }
    }
    roll_and_draw(g);
}

ROUTINE(gator_wheel_compare_surface) {
    uint8_t index;
    uint8_t height;
    uint8_t current = (uint8_t)g->y;
    set_ram8(g, 0x0000u, current);
    index = (uint8_t)((((uint8_t)g->x >> 1) + ram8(g, GATOR_WAVE_PHASE)) & 0x7Fu);
    height = (uint8_t)(reg_read8(g, CX4_SURFACE + index) + 0xC0u);
    set_ram8(g, 0x0002u, height);
    g->x = index;
    set_a8(g, (uint8_t)(height - current));
    g->c = height >= current;
    g->z = height == current;
    g->n = ((uint8_t)(height - current) & 0x80u) != 0u;
}

ROUTINE(gator_wheel_init) {
    set_tile_attr(g, 99u, 2u);
    set_obj8(g, OBJ_GROUP, 0x63u);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_a8(g, 0x4Du);
    sound_queue_at_object_long(g);
}
