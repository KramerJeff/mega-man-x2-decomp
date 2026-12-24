#include "common.h"

#define HATCH_HOME_Y OBJ_X_SPEED
#define HATCH_PLAYER_SPEED OBJ_Y_SPEED
#define HATCH_BLOCKS OBJ_HEALTH
#define PLAYER_SLOT 0x09D8u

ROUTINE(update_floor_hatch) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: floor_hatch_start(g); break;
    case 2u: floor_hatch_wait(g); break;
    case 4u: floor_hatch_open(g); break;
    case 6u: floor_hatch_pass(g); break;
    case 8u: floor_hatch_close(g); break;
    default: break;
    }
}

ROUTINE(floor_hatch_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 56u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 56u) | 0x20u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, HATCH_HOME_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLOOR_HATCH_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x1Bu);
    start_anim(g, 2u);
}

static void set_freezes(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FREEZE_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMIES, value);
    set_ram8(g, WRAM_FREEZE_ITEMS, value);
    set_ram8(g, WRAM_FREEZE_EFFECTS, value);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, value);
}

ROUTINE(floor_hatch_wait) {
    if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        return;
    }
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    player_hold_for_scene(g);
    set_obj16(g, HATCH_PLAYER_SPEED, ram16(g, WRAM_PLAYER_Y_SPEED));
    g->a = (uint16_t)(ram16(g, WRAM_PLAYER_WEAPON) + 0x0100u);
    g->y = g->a;
    load_palette_set(g);
    set_ram8(g, WRAM_PLAYER_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE) | 1u);
    set_freezes(g, 1u);
    clear_enemies(g);
    clear_enemy_shots(g);
    clear_items(g);
    clear_shots(g);
    set_obj8(g, OBJ_ACTIVE, 0xFFu);
    set_obj8(g, OBJ_STATE, 4u);
    floor_hatch_draw_open(g);
    draw_on_screen(g);
    g->y = 1u;
    set_a8(g, 0xF6u);
    sound_queue_long(g);
    set_a8(g, 0xF1u);
    sound_queue_long(g);
    play_sound_centred(g, 0x36u);
}

ROUTINE(floor_hatch_open) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    floor_hatch_draw_open(g);
    set_obj8(g, OBJ_STATE, 6u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, 0xFF40u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, (uint16_t)(obj16(g, HATCH_HOME_Y) + 8u));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0510u);
}

ROUTINE(floor_hatch_pass) {
    uint16_t page = g->dp;
    g->dp = PLAYER_SLOT;
    move_object_y(g);
    g->dp = page;
    if (ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_TARGET_MIN_Y)) {
        return;
    }
    start_anim(g, 3u);
    set_obj8(g, OBJ_STATE, 8u);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, HATCH_HOME_Y) + 0x10u));
    play_sound_centred(g, (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 0x37u : 0x36u);
}

ROUTINE(floor_hatch_close) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    floor_hatch_draw_closed(g);
    player_resume(g);
    player_enter_door(g);
    set_freezes(g, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, obj16(g, HATCH_PLAYER_SPEED));
    remove_object(g);
}

static void advance_block(Game *g) {
    add_obj16(g, HATCH_BLOCKS, 2);
}

static void load_block(Game *g) {
    set_ram16(g, 0x0008u, mem16(g, ((uint32_t)g->db << 16) | obj16(g, HATCH_BLOCKS)));
}

static void put_pair(Game *g, uint16_t x) {
    load_block(g);
    set_ram16(g, 0x0000u, x);
    set_ram16(g, 0x0002u, obj16(g, HATCH_HOME_Y));
    put_block(g);
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, HATCH_HOME_Y) + 0x10u));
    put_block(g);
}

ROUTINE(floor_hatch_draw_closed) {
    set_obj16(g, HATCH_BLOCKS, (uint16_t)(ram8(g, WRAM_STAGE) * 6u + FLOOR_HATCH_DRAW_CLOSED_DATA));
    put_pair(g, (uint16_t)(obj16(g, OBJ_X) - 0x10u));
    advance_block(g);
    put_pair(g, obj16(g, OBJ_X));
    advance_block(g);
    put_pair(g, (uint16_t)(obj16(g, OBJ_X) + 0x10u));
}

static void put_at(Game *g, uint16_t x) {
    load_block(g);
    set_ram16(g, 0x0000u, x);
    put_block(g);
}

ROUTINE(floor_hatch_draw_open) {
    set_obj16(g, HATCH_BLOCKS, (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 12u + FLOOR_HATCH_DRAW_OPEN_DATA));
    set_ram16(g, 0x0002u, obj16(g, HATCH_HOME_Y));
    put_at(g, (uint16_t)(obj16(g, OBJ_X) - 0x10u));
    advance_block(g);
    put_at(g, obj16(g, OBJ_X));
    advance_block(g);
    put_at(g, (uint16_t)(obj16(g, OBJ_X) + 0x10u));
    advance_block(g);
    load_block(g);
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, OBJ_X) - 0x10u));
    floor_hatch_draw_open_rest(g);
}

ROUTINE(floor_hatch_draw_open_rest) {
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, HATCH_HOME_Y) + 0x10u));
    put_block(g);
    advance_block(g);
    put_at(g, obj16(g, OBJ_X));
    advance_block(g);
    put_at(g, (uint16_t)(obj16(g, OBJ_X) + 0x10u));
}
