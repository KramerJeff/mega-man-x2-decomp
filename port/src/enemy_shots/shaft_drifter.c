#include "common.h"

ROUTINE(update_shaft_drifter) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: shaft_drifter_start(g); break;
    case 2u: shaft_drifter_run(g); break;
    default: break;
    }
}

ROUTINE(shaft_drifter_start) {
    random(g);
    set_obj16(g, OBJ_Y_ACCEL, (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0x003Fu) + 0x0180u));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if ((obj16(g, OBJ_PARAM) & 0x0080u) == 0u) {
        uint16_t pull = negate16((uint16_t)(obj16(g, OBJ_Y_ACCEL) * 2u));
        set_obj16(g, OBJ_Y_ACCEL, pull);
        set_obj16(g, OBJ_Y_SPEED, pull);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)SHAFT_DRIFTER_START_HITBOX);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 58u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 58u));
    set_obj8(g, OBJ_SPRITE_SET, 0x3Bu);
    start_anim(g, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(shaft_drifter_run) {
    floating_scrap_check_pull(g);
    floating_scrap_change_speed(g);
    move_object_y(g);
    floating_scrap_check_range(g);
    if (!g->c) {
        take_shot_hits(g);
        if (g->z) {
            draw_on_screen(g);
            return;
        }
        spawn_explosion(g);
    }
    remove_object(g);
}
