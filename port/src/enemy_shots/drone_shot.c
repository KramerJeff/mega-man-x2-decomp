#include "common.h"
#include "cx4.h"

#define CHARGE_TIME 0x37u
#define SHOT_ANGLE 0x38u
#define SHOT_BOUNCES 0x39u

static bool bounced_out(Game *g, uint32_t speed) {
    set_obj16(g, speed, negate16(obj16(g, speed)));
    add_obj8(g, SHOT_BOUNCES, -1);
    return obj8(g, SHOT_BOUNCES) == 0u;
}

ROUTINE(update_drone_shot) {
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 0u) {
        drone_shot_states(g);
    }
}

ROUTINE(drone_shot_states) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: drone_shot_start(g); break;
    case 2u: drone_shot_charge(g); break;
    case 4u: drone_shot_bounce(g); break;
    default: break;
    }
}

ROUTINE(drone_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 112u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 112u)));
    set_obj8(g, OBJ_GROUP, 0x70u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRONE_SHOT_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x63u);
    start_anim(g, 4u);
    set_obj8(g, CHARGE_TIME, 0x14u);
    drone_shot_charge(g);
}

ROUTINE(drone_shot_charge) {
    add_obj8(g, CHARGE_TIME, -1);
    if (obj8(g, CHARGE_TIME) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, CHARGE_TIME, 0u);
        set_obj8(g, SHOT_BOUNCES, 4u);
        drone_shot_set_speed(g);
        start_anim(g, 5u);
        play_sound_here(g, 0x2Fu);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(drone_shot_bounce) {
    bool spent = false;
    set_ram8(g, 0x0000u, 2u);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0u);
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    set_a8(g, obj8(g, OBJ_ATTR));
    spawn_drone_exhaust(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        spent = bounced_out(g, OBJ_Y_SPEED);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        spent = bounced_out(g, OBJ_X_SPEED);
    }
    if (!spent) {
        hurt_player_on_touch(g);
        step_anim(g);
        spent = far_off_screen(g);
    }
    if (spent) {
        remove_enemy(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(drone_shot_set_speed) {
    reg_write16(g, CX4_X, (uint16_t)((obj16(g, SHOT_ANGLE) & 0x00FEu) << 4));
    reg_write16(g, CX4_Y, 0x0400u);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x10u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    g->a = negate16(reg_read16(g, CX4_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, g->a);
}
