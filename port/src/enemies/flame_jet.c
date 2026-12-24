#include "helpers.h"

ROUTINE(update_flame_jet) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: flame_jet_start(g); break;
    case 2u: flame_jet_run(g); break;
    case 4u: flame_vent_remove(g); break;
    default: break;
    }
}

ROUTINE(flame_jet_start) {
    flame_vent_init(g);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GAS_VENT_LIGHT_HITBOX);
    start_anim(g, 1u);
}

ROUTINE(flame_jet_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_anim(g);
    flame_vent_play_sound(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(flame_vent_init) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xBFu) | obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(flame_vent_play_sound) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) {
        play_sound_here(g, 0x38u);
        set_obj8(g, OBJ_FRAME_FLAGS, 0u);
    }
}
