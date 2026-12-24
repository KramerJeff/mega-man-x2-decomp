#include "common.h"

#define PARTICLE_OWNER OBJ_SPAWN_FLAG
#define PARTICLE_TIME OBJ_X_ACCEL

static void follow_owner(Game *g) {
    uint16_t owner = obj16(g, PARTICLE_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    narrow_index(g);
}

static bool ended(Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void draw_then_step(Game *g) {
    draw_on_screen(g);
    step_anim(g);
}

static void remove_or_draw_then_step(Game *g) {
    if (ended(g)) {
        remove_object(g);
    } else {
        draw_then_step(g);
    }
}

ROUTINE(particle_once) {
    if (ended(g)) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}

ROUTINE(particle_hold_end) {
    if (!ended(g)) {
        step_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(particle_loop) {
    step_and_draw(g);
}

ROUTINE(particle_hold_end_near) {
    if (!ended(g)) {
        step_anim(g);
    }
    draw_near_screen(g);
}

ROUTINE(particle_on_type_14) {
    uint16_t owner = obj16(g, PARTICLE_OWNER);
    g->x = owner;
    if (slot16(g, owner, 0u) == 0u || slot8(g, owner, 0x0Au) != 0x14u) {
        remove_object(g);
        return;
    }
    follow_owner(g);
    draw_then_step(g);
}

ROUTINE(particle_once_slide_x) {
    if (ended(g)) {
        remove_object(g);
        return;
    }
    move_object_x(g);
    step_and_draw(g);
}

static void switch_or_step(Game *g) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        start_anim(g, obj8(g, OBJ_PARAM) & 0x7Fu);
        set_obj8(g, OBJ_PARAM, 0u);
    } else {
        step_anim(g);
    }
    if (obj8(g, OBJ_STEP) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(particle_switched) {
    switch_or_step(g);
}

ROUTINE(particle_timed) {
    add_obj8(g, PARTICLE_TIME, -1);
    if (obj8(g, PARTICLE_TIME) == 0u) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}

ROUTINE(particle_once_moving) {
    if (ended(g)) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(particle_once_on_owner) {
    follow_owner(g);
    remove_or_draw_then_step(g);
}

ROUTINE(particle_once_with_owner) {
    uint16_t owner = obj16(g, PARTICLE_OWNER);
    uint16_t x = (uint16_t)(slot16(g, owner, 5u) - slot16(g, owner, 0x22u) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, x);
    uint16_t y = (uint16_t)(slot16(g, owner, 8u) - slot16(g, owner, 0x24u) + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y, y);
    narrow_index(g);
    remove_or_draw_then_step(g);
}

ROUTINE(particle_on_owner_until_told) {
    if (obj8(g, OBJ_STEP) != 0u) {
        remove_object(g);
        return;
    }
    follow_owner(g);
    step_and_draw(g);
}

ROUTINE(particle_once_tell_owner) {
    if (ended(g)) {
        uint16_t owner = obj16(g, PARTICLE_OWNER);
        set_slot8(g, owner, 0x35u, (uint8_t)(slot8(g, owner, 0x35u) - 1u));
        g->x = owner & 0xFFu;
        g->y &= 0xFFu;
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(particle_once_on_player) {
    if (ended(g)) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    step_and_draw(g);
}

ROUTINE(particle_moving) {
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(particle_switched_by_owner) {
    g->x = obj16(g, PARTICLE_OWNER);
    if (slot8(g, g->x, 0u) == 0u) {
        remove_object(g);
        return;
    }
    narrow_index(g);
    switch_or_step(g);
}

static void start(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    uint8_t at = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj8(g, OBJ_PARAM, 0u);
    g->y = at;
    uint8_t set = table8(g, UPDATE_PARTICLE_DATA, at);
    g->x = set;
    set_ram8(g, WRAM_SPRITE_SET_TILE + 254u, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    if (!(obj8(g, OBJ_ATTR) & 0x0Eu)) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
        set_obj_bits(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + set) & 0x0Fu);
    }
    set_obj8(g, OBJ_LAYER, table8(g, UPDATE_PARTICLE_LAYER, at));
    set_obj8(g, OBJ_SPRITE_SET, table8(g, UPDATE_PARTICLE_SPRITE_SET, at));
    start_anim(g, table8(g, UPDATE_PARTICLE_DATA_2, at));
}

ROUTINE(update_particle) {
    if (obj8(g, OBJ_STATE) == 0u) {
        start(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: particle_once(g); break;
    case 0x02u: particle_hold_end(g); break;
    case 0x04u: particle_loop(g); break;
    case 0x06u: particle_hold_end_near(g); break;
    case 0x08u: particle_on_type_14(g); break;
    case 0x0Au: particle_once_slide_x(g); break;
    case 0x0Cu: particle_switched(g); break;
    case 0x0Eu: particle_timed(g); break;
    case 0x10u: particle_once_moving(g); break;
    case 0x12u: particle_once_on_owner(g); break;
    case 0x14u: particle_once_with_owner(g); break;
    case 0x16u: particle_on_owner_until_told(g); break;
    case 0x18u: particle_once_tell_owner(g); break;
    case 0x1Au: particle_once_on_player(g); break;
    case 0x1Cu: particle_moving(g); break;
    case 0x1Eu: particle_switched_by_owner(g); break;
    default: break;
    }
}
