#include "helpers.h"

#define LAVA_TIMER 0x33u
#define LAVA_CLOCK 0x34u
#define LAVA_ANIM 0x33u
#define COLUMN_TYPE 0x2Eu
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu
#define TILE_COLUMN_X 0x0780u
#define SCENE_FLAG 0x33u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static bool lava_gone(Game *g) {
    lava_column_check_lava(g);
    if (!g->z) {
        return false;
    }
    set_obj8(g, OBJ_STATE, 4u);
    return true;
}

static void signal_scene(Game *g, uint8_t value) {
    reg_write8(g, 0x060000u + ram16(g, WRAM_SCENE_VARS) + SCENE_FLAG, value);
}

static uint16_t row_under_column(Game *g) {
    lava_column_back_layer_y(g);
    set_obj16(g, LAVA_CLOCK, g->a);
    return g->a;
}

static void lay_tiles(Game *g) {
    if ((row_under_column(g) & 0x000Fu) == 8u) {
        set_ram16(g, BLOCK_X, TILE_COLUMN_X);
        set_ram16(g, BLOCK_Y, obj16(g, LAVA_CLOCK));
        g->x = (uint16_t)((obj16(g, LAVA_CLOCK) & 0x00FFu) >> 4);
        g->a = rom16(g, LAVA_TILES_REMOVE_DATA + g->x);
        change_blocks_at(g);
    }
}

static void clear_tiles(Game *g) {
    if ((row_under_column(g) & 0x000Fu) == 8u) {
        set_ram16(g, BLOCK_Y, obj16(g, LAVA_CLOCK));
        set_ram16(g, BLOCK_X, TILE_COLUMN_X);
        g->a = 8u;
        change_blocks_at(g);
    }
}

ROUTINE(update_lava_column) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: lava_tiles_start(g); break;
        case 2u: lava_tiles_run(g); break;
        case 4u: lava_tiles_remove(g); break;
        default: break;
        }
        return;
    }
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lava_column_start(g); break;
    case 2u: lava_column_run(g); break;
    case 4u: lava_column_remove(g); break;
    default: break;
    }
}

ROUTINE(lava_column_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_phase(g, 6u);
    set_obj8(g, LAVA_TIMER, 0x14u);
    set_obj16(g, LAVA_CLOCK, 0u);
    set_obj16(g, OBJ_X, 0x0398u);
    set_obj16(g, OBJ_Y, 0x0670u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)LAVA_COLUMN_START_HITBOX);
    set_obj8(g, OBJ_DAMAGE, 8u);
    start_anim(g, 8u);
}

ROUTINE(lava_column_run) {
    if (lava_gone(g)) {
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: lava_column_rise(g); break;
    case 2u: lava_column_wait_top(g); break;
    case 4u: lava_column_fall(g); break;
    case 6u: lava_column_wait_bottom(g); break;
    case 8u: lava_column_emerge(g); break;
    default: break;
    }
    add_obj8(g, OBJ_VISIBLE, 1);
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(lava_column_rise) {
    move_object_y(g);
    if (obj16(g, OBJ_Y) <= 0x0560u) {
        set_obj16(g, OBJ_Y, 0x0560u);
        set_phase(g, 2u);
        set_obj8(g, LAVA_TIMER, 0xB4u);
    }
    lava_column_spawn_trail(g);
    lay_tiles(g);
}

ROUTINE(lava_column_wait_top) {
    add_obj8(g, LAVA_TIMER, -1);
    if (obj8(g, LAVA_TIMER) == 0u) {
        set_phase(g, 4u);
        start_anim(g, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj16(g, LAVA_CLOCK, 0u);
        signal_scene(g, 0x80u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    lava_column_spawn_trail(g);
}

ROUTINE(lava_column_fall) {
    move_object_y(g);
    if (obj16(g, OBJ_Y) > 0x0668u) {
        set_obj16(g, OBJ_Y, 0x0668u);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x10u));
        set_phase(g, 6u);
        set_obj8(g, LAVA_TIMER, 0xB4u);
        set_a8(g, 7u);
        change_blocks(g);
        return;
    }
    clear_tiles(g);
}

ROUTINE(lava_column_wait_bottom) {
    add_obj8(g, LAVA_TIMER, -1);
    if (obj8(g, LAVA_TIMER) == 0u) {
        set_phase(g, 8u);
        set_obj8(g, LAVA_TIMER, 9u);
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
        set_obj16(g, LAVA_CLOCK, 0u);
    }
}

ROUTINE(lava_column_emerge) {
    add_obj8(g, LAVA_TIMER, -1);
    if (obj8(g, LAVA_TIMER) != 0u) {
        move_object_y(g);
        return;
    }
    set_phase(g, 0u);
    start_anim(g, 8u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 8u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x10u));
    set_a8(g, 3u);
    change_blocks(g);
    play_sound_here(g, 0x72u);
    signal_scene(g, 0x81u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(lava_column_remove) {
    remove_object(g);
}

ROUTINE(lava_tiles_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, LAVA_ANIM, 0x80u);
    set_obj8(g, OBJ_SPRITE_SET, 0xB3u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)LAVA_TILES_START_TILE_SET);
    lava_tiles_run(g);
}

ROUTINE(lava_tiles_run) {
    uint8_t number;
    if (lava_gone(g)) {
        return;
    }
    number = obj8(g, LAVA_ANIM);
    if (number & 0x80u) {
        number &= 0x7Fu;
        set_obj8(g, LAVA_ANIM, number);
        start_anim(g, number);
    }
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(lava_tiles_remove) {
    remove_object(g);
}

ROUTINE(lava_column_back_layer_y) {
    g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + ram16(g, WRAM_BACK_LAYER_Y));
}

ROUTINE(lava_column_check_lava) {
    uint16_t column = obj16(g, OBJ_SPAWN_FLAG);
    g->z = !(mem8(g, 0x060000u + column) != 0u && mem8(g, 0x060000u + column + OBJ_TYPE) == COLUMN_TYPE && mem8(g, 0x060000u + column + OBJ_STATE) != 4u);
    g->x = column & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(lava_column_spawn_trail) {
    uint16_t trail;
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x01u) {
        return;
    }
    find_enemy_shot_slot(g);
    if (g->z) {
        trail = g->x;
        add_ram8(g, trail + OBJ_ACTIVE, 1);
        set_ram8(g, trail + OBJ_TYPE, 0x0Fu);
        set_ram8(g, trail + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, trail + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
