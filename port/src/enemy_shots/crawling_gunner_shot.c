#include "common.h"

#define SHOT_OWNER 0x37u
#define SHOT_BLINK 0x39u
#define SHOT_BLINK_ROUNDS 0x3Au
#define GUNNER_TYPE 0x3Fu
#define GUNNER_SHOTS_OUT 0x3Au

static void release_owner(Game *g) {
    g->x = obj16(g, SHOT_OWNER);
    if (peek8(g, g->x) != 0u && peek8(g, (uint32_t)g->x + OBJ_TYPE) == GUNNER_TYPE) {
        set_ram8(g, (uint32_t)g->x + GUNNER_SHOTS_OUT, (uint8_t)(peek8(g, (uint32_t)g->x + GUNNER_SHOTS_OUT) - 1u));
    }
    g->x &= 0xFFu;
    remove_enemy(g);
}

ROUTINE(update_crawling_gunner_shot) {
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    if (g->x == 0u) {
        crawling_gunner_shot_run(g);
    }
}

ROUTINE(crawling_gunner_shot_run) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crawling_gunner_shot_start(g); break;
    case 2u: crawling_gunner_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(crawling_gunner_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 118u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x04u));
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_GROUP, 0x76u);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWLING_GUNNER_SHOT_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0300u : 0xFD00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x75u);
    start_anim(g, 4u);
    set_obj8(g, SHOT_BLINK, 0x2Au);
    set_obj8(g, SHOT_BLINK_ROUNDS, 0x10u);
    crawling_gunner_shot_fly(g);
}

ROUTINE(crawling_gunner_shot_fly) {
    move_object(g);
    hurt_player_on_touch(g);
    if ((!g->z && !g->n) || far_off_screen(g)) {
        release_owner(g);
        return;
    }
    step_anim(g);
    if (obj8(g, SHOT_BLINK) & 0x80u) {
        set_obj8(g, SHOT_BLINK, 0u);
        add_obj8(g, SHOT_BLINK_ROUNDS, -1);
        if (obj8(g, SHOT_BLINK_ROUNDS) == 0u) {
            release_owner(g);
            return;
        }
    }
    if (obj8(g, SHOT_BLINK) != 0u) {
        draw_on_screen(g);
    } else {
        g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
        if (g->c) {
            draw_on_screen(g);
        }
    }
    add_obj8(g, SHOT_BLINK, -1);
}
