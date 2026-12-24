#include "common.h"

#define TRAIL_COUNT 0x35u
#define SHOT_BOUNCES 0x37u
#define TRAIL_TIMER 0x38u

ROUTINE(update_refleczer_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: refleczer_shot_grow(g); break;
    case 2u: refleczer_shot_run(g); break;
    case 4u: refleczer_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(refleczer_shot_grow) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: refleczer_shot_grow_start(g); break;
    case 2u: refleczer_shot_grow_wait(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(refleczer_shot_grow_start) {
    set_power(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, SHOT_BOUNCES, 0u);
    set_obj8(g, TRAIL_TIMER, 2u);
    set_obj8(g, OBJ_VISIBLE, 2u);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(refleczer_shot_grow_wait) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 4u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)REFLECZER_SHOT_GROW_WAIT_HITBOX);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(refleczer_shot_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    refleczer_shot_bounce(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(refleczer_shot_bounce) {
    uint16_t touch;
    move_object(g);
    spawn_refleczer_shot_trail(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        return;
    }
    add_obj8(g, SHOT_BOUNCES, 1);
    if (obj8(g, SHOT_BOUNCES) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    touch = obj16(g, OBJ_TERRAIN_TOUCH);
    if (touch & 0x000Cu) {
        set_obj16(g, OBJ_Y_SPEED, negate16(obj16(g, OBJ_Y_SPEED)));
    } else if (touch & 0x0003u) {
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    }
    play_sound_here(g, 0x2Eu);
}

ROUTINE(spawn_refleczer_shot_trail) {
    add_obj8(g, TRAIL_TIMER, -1);
    if (obj8(g, TRAIL_TIMER) != 0u) {
        return;
    }
    set_obj8(g, TRAIL_TIMER, 2u);
    if (obj8(g, TRAIL_COUNT) == 6u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, TRAIL_COUNT, 1);
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x10u);
        set_ram8(g, g->x + OBJ_PARAM, 0x24u);
        set_ram8(g, g->x + OBJ_SUB_STATE, 0x18u);
        set_ram8(g, g->x + OBJ_STEP, 0u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(refleczer_shot_remove) {
    remove_enemy(g);
}
