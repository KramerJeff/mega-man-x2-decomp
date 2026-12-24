#include "common.h"

#define BEAM_CHARGE_COUNT 0xAAu
#define DASH_SHOT_OFF 0x63u
#define SHOT_MUZZLE 0x3Cu
#define SHOT_ENEMY_FLAG 0x30u
#define ENERGY_BITS 0x3F00u

static uint16_t drain(uint16_t energy, uint16_t cost) {
    uint16_t left = (uint16_t)((energy & 0x3FFFu) - cost);
    if (left & 0x8000u) {
        left = 0u;
    }
    return (uint16_t)(left | 0xC000u);
}

static void take_type(Game *g, uint32_t scratch) {
    set_ram8(g, 0x12u + scratch, 0u);
    set_a8(g, field8(g, g->y, OBJ_TYPE));
    g->x = g->y;
    g->z = g->x == 0u;
}

static void pay_for_shot(Game *g) {
    uint16_t weapon = obj16(g, PLAYER_WEAPON);
    uint32_t energy_at = WRAM_SUB_TANKS + 2u + weapon;
    uint16_t cost = rom16(g, CHOOSE_SHOT_DATA + weapon);
    uint16_t energy;
    uint16_t extra = 0u;
    uint16_t index;
    uint8_t type;
    if ((ram16(g, WRAM_ARMOUR) & 5u) == 5u) {
        cost >>= 1;
    }
    energy = ram16(g, energy_at);
    g->x = weapon;
    if ((energy & ENERGY_BITS) == 0u) {
        g->a = energy;
        g->z = true;
        return;
    }
    if (weapon == 0x12u && (energy & 0x3FFFu) < 0x1C00u) {
        g->a = 0u;
        g->z = true;
        return;
    }
    set_ram16(g, energy_at, drain(energy, cost));
    if (obj8(g, PLAYER_SHOT_LEVEL) == 4u) {
        cost = rom16(g, CHOOSE_SHOT_DATA_2 + weapon);
        if (ram16(g, WRAM_ARMOUR) & 1u) {
            cost >>= 1;
        }
        set_ram16(g, energy_at, drain(ram16(g, energy_at), cost));
        extra = 0x0Bu;
    }
    index = (uint8_t)((obj8(g, PLAYER_WEAPON) >> 1) + extra);
    type = rom8(g, CHOOSE_SHOT_DATA_3 + index);
    g->x = index;
    if (type & 0x80u) {
        g->a = type;
        g->z = false;
        return;
    }
    if (type == 0x20u) {
        set_bits(g, PLAYER_MOVE_FLAGS, type);
        add_ram8(g, WRAM_BOSS_BEATEN, 2);
        set_obj8(g, PLAYER_SHOT_COUNT, (uint8_t)(obj8(g, PLAYER_SHOT_COUNT) + 1u));
        g->a = 0u;
        g->z = true;
        return;
    }
    set_field8(g, g->y, OBJ_TYPE, type);
    g->a = type;
    take_type(g, index);
}

ROUTINE(choose_shot) {
    uint8_t level = obj8(g, PLAYER_SHOT_LEVEL);
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    uint16_t index;
    uint8_t type;
    bool refused = level != 0u && level != 1u && weapon != 0u && weapon != 4u && weapon != 0x0Eu
        && (obj8(g, PLAYER_SHOT_COUNT) != 0u || obj8(g, PLAYER_BIG_SHOT_COUNT) != 0u);
    if (refused || (weapon == 2u && obj8(g, BEAM_CHARGE_COUNT) >= 3u)) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    g->y = g->x;
    index = (uint16_t)((g->a & 0xFF00u) | (level >> 1));
    g->x = index;
    type = rom8(g, CHOOSE_SHOT_TYPE + index);
    set_field8(g, g->y, OBJ_TYPE, type);
    if (type == 0u && obj8(g, PLAYER_DASHING) != 0u && obj8(g, DASH_SHOT_OFF) == 0u) {
        set_field8(g, g->y, OBJ_TYPE, 6u);
    }
    set_field8(g, g->y, OBJ_LAYER, 0u);
    if (weapon != 0u) {
        pay_for_shot(g);
    } else {
        take_type(g, index);
    }
}

