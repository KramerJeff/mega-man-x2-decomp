#include "helpers.h"

#define BAR_SAVED_PALETTE 0x33u
#define BAR_DROPPED 0x34u
#define BAR_TIMER 0x35u
#define BAR_PROBE_HEIGHT 0x36u
#define BAR_LINK 0x37u
#define BAR_LENGTH 0x39u
#define BAR_LENGTH_PAGES 0x3Au
#define BAR_DEPLOYED 0x3Bu
#define BAR_UNUSED 0x3Cu

static uint8_t linked8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + obj16(g, BAR_LINK) + field);
}

static uint16_t player_distance(const Game *g) {
    uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    return (distance & 0x8000u) ? (uint16_t)-distance : distance;
}

static bool upside_down_word(const Game *g) {
    return (obj16(g, OBJ_GROUP) & 0x8000u) != 0u;
}

static void next_step(Game *g) {
    set_obj8(g, OBJ_STEP, 2u);
}

static void set_x_speed(Game *g, uint16_t speed) {
    set_obj16(g, OBJ_X_SPEED, speed);
    next_step(g);
}

static void animate_near(Game *g) {
    step_anim(g);
    draw_near_screen(g);
}

static void flicker(Game *g) {
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 1u)) {
        draw_near_screen(g);
    }
}

ROUTINE(update_bar_waying) {
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    switch (g->x) {
    case 0u:
    case 2u: bar_waying_body(g); break;
    case 4u: bar_waying_bar(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bar_waying_start(g); break;
    case 2u: bar_waying_run(g); break;
    case 4u: bar_waying_destroyed(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_start) {
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, BAR_DROPPED, obj8(g, OBJ_PARAM) & 0x0Fu);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM) & 0x0Fu);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (obj8(g, OBJ_PARAM) & 0xF0u)));
    set_obj8(g, BAR_SAVED_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 0x15u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BAR_WAYING_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, BAR_LENGTH, 0u);
    set_obj16(g, BAR_DEPLOYED, 0u);
    set_obj16(g, BAR_UNUSED, 0u);
    set_obj8(g, BAR_PROBE_HEIGHT, (obj8(g, OBJ_ATTR) & 0x80u) ? 0xE8u : 0x18u);
    set_obj8(g, BAR_TIMER, 1u);
    start_anim(g, 5u);
    bar_waying_run(g);
}

ROUTINE(bar_waying_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BAR_SAVED_PALETTE)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bar_waying_go_left(g); break;
    case 2u: bar_waying_wait(g); break;
    case 4u: bar_waying_go_right(g); break;
    case 6u: bar_waying_drop(g); break;
    case 8u: bar_waying_reverse(g); break;
    default: break;
    }
    add_obj8(g, BAR_TIMER, -1);
    if (obj8(g, BAR_TIMER) == 0u) {
        set_obj8(g, BAR_TIMER, 0x10u);
        if (obj8(g, BAR_DROPPED) == 0u) {
            bar_waying_choose_by_distance(g);
        }
    }
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, BAR_TIMER, 0x3Cu);
        }
    }
    if ((int16_t)(player_distance(g) - 0x0180u) >= 0) {
        remove_and_respawn(g);
        return;
    }
    hurt_player_on_touch(g);
    draw_near_screen(g);
}

ROUTINE(bar_waying_wait) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bar_waying_wait_start(g); break;
    case 2u: bar_waying_wait_near(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_wait_start) {
    start_anim(g, 0u);
    next_step(g);
    bar_waying_wait_near(g);
}

ROUTINE(bar_waying_wait_near) {
    if ((int16_t)(player_distance(g) - 0x0070u) < 0) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
}

ROUTINE(bar_waying_go_left) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bar_waying_go_left_start(g); break;
    case 2u: bar_waying_slide(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_go_left_start) {
    set_x_speed(g, 0xFF00u);
}

ROUTINE(bar_waying_go_right) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bar_waying_go_right_start(g); break;
    case 2u: bar_waying_slide(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_go_right_start) {
    set_x_speed(g, 0x0100u);
}

ROUTINE(bar_waying_reverse) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bar_waying_reverse_start(g); break;
    case 2u: bar_waying_slide(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_reverse_start) {
    set_x_speed(g, (uint16_t)-obj16(g, OBJ_X_SPEED));
    bar_waying_slide(g);
}

