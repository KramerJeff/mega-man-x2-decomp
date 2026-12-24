#include "common.h"

#define DOOR_OPENED_X OBJ_X_SPEED
#define DOOR_PLAYER_SPEED OBJ_Y_SPEED
#define DOOR_BLOCKS OBJ_HEALTH
#define PPU_STATUS 0x213Fu
#define PLAYER_SLOT 0x09D8u
#define POOL_SURFACE_PENDING 0x1F6Au
#define CX4_LAYER_3_LINES 0x6A00u
#define CX4_LAYER_3_HEIGHTS 0x6B00u
#define LAYER_3_WAIT_TASK 0x9371u

ROUTINE(update_door) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: door_start(g); break;
    case 2u: door_wait(g); break;
    case 4u: door_open(g); break;
    case 6u: door_pass(g); break;
    case 8u: door_close(g); break;
    case 0x0Au: door_remove(g); break;
    case 0x0Cu: door_nothing(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) == 0x0Au) {
        door_remove(g);
        return;
    }
    if (obj8(g, OBJ_PARAM) != 0x87u) {
        check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
        }
    }
}

ROUTINE(door_remove) {
    remove_object(g);
}

ROUTINE(door_start) {
    uint8_t hunter = obj8(g, OBJ_TYPE);
    if (hunter != 7u) {
        find_hunter_in_stage(g);
        if (g->n) {
            set_obj8(g, OBJ_STATE, 0x0Au);
            return;
        }
        hunter = (uint8_t)g->a;
    }
    if ((ram8(g, WRAM_HUNTER_STATE + hunter) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    bool plain = obj8(g, OBJ_TYPE) == 7u;
    uint8_t set = plain ? 0x19u : 0x56u;
    set_obj8(g, OBJ_SPRITE_SET, plain ? 0x1Bu : 0x4Cu);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + set) | 0x20u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, DOOR_OPENED_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)DOOR_START_HITBOX);
    start_anim(g, 0u);
}

static void set_freezes(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FREEZE_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ITEMS, value);
    set_ram8(g, WRAM_FREEZE_EFFECTS, value);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, value);
}

static void clear_the_room(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    if (stage != 7u && stage != 8u && stage != 4u && (stage != 2u || obj8(g, OBJ_TYPE) == 7u)) {
        clear_enemies(g);
    }
    clear_enemy_shots(g);
    clear_shots(g);
    if (ram8(g, WRAM_PLAYER_WEAPON) == 6u) {
        set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
        set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    }
    if (ram8(g, WRAM_STAGE) != 8u) {
        clear_items(g);
    }
}

ROUTINE(door_wait) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x58u || (ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) != 0u) {
        return;
    }
    if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        return;
    }
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    player_hold_for_scene(g);
    set_obj16(g, DOOR_PLAYER_SPEED, ram16(g, WRAM_PLAYER_X_SPEED));
    g->a = (uint16_t)(ram16(g, WRAM_PLAYER_WEAPON) + 0x0100u);
    g->y = g->a;
    load_palette_set(g);
    set_ram8(g, WRAM_PLAYER_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE) | 1u);
    set_freezes(g, 1u);
    check_door_keeps_layer_3(g);
    if (!g->z) {
        set_ram8(g, WRAM_FREEZE_ENEMIES, (uint8_t)g->a);
    }
    clear_the_room(g);
    set_obj8(g, OBJ_ACTIVE, 0xFFu);
    if ((reg_read8(g, PPU_STATUS) & 0x10u) != 0u) {
        for (;;) {
            wait_a_little(g);
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    door_draw_open(g);
    draw_on_screen(g);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        g->y = 1u;
        set_a8(g, 0xF6u);
        sound_queue_long(g);
        set_a8(g, 0xF1u);
        sound_queue_long(g);
    }
    play_sound_centred(g, 0x36u);
}

ROUTINE(door_open) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    player_resume(g);
    player_grab(g);
    door_draw_open(g);
    set_obj8(g, OBJ_STATE, 6u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0x0074u);
    uint16_t camera = (uint16_t)(obj16(g, DOOR_OPENED_X) + 8u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, camera);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, camera);
    check_door_keeps_layer_3(g);
    if (g->z) {
        g->a = LAYER_3_WAIT_TASK;
        g->x = 0x50u;
        task_start_long(g);
        start_layer_3_scene(g);
    }
}

