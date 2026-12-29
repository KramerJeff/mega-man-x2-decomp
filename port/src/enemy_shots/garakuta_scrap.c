#include "common.h"

#define SCRAP_ROBOT 0x37u
#define ROBOT_PARTS 0x39u

ROUTINE(update_garakuta_scrap) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: garakuta_scrap_start(g); break;
    case 2u: garakuta_scrap_fly_to_robot(g); break;
    case 4u: garakuta_scrap_remove(g); break;
    default: break;
    }
}

ROUTINE(garakuta_scrap_start) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, OBJ_HITBOX, rom16(g, GARAKUTA_SCRAP_START_HITBOX + g->x));
    random(g);
    add_obj16(g, OBJ_X, (g->a & 0x00FFu) - 0x0080);
    add_obj16(g, OBJ_Y, 0x40);
    set_obj8(g, OBJ_LAYER, 2u);
    set_power(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x1Fu);
    start_anim(g, (uint8_t)(obj8(g, OBJ_PARAM) + 4u));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void hurt_nobody(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, 0u);
    g->z = true;
    g->n = false;
}

static bool reach_player(Game *g) {
    if (obj16(g, OBJ_VISIBLE) == 0u || ram16(g, WRAM_BOSS_BEATEN) != 0u) {
        return false;
    }
    if (ram16(g, WRAM_PLAYER_HURT_OFF) == 0u && ram16(g, WRAM_PLAYER_CONTACT_IMMUNE) == 0u) {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            damage_player(g);
        } else {
            hurt_nobody(g);
        }
        return true;
    }
    if (ram16(g, WRAM_VEHICLE_ACTIVE) == 0u || ram16(g, WRAM_VEHICLE_INVULNERABLE) != 0u) {
        return false;
    }
    g->x = WRAM_VEHICLE_ACTIVE;
    check_overlap(g);
    if (!g->c) {
        hurt_nobody(g);
    } else if (ram8(g, WRAM_VEHICLE_TYPE) != 0u) {
        damage_vehicle(g);
    } else {
        damage_vehicle_push(g);
    }
    return true;
}

static void take_hits_misaligned(Game *g) {
    uint16_t health = obj16(g, OBJ_HEALTH) & 0x857Fu;
    uint16_t shot;
    if ((health & mem16(g, ram24(g, (uint16_t)(g->dp + 0x00F0u))) & 0x3030u) == 0u && obj16(g, OBJ_VISIBLE) != 0u) {
        for (shot = 0x10D8u; shot < 0x1318u; shot = (uint16_t)(shot + 0x40u)) {
            g->x = shot;
            if (ram8(g, shot) != 0u && ram8(g, (uint32_t)shot + OBJ_INVULNERABLE) == 0u) {
                check_overlap(g);
                if (g->c) {
                    take_hit(g);
                    return;
                }
            }
        }
    }
    hurt_nobody(g);
}

static void hurt_with_wide_accumulator(Game *g) {
    if (obj16(g, OBJ_HEALTH) == 0u) {
        hurt_player_on_touch(g);
    } else if (!reach_player(g)) {
        take_hits_misaligned(g);
    }
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t difference = (uint16_t)(to - from);
    return (difference & 0x8000u) != 0u ? negate16(difference) : difference;
}

ROUTINE(garakuta_scrap_fly_to_robot) {
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    g->x = obj16(g, SCRAP_ROBOT);
    set_ram16(g, 0x0004u, peek16(g, (uint32_t)g->x + OBJ_X));
    set_ram16(g, 0x0006u, peek16(g, (uint32_t)g->x + OBJ_Y));
    g->a = ram16(g, 0x0006u);
    direction_between(g);
    g->x = (uint8_t)((g->a & 0x001Fu) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DEATH_ORB_SHORT_LIFE_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DEATH_ORB_SHORT_LIFE_Y_SPEED + g->x));
    move_object(g);
    g->x = obj16(g, SCRAP_ROBOT);
    g->a = distance(obj16(g, OBJ_X), peek16(g, (uint32_t)g->x + OBJ_X));
    if (g->a < 2u) {
        g->a = distance(obj16(g, OBJ_Y), peek16(g, (uint32_t)g->x + OBJ_Y));
        if (g->a < 2u) {
            add_obj8(g, ROBOT_PARTS, 1);
        }
        hurt_player_on_touch(g);
    } else {
        hurt_with_wide_accumulator(g);
    }
    draw_on_screen(g);
}

ROUTINE(garakuta_scrap_remove) {
    remove_enemy(g);
}