static bool floor_ahead(Game *g, uint8_t probe_x) {
    set_obj8(g, OBJ_PROBE_X, probe_x);
    set_obj8(g, OBJ_PROBE_Y, obj8(g, BAR_PROBE_HEIGHT));
    probe_terrain_long(g);
    return (uint8_t)g->a != 0u;
}

ROUTINE(bar_waying_slide) {
    move_object(g);
    collide_terrain(g);
    if (!floor_ahead(g, 0x12u) || !floor_ahead(g, 0xEEu) || (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u)) {
        g->x = 0x41u;
        g->c = true;
        bar_waying_choose_random(g);
    }
    step_anim(g);
}

ROUTINE(bar_waying_drop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bar_waying_drop_start(g); break;
    case 2u: bar_waying_drop_open(g); break;
    case 4u: bar_waying_drop_hold(g); break;
    case 6u: bar_waying_drop_done(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_drop_start) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    add_obj8(g, BAR_DROPPED, 1);
    start_anim(g, 1u);
    next_step(g);
    bar_waying_drop_open(g);
}

static void release_bar(Game *g) {
    uint16_t bar;
    uint16_t offset;
    play_sound_here(g, 0x70u);
    find_enemy_slot(g);
    if (!g->z) {
        return;
    }
    bar = g->x;
    add_ram8(g, bar + OBJ_ACTIVE, 1);
    set_ram8(g, bar + OBJ_TYPE, 0x1Bu);
    set_ram8(g, bar + OBJ_PARAM, (uint8_t)((obj8(g, OBJ_PARAM) & 0xF0u) | 4u));
    offset = upside_down_word(g) ? 0xFFD0u : 0x0030u;
    set_ram16(g, bar + OBJ_Y, (uint16_t)(offset + obj16(g, OBJ_Y)));
    set_ram16(g, bar + OBJ_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_ram16(g, bar + BAR_LINK, g->dp);
    set_obj16(g, BAR_LINK, bar);
    start_anim(g, 2u);
    set_obj8(g, OBJ_STEP, 4u);
    add_obj8(g, BAR_DEPLOYED, 1);
}

ROUTINE(bar_waying_drop_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        release_bar(g);
    }
    g->x &= 0xFFu;
    step_anim(g);
}

ROUTINE(bar_waying_drop_hold) {
    uint8_t length = linked8(g, BAR_LENGTH_PAGES);
    uint8_t shape = 0u;
    if (!((uint8_t)(length - 0x1Cu) & 0x80u)) {
        shape = ((uint8_t)(length - 0x3Cu) & 0x80u) ? 2u : 4u;
    }
    if (obj8(g, OBJ_ATTR) & 0x80u) {
        shape = (uint8_t)(shape + 6u);
    }
    set_obj16(g, OBJ_HITBOX, rom16(g, BAR_WAYING_DROP_HOLD_HITBOX + shape));
    if (linked8(g, OBJ_STATE) == 6u) {
        set_obj8(g, OBJ_DAMAGE, 0u);
        add_obj8(g, OBJ_HEALTH, 6);
        set_obj8(g, OBJ_STEP, 6u);
    }
    g->x = shape;
}

ROUTINE(bar_waying_drop_done) {
    (void)g;
}

ROUTINE(bar_waying_destroyed) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BAR_SAVED_PALETTE)));
    add_obj8(g, BAR_TIMER, -1);
    if (obj8(g, BAR_TIMER) == 0u) {
        set_a8(g, 9u);
        drop_random_item(g);
        remove_and_respawn(g);
        return;
    }
    if (obj8(g, BAR_DEPLOYED) == 0u) {
        set_ram16(g, 0x0000u, 0u);
        set_ram16(g, 0x0002u, 0u);
        set_ram16(g, 0x0004u, 8u);
        set_ram16(g, 0x0006u, 0x10u);
        set_ram8(g, 0x0008u, 7u);
        spawn_random_explosions(g);
    }
    flicker(g);
}

ROUTINE(bar_waying_bar) {
    set_obj8(g, OBJ_ATTR, linked8(g, OBJ_ATTR));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bar_waying_bar_start(g); break;
    case 2u: bar_waying_bar_extend(g); break;
    case 4u: bar_waying_bar_lock(g); break;
    case 6u: bar_waying_bar_block(g); break;
    case 8u: bar_waying_bar_destroyed(g); break;
    default: break;
    }
}

