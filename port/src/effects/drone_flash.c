#include "common.h"

#define FLASH_ANIM OBJ_X_SPEED
#define FLASH_TIME OBJ_Y_SPEED

static void set_up(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 112u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 112u)));
    set_obj8(g, OBJ_GROUP, 0x70u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x63u);
}

ROUTINE(drone_flash_a_run) {
    add_obj8(g, FLASH_TIME, -1);
    if (obj8(g, FLASH_TIME) & 0x80u) {
        remove_object(g);
    } else if (obj8(g, FLASH_TIME) & 1u) {
        add_obj8(g, OBJ_LAYER, 2);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(drone_flash_a_start) {
    set_up(g);
    start_anim(g, obj8(g, FLASH_ANIM));
    set_obj8(g, FLASH_TIME, 6u);
    drone_flash_a_run(g);
}

ROUTINE(drone_flash_a) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: drone_flash_a_start(g); break;
    case 2u: drone_flash_a_run(g); break;
    default: break;
    }
}

ROUTINE(drone_flash_b_run) {
    add_obj8(g, FLASH_TIME, -1);
    if (obj8(g, FLASH_TIME) == 0u) {
        remove_object(g);
    } else if (!(ram8(g, WRAM_FRAME_COUNTER) & 1u)) {
        add_obj8(g, OBJ_LAYER, 2);
        draw_on_screen(g);
    }
}

ROUTINE(drone_flash_b_start) {
    set_up(g);
    start_anim(g, 5u);
    set_obj8(g, FLASH_TIME, 4u);
    drone_flash_b_run(g);
}

ROUTINE(drone_flash_b) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: drone_flash_b_start(g); break;
    case 2u: drone_flash_b_run(g); break;
    default: break;
    }
}

ROUTINE(update_drone_flash) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: drone_flash_a(g); break;
    case 2u: drone_flash_b(g); break;
    default: break;
    }
}
