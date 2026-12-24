#include "common.h"

#define ITEMS_FIRST 0x1518u
#define ITEMS_END 0x1818u
#define ITEM_SIZE 0x30u

ROUTINE(compare_player_to_action_line) {
    g->x = obj8(g, OBJ_PARAM);
    g->x = table16(g, COMPARE_PLAYER_TO_ACTION_LINE_DATA, g->x) & 0xFFu;
    g->n = negative16((uint32_t)ram16(g, WRAM_PLAYER_ACTIVE + g->x) - obj16(g, g->x));
}

static void place_camera(Game *g, uint32_t at, uint32_t last, uint16_t value) {
    set_ram16(g, at, value);
    set_ram16(g, last, value);
}

ROUTINE(action_loop_stage_back) {
    set_ram16(g, 0x0000u, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, 0x0002u, ram16(g, WRAM_CAMERA_Y));
    place_camera(g, WRAM_CAMERA_X, WRAM_CAMERA_LAST_X, 0x0100u);
    place_camera(g, WRAM_CAMERA_TARGET_MIN_X, WRAM_CAMERA_TARGET_MAX_X, 0x0100u);
    place_camera(g, WRAM_CAMERA_MIN_X, WRAM_CAMERA_MAX_X, 0x0100u);
    place_camera(g, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_Y, 0x0800u);
    place_camera(g, WRAM_BACK_LAYER_Y, WRAM_BACK_LAYER_LAST_Y, 0x0380u);
    place_camera(g, WRAM_BACK_LAYER_X, WRAM_BACK_LAYER_LAST_X, 0x0080u);
    place_camera(g, WRAM_PLAYER_X, WRAM_PLAYER_LAST_X,
                 (uint16_t)((ram16(g, WRAM_PLAYER_X) - ram16(g, 0x0000u)) | 0x0100u));
    place_camera(g, WRAM_PLAYER_Y, WRAM_PLAYER_LAST_Y,
                 (uint16_t)((ram16(g, WRAM_PLAYER_Y) - ram16(g, 0x0002u)) | 0x0800u));
    for (uint16_t slot = 0x10D8u; slot < 0x1318u; slot = (uint16_t)(slot + 0x40u)) {
        place_camera(g, slot + OBJ_X, slot + OBJ_LAST_X,
                     (uint16_t)(ram16(g, slot + OBJ_X) - ram16(g, 0x0000u) + 0x0100u));
        place_camera(g, slot + OBJ_Y, slot + OBJ_LAST_Y,
                     (uint16_t)(ram16(g, slot + OBJ_Y) - ram16(g, 0x0002u) + 0x0800u));
    }
    for (uint16_t slot = 0x0B48u; slot < 0x0CC8u; slot = (uint16_t)(slot + 0x20u)) {
        place_camera(g, slot + OBJ_X, slot + OBJ_LAST_X,
                     (uint16_t)((ram16(g, slot + OBJ_X) - ram16(g, 0x0000u)) | 0x0100u));
        place_camera(g, slot + OBJ_Y, slot + OBJ_LAST_Y,
                     (uint16_t)((ram16(g, slot + OBJ_Y) - ram16(g, 0x0002u)) | 0x0800u));
    }
    g->x = 0xC8u;
    g->y &= 0xFFu;
}

static void set_blend(Game *g, uint8_t main_layers, uint8_t sub_layers, uint8_t select, uint8_t math) {
    narrow_index(g);
    set_ram8(g, WRAM_MAIN_LAYERS, main_layers);
    set_ram8(g, WRAM_SUB_LAYERS, sub_layers);
    set_ram8(g, WRAM_COLOUR_SELECT, select);
    set_ram8(g, WRAM_COLOUR_MATH, math);
}

ROUTINE(action_line_nothing) {
    (void)g;
}

ROUTINE(action_colour_math_on) {
    set_blend(g, 0x13u, 0x10u, 0x02u, 0x4Bu);
}

ROUTINE(action_colour_math_off) {
    set_blend(g, 0x17u, 0u, 0u, 0u);
}

ROUTINE(action_layer_blend_on) {
    set_blend(g, 0x17u, 0x15u, 0x02u, 0x7Fu);
}

ROUTINE(action_layer_blend_off) {
    narrow_index(g);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
}

static bool is_item(Game *g, uint16_t slot, uint8_t type) {
    return ram16(g, slot + OBJ_ACTIVE) != 0u && ram8(g, slot + OBJ_TYPE) == type;
}

