#include "common.h"

ROUTINE(update_charge_sparkle) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_SPRITE_SET, 0x6Fu);
        set_obj8(g, OBJ_ATTR, 0u);
        set_obj8(g, OBJ_GROUP, 0u);
        start_anim(g, 0x00u);
    }
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || ram8(g, WRAM_PLAYER_CHARGE_STATE) < 4u) {
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) & ~1u));
        remove_object(g);
        return;
    }
    uint8_t time = ram8(g, WRAM_PLAYER_CHARGE_TIME);
    if (time == 0x50u) {
        set_obj8(g, OBJ_SPRITE_SET, 0x70u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) | 0x04u);
    } else if ((ram8(g, WRAM_ARMOUR) & 0x02u) != 0u && time == 0x8Cu) {
        set_obj8(g, OBJ_SPRITE_SET, 0x71u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) | 0x06u);
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | obj8(g, OBJ_GROUP)));
    step_anim(g);
    draw_on_screen(g);
}
