#include "common.h"

#define ARM_OWNER OBJ_Y_ACCEL
#define OWNER_PHASE 0x01u
#define OWNER_STEP 0x03u
#define OWNER_HELD 0x38u
#define OWNER_BLOWN 0x3Au

static uint8_t owner8(Game *g, uint32_t field) {
    g->x = obj16(g, ARM_OWNER);
    return slot8(g, g->x, field);
}

static void narrow(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(installer_arm_segment_extend) {
    if (owner8(g, OWNER_HELD) == 0u) {
        if (owner8(g, OWNER_PHASE) == 4u || owner8(g, OWNER_STEP) != obj8(g, OBJ_STEP)) {
            narrow(g);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        narrow(g);
        move_object(g);
        step_anim(g);
    }
    narrow(g);
}

ROUTINE(installer_arm_segment_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 2u);
    start_anim(g, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_a8(g, obj8(g, OBJ_X));
    installer_arm_segment_extend(g);
}

ROUTINE(installer_arm_segment_hold) {
    uint8_t phase = owner8(g, OWNER_PHASE);
    narrow(g);
    if (phase == 6u) {
        start_anim(g, 9u);
        set_obj8(g, OBJ_STATE, 6u);
    }
    step_anim(g);
}

ROUTINE(installer_arm_segment_wait) {
    uint8_t step = owner8(g, OWNER_STEP);
    narrow(g);
    if (step == obj8(g, OBJ_STEP)) {
        g->x = obj8(g, OBJ_PARAM);
        set_obj8(g, OBJ_X_SPEED, table8(g, INSTALLER_ARM_SEGMENT_WAIT_X_SPEED, g->x));
        set_obj8(g, OBJ_X_SPEED + 1u, table8(g, INSTALLER_ARM_SEGMENT_WAIT_X_SPEED_2, g->x));
        set_obj8(g, OBJ_STATE, 8u);
    }
    step_anim(g);
}

ROUTINE(installer_arm_segment_push) {
    if (owner8(g, OWNER_STEP) == obj8(g, OBJ_STEP)) {
        uint8_t held = owner8(g, OWNER_HELD);
        narrow(g);
        if (held == 0u) {
            move_object(g);
            step_anim(g);
        }
        return;
    }
    narrow(g);
    remove_object(g);
}

ROUTINE(installer_arm_segment_explode) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
    }
}

ROUTINE(update_installer_arm_segment) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: installer_arm_segment_start(g); break;
    case 2u: installer_arm_segment_extend(g); break;
    case 4u: installer_arm_segment_hold(g); break;
    case 6u: installer_arm_segment_wait(g); break;
    case 8u: installer_arm_segment_push(g); break;
    case 10u: installer_arm_segment_explode(g); break;
    default: break;
    }
    if (obj8(g, OBJ_ACTIVE) != 0u) {
        g->x = obj16(g, ARM_OWNER);
        if (slot8(g, g->x, 0u) != 0u) {
            if (slot8(g, g->x, OWNER_BLOWN) == obj8(g, OBJ_STEP)) {
                narrow(g);
                play_sound_here(g, 0x23u);
                start_anim(g, 0x0Cu);
                set_obj8(g, OBJ_STATE, 0x0Au);
            }
            narrow(g);
            draw_on_screen(g);
            return;
        }
    }
    narrow(g);
    remove_object(g);
}
