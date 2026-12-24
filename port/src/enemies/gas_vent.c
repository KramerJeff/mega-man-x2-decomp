#include "helpers.h"

#define VENT_LIT 0x33u
#define VENT_TIMER 0x34u
#define TOUCHER_BURNING 0x3Bu

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
}

ROUTINE(update_gas_vent) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: gas_vent_start(g); break;
    case 2u: gas_vent_run(g); break;
    case 4u: flame_vent_remove(g); break;
    default: break;
    }
}

ROUTINE(gas_vent_start) {
    flame_vent_init(g);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GAS_VENT_START_HITBOX);
    set_obj8(g, VENT_TIMER, 0x1Eu);
    set_obj8(g, VENT_LIT, 0u);
}

ROUTINE(gas_vent_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, VENT_LIT)) {
    case 0u: gas_vent_unlit(g); break;
    case 2u: gas_vent_lit(g); break;
    default: break;
    }
}

ROUTINE(gas_vent_unlit) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gas_vent_wait(g); break;
    case 2u: gas_vent_leak(g); break;
    default: break;
    }
}

ROUTINE(gas_vent_wait) {
    add_obj8(g, VENT_TIMER, -1);
    if (obj8(g, VENT_TIMER) == 0u) {
        set_obj8(g, VENT_TIMER, 0xF0u);
        start_anim(g, 0u);
        set_phase(g, 2u);
    }
}

static void look_for_flame(Game *g) {
    uint16_t toucher;
    touch_enemies(g);
    if (g->z || (uint8_t)g->a != 0x1Fu) {
        return;
    }
    toucher = ram16(g, 0x0000u);
    if (mem8(g, 0x060000u + toucher + TOUCHER_BURNING) != 0u) {
        play_sound_here(g, 0x5Fu);
        set_obj8(g, VENT_LIT, 2u);
        set_phase(g, 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(gas_vent_leak) {
    add_obj8(g, VENT_TIMER, -1);
    if (obj8(g, VENT_TIMER) == 0u) {
        set_obj8(g, VENT_TIMER, 0x78u);
        set_phase(g, 0u);
        return;
    }
    look_for_flame(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) == 0u) {
        step_anim(g);
        draw_on_screen(g);
    }
}

ROUTINE(gas_vent_lit) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gas_vent_light(g); break;
    case 2u: gas_vent_burn(g); break;
    case 4u: gas_vent_die_down(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(gas_vent_light) {
    set_obj8(g, VENT_TIMER, 0x5Au);
    start_anim(g, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GAS_VENT_LIGHT_HITBOX);
    set_phase(g, 2u);
    hurt_player_on_touch(g);
}

ROUTINE(gas_vent_burn) {
    step_anim(g);
    flame_vent_play_sound(g);
    add_obj8(g, VENT_TIMER, -1);
    if (obj8(g, VENT_TIMER) == 0u) {
        start_anim(g, 2u);
        set_phase(g, 4u);
    }
    hurt_player_on_touch(g);
}

ROUTINE(gas_vent_die_down) {
    step_anim(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        hurt_player_on_touch(g);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)GAS_VENT_START_HITBOX);
    set_obj8(g, VENT_LIT, 0u);
    set_obj8(g, VENT_TIMER, 0x78u);
    set_phase(g, 0u);
}

ROUTINE(flame_vent_remove) {
    remove_and_respawn(g);
}
