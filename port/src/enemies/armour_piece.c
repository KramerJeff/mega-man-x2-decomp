#include "helpers.h"

#define PIECE_ATTR 0x34u

static void select_group(Game *g) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
}

static void give_piece(Game *g) {
    select_group(g);
    switch (g->x) {
    case 0u: armour_give_helmet(g); break;
    case 2u: armour_give_arm_or_uppercut(g); break;
    case 4u: armour_give_body(g); break;
    case 6u: armour_give_legs(g); break;
    default: break;
    }
}

ROUTINE(update_armour_piece) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: armour_piece_start(g); break;
    case 2u: armour_piece_run(g); break;
    case 4u: armour_piece_remove(g); break;
    default: break;
    }
}

ROUTINE(armour_piece_start) {
    uint8_t attr;
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    select_group(g);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, ARMOUR_PIECE_START_SPRITE_SET + g->x));
    set_obj8(g, OBJ_GROUP, 0x98u);
    g->x = rom8(g, ARMOUR_PIECE_START_GROUP + g->x);
    attr = (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | ram8(g, WRAM_SPRITE_SET_ATTR + g->x) | 0x30u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, PIECE_ATTR, attr);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + 0xFFC0u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_TILE_SET, rom16(g, ARMOUR_PIECE_START_TILE_SET + (uint8_t)(obj8(g, OBJ_PARAM) * 2u)));
}

ROUTINE(armour_piece_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, PIECE_ATTR));
    armour_piece_land(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 1u) {
        select_group(g);
        set_obj8(g, OBJ_GROUP, rom8(g, ARMOUR_PIECE_START_GROUP + g->x));
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(armour_piece_land) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        if (obj8(g, OBJ_STEP) == 0u) {
            play_sound_here(g, 0x2Bu);
        }
        start_anim(g, obj8(g, OBJ_STEP));
        return;
    }
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        g->x = obj8(g, OBJ_PARAM);
        set_ram8(g, WRAM_ARMOUR, (uint8_t)(ram8(g, WRAM_ARMOUR) | rom8(g, ARMOUR_PIECE_LAND_DATA + g->x)));
        give_piece(g);
    }
}

ROUTINE(armour_piece_remove) {
    remove_object(g);
}

ROUTINE(armour_give_helmet) {
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, 0x18u);
    set_ram8(g, 0x1FCDu, 0xFFu);
}

ROUTINE(armour_give_arm_or_uppercut) {
    if (ram8(g, WRAM_STAGE) == 0x0Bu) {
        set_ram8(g, WRAM_UPPERCUT, (uint8_t)(ram8(g, WRAM_UPPERCUT) | 0x80u));
        return;
    }
    add_ram8(g, 0x0AE8u, 1);
    set_ram8(g, 0x0AF2u, 0u);
    set_ram8(g, 0x0AF3u, 0u);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0AF8u, 0x5Du);
}

ROUTINE(armour_give_body) {
    add_ram8(g, 0x0B08u, 1);
    set_ram8(g, 0x0B12u, 0u);
    set_ram8(g, 0x0B13u, 1u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B18u, 0x5Du);
    set_ram8(g, WRAM_GIGA_ENERGY + 1u, (uint8_t)(ram8(g, WRAM_GIGA_ENERGY + 1u) | 0xFFu));
}

ROUTINE(armour_give_legs) {
    add_ram8(g, 0x0B28u, 1);
    set_ram8(g, 0x0B32u, 0u);
    set_ram8(g, 0x0B33u, 2u);
    set_ram8(g, 0x0B29u, 0u);
    set_ram8(g, 0x0B38u, 0x5Du);
}
