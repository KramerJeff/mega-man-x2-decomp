#include "common.h"

#define OBJ_PIECE 0x38u
#define OBJ_KEPT_SUB_STATE 0x39u
#define OBJ_KEPT_STEP 0x3Au
#define OBJ_OWNER 0x3Bu
#define PIECE_TYPE 0x13u
#define PIECES 8u
#define PIECE_HITBOX 0xB9E7u

ROUTINE(charged_spin_wheel_start) {
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    if (obj8(g, OBJ_PARAM) == 0u) {
        play_sound_here(g, 0x4Fu);
        move_shot_to_muzzle_long(g);
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x3Fu);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIN_WHEEL_START_TILE_SET);
    set_hitbox(g, CHARGED_SPIN_WHEEL_START_HITBOX);
    set_obj8(g, OBJ_KEPT_STEP, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x46u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
        set_obj8(g, OBJ_KEPT_SUB_STATE, 0u);
        start_anim(g, 0x0Au);
    } else {
        set_hitbox(g, PIECE_HITBOX);
        set_obj8(g, OBJ_KEPT_SUB_STATE, 2u);
        start_anim(g, (uint8_t)(obj8(g, OBJ_PARAM) + 0x0Bu));
    }
    set_obj8(g, OBJ_FRAME, obj8(g, OBJ_FRAME) | 0x80u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        load_frame_tiles(g);
    }
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(charged_spin_wheel_core_begin) {
    start_anim(g, 0x0Bu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void spawn_piece(Game *g) {
    uint16_t piece = g->x;
    add_ram8(g, piece + OBJ_ACTIVE, 1);
    set_ram8(g, piece + OBJ_TYPE, PIECE_TYPE);
    set_ram8(g, piece + OBJ_PARAM, obj8(g, OBJ_PIECE));
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    g->y = (uint16_t)((uint8_t)(obj8(g, OBJ_PIECE) * 8u) - 8u);
    set_ram16(g, piece + OBJ_X, (uint16_t)(rom16(g, CHARGED_SPIN_WHEEL_SPLIT_DATA + g->y) + obj16(g, OBJ_X)));
    set_ram16(g, piece + OBJ_Y, (uint16_t)(rom16(g, CHARGED_SPIN_WHEEL_SPLIT_DATA_2 + g->y) + obj16(g, OBJ_Y)));
    set_ram16(g, piece + OBJ_X_SPEED, rom16(g, CHARGED_SPIN_WHEEL_SPLIT_X_SPEED + g->y));
    set_ram16(g, piece + OBJ_Y_SPEED, rom16(g, CHARGED_SPIN_WHEEL_SPLIT_Y_SPEED + g->y));
    set_ram16(g, piece + OBJ_SUB_STATE, 0u);
    set_ram16(g, piece + OBJ_OWNER, g->dp);
}

ROUTINE(charged_spin_wheel_split) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) != 0u) {
        set_obj8(g, OBJ_PIECE, PIECES);
        do {
            find_shot_slot(g);
            if (g->z) {
                spawn_piece(g);
            }
            g->x &= 0xFFu;
            g->y &= 0xFFu;
            add_obj8(g, OBJ_PIECE, -1);
        } while (obj8(g, OBJ_PIECE) != 0u);
        set_obj8(g, OBJ_PIECE, PIECES);
        set_obj8(g, OBJ_STEP, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(charged_spin_wheel_core_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) < 0x80u) {
        draw_on_screen(g);
    } else {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(charged_spin_wheel_wait_shots) {
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) < 2u) {
        set_obj8(g, OBJ_STATE, 8u);
    }
}

ROUTINE(charged_spin_wheel_core) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: charged_spin_wheel_core_begin(g); break;
    case 2u: charged_spin_wheel_split(g); break;
    case 4u: charged_spin_wheel_core_end(g); break;
    case 6u: charged_spin_wheel_wait_shots(g); break;
    default: break;
    }
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(charged_spin_wheel_piece_fly) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(charged_spin_wheel_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 8u);
        return;
    }
    set_obj8(g, OBJ_STEP, obj8(g, OBJ_KEPT_STEP));
    g->x = obj8(g, OBJ_KEPT_SUB_STATE);
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
    switch (g->x) {
    case 0u: charged_spin_wheel_core(g); break;
    case 2u: charged_spin_wheel_piece_fly(g); break;
    default: break;
    }
    set_obj8(g, OBJ_KEPT_SUB_STATE, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, OBJ_KEPT_STEP, obj8(g, OBJ_STEP));
}

ROUTINE(charged_spin_wheel_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    }
    remove_enemy(g);
}

ROUTINE(update_charged_spin_wheel_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_spin_wheel_start(g); break;
    case 0x02u:
    case 0x06u: charged_spin_wheel_run(g); break;
    case 0x04u:
    case 0x08u: charged_spin_wheel_remove(g); break;
    default: break;
    }
}
