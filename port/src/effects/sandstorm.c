#include "common.h"

ROUTINE(update_sandstorm) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
        set_ram8(g, WRAM_COLOUR_SELECT, 2u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x44u);
        set_obj16(g, OBJ_X, 0u);
        set_obj16(g, OBJ_Y, 0u);
        set_obj16(g, OBJ_X_SPEED, 0x0400u);
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_a8(g, 0x21u);
        set_palette_script(g);
    }
    g->x = ram8(g, WRAM_SCENE_VARS);
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    if (g->x != 0u || player >= 0x1CE0u) {
        g->x = 0x13u;
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        remove_object(g);
        return;
    }
    if (player < 0x05C0u) {
        remove_and_respawn(g);
        return;
    }
    g->x = player >= 0x0A00u && player < 0x14C0u ? 0x17u : 0x13u;
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)g->x);
    move_object(g);
    set_ram8(g, WRAM_BG3_X, obj8(g, OBJ_X));
    set_ram8(g, WRAM_BG3_Y, obj8(g, OBJ_Y));
    if (!(ram8(g, WRAM_MAIN_LAYERS) & 4u)) {
        return;
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 0x7Fu)) {
        play_sound_centred(g, 0x74u);
    }
    step_palette_script(g);
}