static void end_shooting(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
}

static void shoot(Game *g, bool moving) {
    uint8_t pose = (uint8_t)g->a;
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    uint16_t slot;
    uint16_t tile;
    set_ram8(g, 0x0000u, pose);
    if (obj8(g, PLAYER_SHOT_COUNT) >= obj8(g, PLAYER_SHOT_LIMIT) || ram8(g, WRAM_RIDE_ARMOUR_PUNCHING) != 0u) {
        end_shooting(g);
        return;
    }
    if (weapon != 0u && ((obj8(g, PLAYER_SCENE_FLAGS) & 0x04u) != 0u
        || (weapon != 2u && weapon != 6u && weapon != 0x0Cu && obj8(g, PLAYER_BIG_SHOT_COUNT) != 0u))) {
        end_shooting(g);
        return;
    }
    find_shot_slot(g);
    if (!g->z) {
        end_shooting(g);
        return;
    }
    choose_shot(g);
    if (g->z) {
        end_shooting(g);
        return;
    }
    set_a8(g, (uint8_t)(g->a + 1u));
    set_ram8(g, WRAM_RIDE_ARMOUR_PUNCHING, (uint8_t)g->a);
    play_shot_sound(g);
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x40u) {
        clear_bits(g, PLAYER_MOVE_FLAGS, 0x40u);
        play_sound_centred(g, 3u);
    }
    if (obj8(g, PLAYER_SHOT_BLOCKED) != 0u) {
        end_shooting(g);
        return;
    }
    slot = g->x;
    set_obj8(g, PLAYER_SHOT_COUNT, (uint8_t)(obj8(g, PLAYER_SHOT_COUNT) + 1u));
    activate_slot(g);
    set_field8(g, slot, OBJ_TILE_BASE, 0u);
    if (obj8(g, PLAYER_SHOT_LEVEL) != 0u) {
        set_field8(g, slot, OBJ_TILE_BASE, obj8(g, PLAYER_SHOT_TILE_OFFSET));
    }
    g->y = 0u;
    if (obj8(g, PLAYER_WEAPON) == 0x0Cu && ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u) {
        set_field8(g, slot, SHOT_ENEMY_FLAG, ram8(g, WRAM_SHOTS_AFTER_ENEMIES));
        g->y = 1u;
    }
    set_field8(g, slot, OBJ_PARAM, (uint8_t)g->y);
    tile = (uint16_t)((g->a & 0xFF00u) | ram8(g, WRAM_RIDE_ARMOUR_PUNCHING));
    g->y = tile;
    if (rom8(g, SHOOT_WHILE_MOVING_DATA + tile) == 0u) {
        end_shooting(g);
        return;
    }
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0x10u);
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0u);
    if (moving) {
        uint8_t timer = obj8(g, PLAYER_ANIM_TIMER);
        uint8_t muzzle;
        set_ram8(g, 0x0001u, timer);
        set_anim_here(g, (uint8_t)((obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) + pose));
        g->x = slot;
        muzzle = (uint8_t)(((obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) + pose) << 1);
        set_field8(g, slot, SHOT_MUZZLE, muzzle);
        set_ram8(g, WRAM_PLAYER_MUZZLE, muzzle);
        set_obj8(g, PLAYER_ANIM_TIMER, timer);
    } else {
        set_field8(g, slot, SHOT_MUZZLE, (uint8_t)(pose << 1));
        set_ram8(g, WRAM_PLAYER_MUZZLE, (uint8_t)(pose << 1));
        set_anim_here(g, pose);
    }
    end_shooting(g);
}

ROUTINE(shoot_while_moving) {
    shoot(g, true);
}

ROUTINE(shoot_standing) {
    shoot(g, false);
}