ROUTINE(bar_waying_bar_start) {
    bool flipped;
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_PARAM) & 0xF0u) | obj8(g, OBJ_ATTR)));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj16(g, BAR_LENGTH, 0u);
    flipped = upside_down_word(g);
    set_obj16(g, OBJ_Y_SPEED, flipped ? 0xFC80u : 0x0380u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)(flipped ? BAR_WAYING_BAR_START_HITBOX : BAR_WAYING_BAR_START_DATA));
    set_obj8(g, OBJ_LAYER, 8u);
    start_anim(g, 3u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    bar_waying_bar_extend(g);
}

ROUTINE(bar_waying_bar_extend) {
    add_obj16(g, BAR_LENGTH, 0x0380);
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_STATE, 4u);
    }
    animate_near(g);
}

ROUTINE(bar_waying_bar_lock) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        start_anim(g, 4u);
        add_obj8(g, OBJ_HEALTH, 6);
        set_obj8(g, OBJ_STATE, 6u);
    }
    animate_near(g);
}

ROUTINE(bar_waying_bar_block) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)(upside_down_word(g) ? BAR_WAYING_BAR_BLOCK_HITBOX : BAR_WAYING_BAR_BLOCK_DATA));
    hurt_player_on_touch(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)(upside_down_word(g) ? BAR_WAYING_BAR_START_HITBOX : BAR_WAYING_BAR_START_DATA));
    platform_push_player(g);
    touch_player(g);
    animate_near(g);
    g->x = obj16(g, BAR_LINK);
    if (linked8(g, OBJ_STATE) == 4u) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, BAR_TIMER, 0x3Cu);
        return;
    }
    if (linked8(g, OBJ_ACTIVE) == 0u) {
        g->x &= 0xFFu;
        remove_object(g);
        return;
    }
    g->x &= 0xFFu;
}

ROUTINE(bar_waying_bar_destroyed) {
    uint8_t half;
    uint8_t height;
    add_obj8(g, BAR_TIMER, -1);
    if (obj8(g, BAR_TIMER) == 0u) {
        remove_object(g);
        return;
    }
    set_ram8(g, 0x0000u, 0u);
    set_ram8(g, 0x0001u, 0u);
    half = (uint8_t)(obj8(g, BAR_LENGTH_PAGES) >> 1);
    set_ram8(g, 0x0006u, half);
    set_ram8(g, 0x0007u, 0u);
    set_ram8(g, 0x0003u, 0u);
    height = (obj8(g, OBJ_ATTR) & 0x80u) ? (uint8_t)(0x30u - half) : (uint8_t)(0xD0u + half);
    if (height & 0x80u) {
        add_ram8(g, 0x0003u, -1);
    }
    set_ram8(g, 0x0002u, height);
    set_ram8(g, 0x0004u, 9u);
    set_ram8(g, 0x0005u, 0u);
    set_ram8(g, 0x0006u, (uint8_t)(half + 0x10u));
    set_ram8(g, 0x0008u, 7u);
    spawn_random_explosions(g);
    flicker(g);
}

ROUTINE(bar_waying_choose_by_distance) {
    uint16_t offset = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    g->x = 0x31u;
    g->c = obj16(g, OBJ_X) >= ram16(g, WRAM_PLAYER_X);
    if (!(offset & 0x8000u)) {
        g->x = 0x00u;
        g->c = offset >= 0x60u;
        if ((uint16_t)(offset - 0x60u) & 0x8000u) {
            g->c = offset >= 0x40u;
            g->x = ((uint16_t)(offset - 0x40u) & 0x8000u) ? 0x20u : 0x10u;
        }
    }
    bar_waying_choose_random(g);
}

ROUTINE(bar_waying_choose_random) {
    uint8_t base = (uint8_t)g->x;
    set_ram8(g, 0x0000u, base);
    random(g);
    g->x = (uint8_t)(((uint8_t)g->a & 0x0Fu) + base + (g->c ? 1u : 0u));
    set_obj8(g, OBJ_SUB_STATE, rom8(g, BAR_WAYING_CHOOSE_RANDOM_SUB_STATE + g->x));
    set_obj8(g, OBJ_STEP, 0u);
}
