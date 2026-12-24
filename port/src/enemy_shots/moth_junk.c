#include "common.h"

#define JUNK_ATTR 0x37u
#define JUNK_OWNER 0x38u
#define JUNK_TIMER 0x3Au
#define OWNER_PULL 0x3Eu

static void vanish(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(update_moth_junk) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: moth_junk_start(g); break;
    case 2u: moth_junk_run(g); break;
    case 4u: moth_junk_remove(g); break;
    default: break;
    }
}

ROUTINE(moth_junk_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 74u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 74u));
    set_obj8(g, JUNK_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 74u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_HITBOX, 0x63u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xE1u);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Fu);
    random(g);
    start_anim(g, (uint8_t)((g->a & 0x03u) + 0x0Cu));
    set_obj8(g, JUNK_TIMER, 0x78u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM));
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(moth_junk_run) {
    if (obj8(g, OBJ_PARAM) == 0u && far_off_screen(g)) {
        vanish(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, JUNK_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: moth_junk_fall(g); break;
    case 2u: moth_junk_pulled_in(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            vanish(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(moth_junk_fall) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        uint16_t spread;
        random(g);
        spread = (uint16_t)((g->a & 0x03FFu) - 0x0200u);
        g->x = obj16(g, JUNK_OWNER);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(spread + peek16(g, (uint32_t)g->x + OBJ_X_SPEED)));
        random(g);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)((g->a & 0x03FFu) + 0x0200u));
        g->x &= 0xFFu;
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    move_brake_both(g);
}

ROUTINE(moth_junk_pulled_in) {
    g->x = obj16(g, JUNK_OWNER);
    check_overlap(g);
    if (g->c) {
        uint16_t pull = peek16(g, (uint32_t)g->x + OWNER_PULL);
        if (pull >= 0x0A00u) {
            set_ram16(g, (uint32_t)g->x + OWNER_PULL, (uint16_t)(pull - 4u));
        }
        g->x &= 0xFFu;
        vanish(g);
        return;
    }
    g->x &= 0xFFu;
    move_object(g);
    add_obj8(g, JUNK_TIMER, -1);
    if (obj8(g, JUNK_TIMER) == 0u) {
        vanish(g);
    }
}

ROUTINE(moth_junk_remove) {
    remove_enemy(g);
}