ROUTINE(door_pass) {
    uint16_t page = g->dp;
    g->dp = PLAYER_SLOT;
    move_object_x(g);
    g->dp = page;
    if (ram16(g, WRAM_CAMERA_X) != ram16(g, WRAM_CAMERA_TARGET_MAX_X)) {
        return;
    }
    start_anim(g, 1u);
    set_obj8(g, OBJ_STATE, 8u);
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, DOOR_OPENED_X) + 0x10u));
    player_let_go(g);
    player_enter_door(g);
    play_sound_centred(g, (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 0x37u : 0x36u);
}

ROUTINE(door_close) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    door_draw_closed(g);
    player_leave_door(g);
    set_freezes(g, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, obj16(g, DOOR_PLAYER_SPEED));
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x0400u));
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
    if (obj8(g, OBJ_TYPE) == 7u) {
        if (ram8(g, WRAM_STAGE) == 4u) {
            set_obj8(g, OBJ_STATE, 0x0Cu);
            return;
        }
        if (ram8(g, WRAM_STAGE) == 8u && (obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            set_ram8(g, WRAM_WHEEL_GATOR_READY, 0x80u);
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(door_nothing) {
    (void)g;
}


static void put_block_pair(Game *g, uint16_t y) {
    set_ram16(g, 0x0008u, mem16(g, ((uint32_t)g->db << 16) | obj16(g, DOOR_BLOCKS)));
    set_ram16(g, 0x0000u, obj16(g, DOOR_OPENED_X));
    set_ram16(g, 0x0002u, y);
    put_block(g);
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, DOOR_OPENED_X) + 0x10u));
    put_block(g);
}

ROUTINE(door_draw_closed) {
    uint16_t table = obj8(g, OBJ_TYPE) == 7u ? (uint16_t)FLOOR_HATCH_DRAW_CLOSED_DATA : (uint16_t)DOOR_DRAW_CLOSED_DATA;
    set_obj16(g, DOOR_BLOCKS, (uint16_t)(ram8(g, WRAM_STAGE) * 6u + table));
    put_block_pair(g, (uint16_t)(obj16(g, OBJ_Y) - 0x10u));
    add_obj16(g, DOOR_BLOCKS, 2);
    put_block_pair(g, obj16(g, OBJ_Y));
    add_obj16(g, DOOR_BLOCKS, 2);
    put_block_pair(g, (uint16_t)(obj16(g, OBJ_Y) + 0x10u));
}

static void put_block_column(Game *g, uint16_t x, bool first_column) {
    for (uint32_t row = 0u; row < 3u; row++) {
        if (!first_column || row != 0u) {
            add_obj16(g, DOOR_BLOCKS, 2);
        }
        set_ram16(g, 0x0008u, mem16(g, ((uint32_t)g->db << 16) | obj16(g, DOOR_BLOCKS)));
        if (row == 0u) {
            set_ram16(g, 0x0000u, x);
        }
        set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + row * 0x10u - 0x10u));
        put_block(g);
    }
}

ROUTINE(door_draw_open) {
    uint16_t table = obj8(g, OBJ_TYPE) == 7u ? (uint16_t)DOOR_DRAW_OPEN_DATA : (uint16_t)DOOR_DRAW_OPEN_DATA_2;
    set_obj16(g, DOOR_BLOCKS, (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 12u + table));
    put_block_column(g, obj16(g, DOOR_OPENED_X), true);
    put_block_column(g, (uint16_t)(obj16(g, DOOR_OPENED_X) + 0x10u), false);
}

ROUTINE_RETURNS(check_door_keeps_layer_3, OUT_A8 | OUT_ZERO) {
    bool keeps = ram8(g, WRAM_STAGE) == 8u && obj8(g, OBJ_TYPE) == 7u && (obj8(g, OBJ_PARAM) & 0x80u) != 0u;
    set_a8(g, keeps ? 0u : 1u);
    g->z = keeps;
}

ROUTINE(start_layer_3_scene) {
    set_ram8(g, POOL_SURFACE_PENDING, 1u);
    for (uint32_t i = 0u; i < 0x80u; i++) {
        reg_write8(g, CX4_LAYER_3_HEIGHTS + i, 0u);
    }
    for (uint32_t i = 0u; i < 0x20u; i++) {
        reg_write8(g, CX4_LAYER_3_LINES + i, rom8(g, START_LAYER_3_SCENE_DATA + i));
    }
    set_ram16(g, WRAM_POOL_SURFACE_SHAPE, 0u);
    add_ram8(g, WRAM_POOL_SURFACE_DRAW, 1);
}
