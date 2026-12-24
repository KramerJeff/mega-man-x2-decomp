#include "common.h"

ROUTINE(update_mech_scrap_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_scrap_shot_start(g); break;
    case 2u: mech_scrap_shot_fly(g); break;
    case 4u: mech_scrap_shot_bounced(g); break;
    default: break;
    }
}

ROUTINE(mech_scrap_shot_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 18u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 18u) | obj8(g, OBJ_PARAM)));
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_PARAM) & 0x40u) != 0u ? 0x0380u : 0xFC80u);
    set_obj16(g, OBJ_Y_SPEED, 0xFFD0u);
    g->x &= 0xFFu;
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x14u);
    random(g);
    g->x = g->a & 0x06u;
    set_obj16(g, OBJ_HITBOX, rom16(g, MECH_SCRAP_SHOT_START_HITBOX + g->x));
    g->x >>= 1;
    start_anim(g, rom8(g, MECH_SCRAP_SHOT_START_DATA + g->x));
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    set_obj8(g, OBJ_STATE, 2u);
    mech_scrap_shot_fly(g);
}

static void turn_back(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_scrap_shot_fly) {
    bool struck;
    switch (ram8(g, WRAM_SCENE_VARS)) {
    case 1u: move_rise(g); break;
    case 2u: move_fall(g); break;
    default: move_object(g); break;
    }
    step_anim(g);
    probe_terrain_long(g);
    struck = (uint8_t)g->a == 0x3Bu;
    if (!struck) {
        hurt_player_on_touch(g);
        struck = !g->z;
    }
    if (struck) {
        turn_back(g);
    } else {
        take_shot_hits(g);
        if (!g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            spawn_explosion(g);
            remove_enemy(g);
            return;
        }
    }
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(mech_scrap_shot_bounced) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: mech_scrap_shot_bounce_start(g); break;
    case 2u: mech_scrap_shot_bounce_fall(g); break;
    default: break;
    }
}

ROUTINE(mech_scrap_shot_bounce_start) {
    uint16_t back;
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    back = negate16(obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_X_SPEED, (uint16_t)((back >> 1) | (back & 0x8000u)));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    mech_scrap_shot_bounce_fall(g);
}

ROUTINE(mech_scrap_shot_bounce_fall) {
    move_fall(g);
    step_anim(g);
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        draw_on_screen(g);
    }
}
