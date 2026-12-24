#include "common.h"

ROUTINE(ride_chaser_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_speed_by_facing(g, 0x0800u);
    set_hitbox(g, RIDE_CHASER_SHOT_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x22u);
    start_anim(g, 0x21u);
    draw_on_screen(g);
}

ROUTINE(ride_chaser_shot_appear) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x1Eu);
    }
    step_anim(g);
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, owner + OBJ_X) - ram16(g, owner + OBJ_LAST_X) + obj16(g, OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, owner + OBJ_Y) - ram16(g, owner + OBJ_LAST_Y) + obj16(g, OBJ_Y)));
}

ROUTINE(ride_chaser_shot_fly) {
    move_object_x(g);
    step_anim(g);
}

ROUTINE(ride_chaser_shot_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: ride_chaser_shot_appear(g); break;
    case 2u: ride_chaser_shot_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(ride_chaser_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    ride_chaser_shot_run(g);
}

ROUTINE(ride_chaser_shot_hit) {
    add_obj8(g, OBJ_INVULNERABLE, 1);
    spawn_hit_spark(g);
    remove_enemy(g);
}

ROUTINE(update_ride_chaser_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ride_chaser_shot_start(g); break;
    case 2u: ride_chaser_shot_run(g); break;
    case 4u:
    case 8u: ride_chaser_shot_hit(g); break;
    case 6u: ride_chaser_shot_pierce(g); break;
    default: break;
    }
}
