#include "common.h"

#define BURNING_DASH 0x5Cu
#define BURNING_AIR_DASH 0x5Eu
#define ON_GROUND 0x04u
#define BURNER_PALETTE 0x0110u

ROUTINE(charged_speed_burner_follow_player) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(charged_speed_burner_check_dash) {
    uint8_t state = ram8(g, WRAM_PLAYER_SUB_STATE);
    g->c = state == BURNING_DASH || state >= BURNING_AIR_DASH;
    g->z = state == BURNING_DASH || state == BURNING_AIR_DASH;
}

ROUTINE(charged_speed_burner_restore_palette) {
    g->y = BURNER_PALETTE;
    load_palette_set(g);
    g->y &= 0xFFu;
}

ROUTINE(charged_speed_burner_load_palette) {
    if (obj8(g, OBJ_FRAME) < 0x80u) {
        return;
    }
    uint8_t number = obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu;
    if (number == 0u) {
        charged_speed_burner_restore_palette(g);
        return;
    }
    g->c = false;
    g->y = (uint8_t)((number + 0x13u) * 2u);
    g->x = 0x10u;
    load_palette_set_at(g);
}

ROUTINE(spawn_charged_speed_burner_puff) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x31u);
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        set_ram8(g, g->x + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x04u));
        set_ram16(g, g->x + OBJ_X, (uint16_t)((random8(g) & 0x0Fu) + obj16(g, OBJ_X)));
        set_ram16(g, 0x0000u, random8(g) & 0x1Fu);
        set_ram16(g, g->x + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFF0u + ram16(g, 0x0000u)));
    }
    g->x &= 0xFFu;
}

ROUTINE(charged_speed_burner_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    force_flame_dash(g);
    if ((ram8(g, WRAM_PLAYER_SOLID_SIDES) & ON_GROUND) == 0u) {
        force_flame_air_dash(g);
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    set_hitbox(g, CHARGED_SPEED_BURNER_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CHARGED_SPEED_BURNER_START_TILE_SET);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    charged_speed_burner_follow_player(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x26u);
    start_anim(g, 0x00u);
    load_frame_tiles(g);
    if (ram8(g, WRAM_PLAYER_UNDERWATER) == 0u) {
        draw_on_screen(g);
    } else {
        add_obj8(g, OBJ_INVULNERABLE, 1);
    }
}

static void douse(Game *g, uint8_t value) {
    set_obj8(g, OBJ_INVULNERABLE, value);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    spawn_charged_speed_burner_puff(g);
}

ROUTINE(charged_speed_burner_run) {
    charged_speed_burner_check_dash(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
        charged_speed_burner_restore_palette(g);
        g->y = 0x4Eu;
        queue_uploads_long(g);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, obj8(g, OBJ_INVULNERABLE) ^ 1u);
    charged_speed_burner_follow_player(g);
    step_anim(g);
    charged_speed_burner_load_palette(g);
    load_frame_tiles(g);
    uint8_t submerged = ram8(g, WRAM_PLAYER_UNDERWATER);
    if (submerged != 0u) {
        douse(g, submerged);
        return;
    }
    uint16_t water = ram16(g, WRAM_WATER_LEVEL);
    if (water != 0u && water < obj16(g, OBJ_Y)) {
        douse(g, (uint8_t)water);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(charged_speed_burner_keep_going) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    charged_speed_burner_run(g);
}

ROUTINE(charged_speed_burner_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_charged_speed_burner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_speed_burner_start(g); break;
    case 0x02u: charged_speed_burner_run(g); break;
    case 0x04u:
    case 0x06u:
    case 0x08u: charged_speed_burner_keep_going(g); break;
    case 0x0Au: charged_speed_burner_remove(g); break;
    default: break;
    }
}
