#include "water_common.h"

#define SPLASH_FLIES 0x02u

ROUTINE(get_water_tile_at_splash) {
    water_tile_below(g, 3u);
}

static void show_or_remove(Game *g) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
    }
}

static void fly(Game *g) {
    move_object(g);
    get_water_tile_at_splash(g);
    uint8_t tile = (uint8_t)g->a;
    if (tile != WATER_SURFACE_TILE && tile != WATER_TILE) {
        uint16_t level = ram16(g, WRAM_WATER_LEVEL);
        if (level == 0u || level >= obj16(g, OBJ_Y)) {
            remove_object(g);
            return;
        }
    }
    show_or_remove(g);
}

ROUTINE(update_water_splash) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 24u));
        set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 24u));
        set_obj8(g, OBJ_SPRITE_SET, 0x1Au);
        start_anim(g, obj8(g, OBJ_PARAM) & 0x7Fu);
        set_obj8(g, OBJ_LAYER, 0u);
        uint8_t kind = obj8(g, OBJ_PARAM);
        if (kind & SPLASH_FLIES) {
            set_obj8(g, OBJ_Y_ACCEL, 0u);
            set_obj8(g, OBJ_X_ACCEL, 0u);
            uint16_t speed = 0x00C0u;
            if (!(kind & 0x80u)) {
                speed = (kind & 1u) ? 0x0140u : 0x0200u;
            }
            set_obj16(g, OBJ_Y_SPEED, speed);
            set_obj16(g, OBJ_X_SPEED, 0u);
            fly(g);
            return;
        }
    }
    step_anim(g);
    if (obj8(g, OBJ_PARAM) & SPLASH_FLIES) {
        fly(g);
        return;
    }
    if (ram16(g, WRAM_WATER_LEVEL) != 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_WATER_LEVEL));
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_ANIM_FLAGS, 0u);
        remove_object(g);
        return;
    }
    show_or_remove(g);
}
