#include "common.h"

#define CARRIER_TIMER OBJ_DAMAGE
#define CARRIER_ARM OBJ_HEALTH
#define CARRIER_ARM_SIDE OBJ_PROBE_X

ROUTINE(update_arm_carrier) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: arm_carrier_start(g); break;
    case 2u: arm_carrier_run(g); break;
    case 4u: arm_carrier_remove(g); break;
    default: break;
    }
}

ROUTINE(arm_carrier_start) {
    set_obj16(g, OBJ_X_SPEED, 0x0400u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 22u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 22u));
    set_obj8(g, OBJ_SPRITE_SET, 0x16u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(arm_carrier_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: arm_carrier_cross(g); break;
    case 2u: arm_carrier_wait(g); break;
    case 4u: arm_carrier_drop(g); break;
    default: break;
    }
    move_object(g);
    uint16_t arm = obj16(g, CARRIER_ARM);
    if (arm != 0u) {
        uint16_t offset = (uint16_t)((uint16_t)(obj8(g, CARRIER_ARM_SIDE) - 1u) << 2);
        set_slot16(g, arm, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + rom16(g, ARM_CARRIER_RUN_DATA + offset)));
        set_slot16(g, arm, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + rom16(g, ARM_CARRIER_RUN_DATA_2 + offset)));
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(arm_carrier_cross) {
    if (obj16(g, OBJ_X) >= rom16(g, ARM_CARRIER_CROSS_DATA + obj8(g, OBJ_PARAM))) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, CARRIER_TIMER, 0x14u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(arm_carrier_wait) {
    add_obj8(g, CARRIER_TIMER, -1);
    if (obj8(g, CARRIER_TIMER) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(arm_carrier_drop) {
    if (obj16(g, OBJ_Y) >= 0x0400u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(arm_carrier_remove) {
    uint16_t arm = obj16(g, CARRIER_ARM);
    if (arm != 0u) {
        for (uint32_t i = 0u; i < 4u; i++) {
            set_slot8(g, arm, i, 0u);
        }
    }
    remove_object(g);
}