static void remove_items(Game *g, uint8_t type) {
    for (uint16_t slot = ITEMS_FIRST; slot < ITEMS_END; slot = (uint16_t)(slot + ITEM_SIZE)) {
        if (is_item(g, slot, type)) {
            set_ram16(g, slot + OBJ_ACTIVE, 0u);
            set_ram16(g, slot + OBJ_SUB_STATE, 0u);
        }
    }
    g->x = ITEMS_END;
}

static void spawn_items(Game *g, uint8_t type, uint16_t last, uint32_t params) {
    for (uint16_t slot = ITEMS_FIRST; slot < ITEMS_END; slot = (uint16_t)(slot + ITEM_SIZE)) {
        if (is_item(g, slot, type)) {
            g->x = slot;
            return;
        }
    }
    for (g->y = last; !(g->y & 0x80u); g->y = (g->y - 1u) & 0xFFu) {
        find_item_slot(g);
        if (!g->z) {
            break;
        }
        count_slot(g, g->x, type);
        uint8_t param = (uint8_t)g->y;
        if (params != 0u) {
            param = table8(g, params, g->y);
        } else if (type == 0x0Eu && param >= 6u) {
            param |= 0x80u;
        }
        set_slot8(g, g->x, OBJ_PARAM, param);
    }
}

ROUTINE(action_remove_item_0e) {
    remove_items(g, 0x0Eu);
}

ROUTINE(action_spawn_item_0e) {
    spawn_items(g, 0x0Eu, 9u, 0u);
}

ROUTINE(action_spawn_item_0f) {
    spawn_items(g, 0x0Fu, 0x0Bu, 0u);
}

ROUTINE(action_remove_item_0f) {
    remove_items(g, 0x0Fu);
}

ROUTINE(action_spawn_item_13) {
    spawn_items(g, 0x13u, 6u, ACTION_SPAWN_ITEM_13_PARAM);
}

ROUTINE(action_remove_item_13) {
    remove_items(g, 0x13u);
}

ROUTINE(action_spawn_item_14) {
    spawn_items(g, 0x14u, 2u, ACTION_SPAWN_ITEM_14_PARAM);
}

ROUTINE(action_remove_item_14) {
    remove_items(g, 0x14u);
}

static void act(Game *g, uint16_t entry) {
    switch (entry) {
    case 1u: action_colour_math_on(g); break;
    case 2u: action_colour_math_off(g); break;
    case 3u: action_remove_item_0e(g); break;
    case 4u: action_spawn_item_0e(g); break;
    case 5u: action_remove_item_0f(g); break;
    case 6u: action_spawn_item_0f(g); break;
    case 7u: action_remove_item_13(g); break;
    case 8u: action_spawn_item_13(g); break;
    case 9u: action_remove_item_14(g); break;
    case 10u: action_spawn_item_14(g); break;
    case 11u: action_layer_blend_on(g); break;
    case 12u: action_loop_stage_back(g); break;
    case 13u: action_colour_math_off(g); break;
    case 14u: action_colour_math_on(g); break;
    case 15u: action_spawn_item_0e(g); break;
    case 16u: action_remove_item_0e(g); break;
    case 17u: action_spawn_item_0f(g); break;
    case 18u: action_remove_item_0f(g); break;
    case 19u: action_spawn_item_13(g); break;
    case 20u: action_remove_item_13(g); break;
    case 21u: action_spawn_item_14(g); break;
    case 22u: action_remove_item_14(g); break;
    case 23u: action_layer_blend_off(g); break;
    default: break;
    }
}

ROUTINE(action_line_before) {
    compare_player_to_action_line(g);
    if (g->n) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        act(g, g->x / 2u);
    }
}

ROUTINE(action_line_after) {
    compare_player_to_action_line(g);
    if (!g->n) {
        set_obj16(g, OBJ_SUB_STATE, 0u);
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        act(g, (uint16_t)(12u + g->x / 2u));
    }
}

ROUTINE(action_line_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: action_line_before(g); break;
    case 2u: action_line_after(g); break;
    default: break;
    }
}

ROUTINE(action_line_start) {
    g->x = 2u;
    set_obj8(g, OBJ_STATE, 2u);
    compare_player_to_action_line(g);
    if (g->n) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    action_line_run(g);
}

ROUTINE(update_action_line) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: action_line_start(g); break;
    case 2u: action_line_run(g); break;
    default: break;
    }
    remove_if_far(g);
}
