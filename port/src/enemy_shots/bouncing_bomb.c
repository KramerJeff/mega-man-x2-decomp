#include "common.h"

#define BOMB_BOUNCES 0x37u
#define BOMB_FUSE 0x38u

static void blow_up(Game *g) {
    spawn_explosion(g);
    remove_enemy(g);
}

ROUTINE(update_bouncing_bomb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bouncing_bomb_start(g); break;
    case 2u: bouncing_bomb_run(g); break;
    case 4u: bouncing_bomb_explode(g); break;
    default: break;
    }
}

ROUTINE(bouncing_bomb_start) {
    uint16_t speed = 0x0600u;
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x78u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 122u));
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    g->x = obj8(g, OBJ_PARAM);
    if (g->x != 0u) {
        speed = 0xFF00u;
    }
    if (!facing_right(g)) {
        speed = negate16(speed);
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BOUNCING_BOMB_START_HITBOX);
    set_obj8(g, BOMB_BOUNCES, 3u);
    set_obj8(g, OBJ_VISIBLE, 3u);
    start_anim(g, 0x0Du);
    bouncing_bomb_run(g);
}

ROUTINE(bouncing_bomb_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 122u));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bouncing_bomb_bounce(g); break;
    case 2u: bouncing_bomb_wait(g); break;
    default: break;
    }
    collide_terrain(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            blow_up(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    if (!g->z) {
        blow_up(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(bouncing_bomb_bounce) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        add_obj8(g, BOMB_BOUNCES, -1);
        if (obj8(g, BOMB_BOUNCES) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, BOMB_FUSE, 0x3Cu);
            return;
        }
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(negate16(obj16(g, OBJ_Y_SPEED)) >> 1));
    }
    move_brake_both(g);
}

ROUTINE(bouncing_bomb_wait) {
    add_obj8(g, BOMB_FUSE, -1);
    if (obj8(g, BOMB_FUSE) == 0u || (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(bouncing_bomb_explode) {
    blow_up(g);
}
