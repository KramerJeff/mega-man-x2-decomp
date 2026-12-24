#include "common.h"

#define ARM_ARMOUR 0x02u
#define CHARGE_SOUND_PLAYING 0x40u
#define SOUND_CHARGE_END 3u
#define FLASH_PALETTE 0x10u

static void stop_charging(Game *g) {
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
}

static void stop_flashing(Game *g) {
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
}

static void flash_from(Game *g, uint8_t level) {
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, level);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, level);
}

static void set_shot_level(Game *g, uint8_t level) {
    set_obj8(g, PLAYER_SHOT_LEVEL, level);
    set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
}

static uint8_t count_charge(Game *g) {
    uint8_t time = (uint8_t)(obj8(g, PLAYER_CHARGE_TIME) + 1u);
    set_obj8(g, PLAYER_CHARGE_TIME, time);
    return time;
}

static void end_charge_sound(Game *g) {
    charge_sound_off(g);
    if (obj8(g, PLAYER_SECOND_SHOT_READY) == 0u) {
        stop_flashing(g);
    }
}

ROUTINE(update_charge) {
    check_second_shot(g);
    flash_charge_palette(g);
    if (obj8(g, PLAYER_BIG_SHOT_COUNT) != 0u) {
        return;
    }
    if (((ram8(g, WRAM_ARMOUR) & ARM_ARMOUR) == 0u && obj8(g, PLAYER_WEAPON) != 0u)
        || obj8(g, PLAYER_CHARGE_OFF) != 0u || ram8(g, WRAM_STAGE_END) != 0u) {
        if (obj8(g, PLAYER_MOVE_FLAGS) & CHARGE_SOUND_PLAYING) {
            clear_bits(g, PLAYER_MOVE_FLAGS, CHARGE_SOUND_PLAYING);
            play_sound_centred(g, SOUND_CHARGE_END);
        }
        stop_charging(g);
        stop_flashing(g);
        return;
    }
    if (obj8(g, PLAYER_SCENE_HOLD) != 0u) {
        return;
    }
    g->x = obj8(g, PLAYER_CHARGE_STATE);
    switch (g->x) {
    case 0x00u: charge_wait(g); break;
    case 0x02u: charge_start(g); break;
    case 0x04u: charge_first_level(g); break;
    case 0x06u: charge_second_level(g); break;
    case 0x08u: charge_third_level(g); break;
    case 0x0Au: charge_full(g); break;
    default: break;
    }
}

ROUTINE(charge_wait) {
    if (held(g, PAD_SHOOT)) {
        set_obj8(g, PLAYER_CHARGE_TIME, 0u);
        set_obj8(g, PLAYER_CHARGE_STATE, 2u);
    }
}

ROUTINE(charge_start) {
    if (!held(g, PAD_SHOOT)) {
        stop_charging(g);
        return;
    }
    if (count_charge(g) < 0x14u) {
        return;
    }
    if (obj8(g, PLAYER_SECOND_SHOT_READY) == 0u) {
        flash_from(g, 4u);
        set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
    }
    set_obj8(g, PLAYER_CHARGE_STATE, 4u);
    if ((obj8(g, PLAYER_MOVE_FLAGS) & 1u) == 0u) {
        play_sound_centred(g, 2u);
        set_bits(g, PLAYER_SCENE_FLAGS, 0x01u);
        spawn_charge_effect(g);
    }
}

static void release_early_shot(Game *g, uint8_t level) {
    end_charge_sound(g);
    check_shot_allowed(g);
    if (!g->z) {
        set_shot_level(g, level);
    }
    stop_charging(g);
}

ROUTINE(charge_first_level) {
    if (!held(g, PAD_SHOOT)) {
        release_early_shot(g, 2u);
    } else if (count_charge(g) >= 0x50u) {
        flash_from(g, 2u);
        set_obj8(g, PLAYER_CHARGE_STATE, 6u);
    }
}

ROUTINE(charge_second_level) {
    if (!held(g, PAD_SHOOT)) {
        release_early_shot(g, 8u);
    } else if (count_charge(g) >= 0x8Cu && (ram8(g, WRAM_ARMOUR) & ARM_ARMOUR) != 0u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 8u);
        flash_from(g, 1u);
        set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 4u);
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 1u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 1u);
    }
}

