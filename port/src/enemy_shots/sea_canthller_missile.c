#include "common.h"
#include "cx4.h"

#define MISSILE_TURN_TIME 0x37u
#define MISSILE_ATTR 0x38u
#define MISSILE_HEADING 0x39u
#define MISSILE_LAST_FRAME 0x3Au
#define MISSILE_WANTED 0x3Bu
#define MISSILE_TURN 0x3Cu
#define MISSILE_FUSE 0x3Du
#define MISSILES_OUT (WRAM_SCENE_VARS + 6u)

static void vanish(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void blow_up(Game *g) {
    spawn_explosion(g);
    vanish(g);
}

ROUTINE(update_sea_canthller_missile) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sea_canthller_missile_start(g); break;
    case 2u: sea_canthller_missile_run(g); break;
    case 4u: sea_canthller_missile_remove(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_missile_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 71u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 71u));
    set_obj8(g, MISSILE_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 71u));
    set_obj8(g, OBJ_SPRITE_SET, 0x35u);
    start_anim(g, 0x17u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, MISSILE_HEADING, 0x40u);
    set_obj8(g, MISSILE_LAST_FRAME, 0x40u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SEA_CANTHLLER_MISSILE_START_HITBOX);
    set_obj8(g, MISSILE_FUSE, 0xB4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sea_canthller_missile_run) {
    if (far_off_screen(g)) {
        vanish(g);
        return;
    }
    add_obj8(g, MISSILE_FUSE, -1);
    if (obj8(g, MISSILE_FUSE) == 0u) {
        blow_up(g);
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        blow_up(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, MISSILE_ATTR)));
    set_obj8(g, MISSILE_LAST_FRAME, obj8(g, MISSILE_HEADING) & 0xF0u);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sea_canthller_missile_spread(g); break;
    case 2u: sea_canthller_missile_home(g); break;
    default: break;
    }
    if ((obj8(g, MISSILE_HEADING) & 0xF0u) != obj8(g, MISSILE_LAST_FRAME)) {
        sea_canthller_missile_set_frame(g);
    }
    sea_canthller_missile_move(g);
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
    draw_on_screen(g);
}

ROUTINE(sea_canthller_missile_spread) {
    uint8_t heading;
    uint8_t turn;
    bool done;
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        g->x = obj8(g, OBJ_PARAM);
        set_obj8(g, MISSILE_TURN, rom8(g, SEA_CANTHLLER_MISSILE_SPREAD_DATA + g->x));
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    turn = obj8(g, MISSILE_TURN);
    heading = obj8(g, MISSILE_HEADING);
    if (turn & 0x80u) {
        done = (heading & 0x80u) != 0u && heading < 0xC0u;
    } else {
        done = heading >= 0xC0u;
    }
    if (done) {
        set_obj8(g, MISSILE_TURN_TIME, 0x0Fu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    set_obj8(g, MISSILE_HEADING, (uint8_t)(heading + turn));
}

ROUTINE(sea_canthller_missile_home) {
    uint8_t turn;
    add_obj8(g, MISSILE_TURN_TIME, -1);
    if (obj8(g, MISSILE_TURN_TIME) != 0u) {
        return;
    }
    set_obj8(g, MISSILE_TURN_TIME, 0x0Fu);
    reg_write16(g, CX4_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)));
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x1Fu);
    turn = (uint8_t)(reg_read16(g, CX4_SPEED) >> 1);
    set_obj8(g, MISSILE_WANTED, turn);
    turn = (uint8_t)(turn - obj8(g, MISSILE_HEADING));
    if (turn & 0x80u) {
        if (turn < 0xE0u) {
            turn = 0xE0u;
        }
    } else if (turn >= 0x20u) {
        turn = 0x20u;
    }
    set_obj8(g, MISSILE_HEADING, (uint8_t)(turn + obj8(g, MISSILE_HEADING)));
}

ROUTINE(sea_canthller_missile_remove) {
    set_ram8(g, MISSILES_OUT, (uint8_t)(ram8(g, MISSILES_OUT) - 1u));
    remove_enemy(g);
}

ROUTINE(sea_canthller_missile_set_frame) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0xC0u));
    g->x = (uint8_t)((obj8(g, MISSILE_HEADING) >> 3) & 0xFEu);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | rom8(g, SEA_CANTHLLER_MISSILE_SET_FRAME_DATA_2 + g->x)));
    start_anim(g, rom8(g, SEA_CANTHLLER_MISSILE_SET_FRAME_DATA + g->x));
}

ROUTINE(sea_canthller_missile_move) {
    reg_write16(g, CX4_X, (uint16_t)(obj8(g, MISSILE_HEADING) * 2u));
    reg_write16(g, CX4_Y, 0x0200u);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    g->x &= 0xFFu;
    call_cx4(g, 0x10u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    set_obj16(g, OBJ_Y_SPEED, reg_read16(g, CX4_X_SPEED));
    move_object(g);
}
