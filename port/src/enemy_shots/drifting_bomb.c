#include "common.h"

#define BOMB_OWNER 0x37u
#define BOMB_FUSE 0x39u
#define BOMB_ATTR 0x3Au

static void hit(Game *g, uint8_t how) {
    set_obj8(g, OBJ_SUB_STATE, how);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(update_drifting_bomb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: drifting_bomb_start(g); break;
    case 2u: drifting_bomb_fly(g); break;
    case 4u: drifting_bomb_hit(g); break;
    default: break;
    }
}

ROUTINE(drifting_bomb_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 71u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 71u));
    set_obj8(g, BOMB_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 71u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x35u);
    start_anim(g, 0x0Cu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRIFTING_BOMB_START_HITBOX);
    g->x = obj16(g, BOMB_OWNER);
    set_obj16(g, OBJ_X_SPEED, peek16(g, (uint32_t)g->x + OBJ_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, peek16(g, (uint32_t)g->x + OBJ_Y_SPEED));
    g->x &= 0xFFu;
    set_obj8(g, OBJ_X_ACCEL, 8u);
    set_obj8(g, OBJ_Y_ACCEL, 4u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(drifting_bomb_fly) {
    uint16_t speed;
    if (far_off_screen(g)) {
        hit(g, 4u);
        return;
    }
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    if (obj8(g, OBJ_X_SPEED + 1u) == 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    speed = obj16(g, OBJ_Y_SPEED);
    if ((speed & 0x8000u) != 0u && ((uint16_t)(speed - 0xFF00u) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a < 0x33u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BOMB_ATTR)));
        hurt_player_on_touch(g);
        if (g->z) {
            take_shot_hits(g);
            if (g->z || !g->n) {
                if (!g->z) {
                    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
                }
                step_anim(g);
                draw_on_screen(g);
                return;
            }
        }
    }
    hit(g, 0u);
}

ROUTINE(drifting_bomb_hit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: drifting_bomb_explode(g); break;
    case 2u: drifting_bomb_blast(g); break;
    case 4u: drifting_bomb_remove(g); break;
    default: break;
    }
}

ROUTINE(drifting_bomb_explode) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRIFTING_BOMB_EXPLODE_HITBOX);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, BOMB_FUSE, 0x14u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    spawn_explosion(g);
}

ROUTINE(drifting_bomb_blast) {
    add_obj8(g, BOMB_FUSE, -1);
    if (obj8(g, BOMB_FUSE) == 0u) {
        drifting_bomb_remove(g);
        return;
    }
    hurt_player_on_touch(g);
}

ROUTINE(drifting_bomb_remove) {
    remove_enemy(g);
}