static void release_double_shot(Game *g, uint8_t wall_level) {
    check_ground_state(g);
    if (g->z) {
        if (g->v) {
            set_shot_level(g, wall_level);
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        } else {
            player_to_first_shot(g);
        }
    } else {
        check_air_state(g);
        if (g->z) {
            player_to_air_first_shot(g);
        } else {
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        }
    }
    stop_charging(g);
}

ROUTINE(charge_third_level) {
    if (!held(g, PAD_SHOOT)) {
        charge_sound_off(g);
        release_weapon_charge(g);
        if (g->z) {
            release_double_shot(g, 2u);
        }
    } else if (count_charge(g) >= 0xC8u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 0x0Au);
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 2u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 2u);
    }
}

ROUTINE(charge_full) {
    if (held(g, PAD_SHOOT)) {
        return;
    }
    charge_sound_off(g);
    release_weapon_charge(g);
    if (g->z) {
        release_double_shot(g, 8u);
    }
}

ROUTINE(charge_sound_off) {
    clear_bits(g, PLAYER_MOVE_FLAGS, CHARGE_SOUND_PLAYING);
    play_sound_centred(g, SOUND_CHARGE_END);
    load_weapon_palette(g);
}

ROUTINE(charge_reset) {
    uint16_t x = g->x;
    stop_flashing(g);
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    load_weapon_palette(g);
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
    g->x = x;
}

ROUTINE(release_weapon_charge) {
    if (obj8(g, PLAYER_WEAPON) == 0u) {
        g->z = true;
        return;
    }
    stop_flashing(g);
    set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    check_shot_allowed(g);
    if (!g->z) {
        set_shot_level(g, 4u);
    }
    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    stop_charging(g);
    set_a8(g, 1u);
    g->z = false;
}

ROUTINE(check_shot_allowed) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    set_a8(g, state);
    g->z = state == 0x0Eu || state == 0x16u || state == 0x18u || state == 0x1Cu || state == 0x22u || state == 0x2Eu
        || state == 0x36u || state == 0x42u;
}

ROUTINE(check_ground_state) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    g->v = state == 0x10u || state == 0x12u;
    g->z = g->v || state == 0x00u || state == 0x02u || state == 0x04u || state == 0x0Au || state == 0x14u
        || state == 0x20u || state == 0x54u || state == 0x56u;
}

ROUTINE(check_air_state) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    g->z = state == 0x06u || state == 0x08u || state == 0x24u || state == 0x26u || state == 0x28u || state == 0x2Au;
}

ROUTINE(check_second_shot) {
    if ((ram8(g, WRAM_ARMOUR) & ARM_ARMOUR) == 0u || obj8(g, PLAYER_SCENE_HOLD) != 0u || !pressed(g, PAD_SHOOT)
        || obj8(g, PLAYER_SECOND_SHOT_READY) == 0u || obj8(g, PLAYER_WEAPON) != 0u) {
        return;
    }
    check_ground_state(g);
    if (g->z) {
        if (g->v) {
            set_obj8(g, PLAYER_SHOT_LEVEL, 6u);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
            charge_reset(g);
        } else {
            player_to_second_shot(g);
        }
        return;
    }
    check_air_state(g);
    if (g->z) {
        player_to_air_second_shot(g);
    }
}

static void flash_palette_step(Game *g) {
    uint8_t step = obj8(g, PLAYER_CHARGE_FLASH_STEP);
    uint16_t set = rom16(g, FLASH_CHARGE_PALETTE_DATA + step);
    g->y = set;
    if (set != 0u) {
        g->x = FLASH_PALETTE;
        load_palette_set_at(g);
    } else {
        g->y = (uint16_t)(obj8(g, PLAYER_WEAPON) + 0x100u);
        load_palette_set(g);
    }
    set_ram16(g, WRAM_PALETTE_DIRTY, 0u);
    add_ram16(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, (uint8_t)(obj8(g, PLAYER_CHARGE_FLASH_STEP) ^ 2u));
}

ROUTINE(flash_charge_palette) {
    if (obj8(g, PLAYER_CHARGE_FLASH_LEVEL) != 0u && count_down(g, PLAYER_CHARGE_FLASH_TIMER) == 0u) {
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 2u);
        flash_palette_step(g);
    }
    if (obj8(g, PLAYER_CHARGE_FLASH_LEVEL) == 1u && obj8(g, PLAYER_FIRST_SHOT_READY) == 0u
        && obj8(g, PLAYER_SECOND_SHOT_READY) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_centred(g, 7u);
    }
}
