#include "common.h"
#include "cx4.h"

#define ORB_ANGLE 0x33u
#define ORB_TIMER 0x35u
#define ENEMY_TILE_SET 0x017Au

ROUTINE(update_enemy_orb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: enemy_orb_start(g); break;
    case 2u: enemy_orb_run(g); break;
    default: break;
    }
}

ROUTINE(enemy_orb_start) {
    set_obj8(g, OBJ_ATTR, 0x23u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 158u));
    set_obj8(g, OBJ_GROUP, 0x9Eu);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Au);
    start_anim(g, 0u);
    set_obj8(g, OBJ_HITBOX, 0xF9u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xE1u);
    set_obj8(g, ORB_TIMER, 0x32u);
    add_obj8(g, OBJ_STATE, 2);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(enemy_orb_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: enemy_orb_fly(g); break;
    case 2u:
        enemy_orb_hatch(g);
        if (obj8(g, ORB_TIMER) == 0u) {
            return;
        }
        break;
    default: break;
    }
    draw_on_screen(g);
    hurt_player_on_touch(g);
}

ROUTINE(enemy_orb_fly) {
    reg_write16(g, CX4_X, obj16(g, ORB_ANGLE));
    reg_write16(g, CX4_Y, 0x0300u);
    step_anim(g);
    move_by_angle_long(g);
    enemy_orb_keep_in_room(g);
    if (g->z) {
        add_obj8(g, ORB_TIMER, -1);
        if (obj8(g, ORB_TIMER) != 0u) {
            return;
        }
    }
    set_obj8(g, ORB_TIMER, 0x0Fu);
    add_obj8(g, OBJ_SUB_STATE, 2);
}

ROUTINE(enemy_orb_hatch) {
    add_obj8(g, ORB_TIMER, -1);
    if (obj8(g, ORB_TIMER) == 0u) {
        random(g);
        set_a8(g, g->a & 0x03u);
        enemy_orb_spawn_enemy(g);
        remove_enemy(g);
    }
}

ROUTINE(enemy_orb_spawn_enemy) {
    uint8_t kind = (uint8_t)g->a;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        find_enemy_slot(g);
        if (g->z) {
            g->y = (uint8_t)(kind * 4u);
            set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
            set_ram8(g, g->x + OBJ_TYPE, rom8(g, ENEMY_ORB_SPAWN_ENEMY_TYPE + g->y));
            if (ram8(g, WRAM_PLAYER_X) >= obj8(g, OBJ_X)) {
                g->y = (uint8_t)(g->y + 1u);
            }
            set_ram8(g, g->x + OBJ_PARAM, rom8(g, ENEMY_ORB_SPAWN_ENEMY_PARAM + g->y));
            set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
            set_ram16(g, g->x + OBJ_TILE_SET, ENEMY_TILE_SET);
            g->a = ENEMY_TILE_SET;
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static uint8_t clamp(Game *g, uint32_t field, uint16_t low, uint16_t high) {
    if (low >= obj16(g, field)) {
        set_obj16(g, field, low);
    } else if (high < obj16(g, field)) {
        set_obj16(g, field, high);
    } else {
        return 0u;
    }
    return 1u;
}

ROUTINE(enemy_orb_keep_in_room) {
    uint8_t clamped = clamp(g, OBJ_X, 0x0E20u, 0x0EE0u);
    clamped = (uint8_t)(clamped + clamp(g, OBJ_Y, 0x0D20u, 0x0DB8u));
    g->x = clamped;
    set_a8(g, clamped);
    g->z = clamped == 0u;
    g->n = false;
}
