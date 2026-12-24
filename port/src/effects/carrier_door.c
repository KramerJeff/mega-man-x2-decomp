#include "common.h"

#define DOOR_CARRIER OBJ_X_SPEED
#define DOOR_SEEN_STAGE OBJ_Y_SPEED
#define DOOR_SHOWN (OBJ_Y_SPEED + 1u)
#define CARRIER_STAGE 0x2Bu

ROUTINE(carrier_door_wait) {
    g->x = obj16(g, DOOR_CARRIER);
    if (slot8(g, g->x, CARRIER_STAGE) != obj8(g, DOOR_SEEN_STAGE)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(carrier_door_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 32u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 32u) & 0xCFu);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, DOOR_SEEN_STAGE, 0u);
    set_obj8(g, DOOR_SHOWN, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x21u);
    start_anim(g, 0u);
    carrier_door_wait(g);
}

ROUTINE(carrier_door_animate) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        if (obj8(g, DOOR_SHOWN) == 2u) {
            set_obj8(g, OBJ_STATE, 6u);
            return;
        }
        add_obj8(g, DOOR_SHOWN, 1);
        g->x = obj8(g, DOOR_SHOWN);
        start_anim(g, mem8(g, 0x060000u | ((CARRIER_DOOR_ANIMATE_DATA + g->x) & 0xFFFFu)));
        g->x = obj16(g, DOOR_CARRIER);
        set_obj8(g, DOOR_SEEN_STAGE, slot8(g, g->x, CARRIER_STAGE));
        set_obj8(g, OBJ_STATE, 2u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    step_anim(g);
}

ROUTINE(carrier_door_remove) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    remove_object(g);
}

ROUTINE(update_carrier_door) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: carrier_door_start(g); break;
    case 2u: carrier_door_wait(g); break;
    case 4u: carrier_door_animate(g); break;
    case 6u: carrier_door_remove(g); break;
    default: break;
    }
    uint16_t carrier = obj16(g, DOOR_CARRIER);
    g->x = carrier;
    g->y &= 0xFFu;
    if (slot16(g, carrier, 0u) != 0u) {
        set_obj16(g, OBJ_X, slot16(g, carrier, 5u));
        set_obj16(g, OBJ_Y, (uint16_t)(slot16(g, carrier, 8u) - 0x1Cu));
        g->x &= 0xFFu;
        draw_on_screen(g);
        return;
    }
    g->x &= 0xFFu;
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    remove_object(g);
}
