#include "common.h"

#define OBJ_TIMER 0x37u
#define OBJ_MATERIAL 0x38u
#define OBJ_BURST 0x39u
#define SHIELD_ENERGY (WRAM_WEAPON_ENERGY + 3u)
#define SCRATCH_AMOUNT 0x0000u
#define ENERGY_MASK 0x3FFFu
#define ENERGY_CHANGED 0xC000u
#define LEAF 0x03u
#define PAD_FIRE 0x40u
#define SHIELD_UP 0x04u
#define SHIELD_TYPE 0x12u
#define SOLID_TILE 0x33u
#define ENERGY_ITEM 0x01u
#define HEALTH_ITEM 0x02u

static uint16_t signed_byte(const Game *g, uint32_t address) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, address);
}

ROUTINE(move_with_player) {
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_PLAYER_LAST_X) + obj16(g, OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - ram16(g, WRAM_PLAYER_LAST_Y) + obj16(g, OBJ_Y)));
}

ROUTINE(reset_charge_with_sound) {
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    play_sound_centred(g, 0x03u);
}

static bool player_can_hold(const Game *g) {
    if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & PAD_FIRE) == 0u) {
        return false;
    }
    switch (ram8(g, WRAM_PLAYER_SUB_STATE)) {
    case 0x0Cu:
    case 0x0Eu:
    case 0x16u:
    case 0x1Au:
    case 0x1Cu:
    case 0x1Eu:
    case 0x24u:
    case 0x2Cu:
    case 0x30u:
        return false;
    default:
        return true;
    }
}

ROUTINE(check_silk_shield_held) {
    if (player_can_hold(g)) {
        g->z = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x3Au;
        return;
    }
    reset_charge_with_sound(g);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) | SHIELD_UP));
    g->x = obj8(g, OBJ_MATERIAL);
    play_sound_centred(g, g->x == LEAF ? 0x4Au : 0x49u);
    g->y = 0x0106u;
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(check_silk_shield_held_long) {
    check_silk_shield_held(g);
}

ROUTINE(silk_shield_place) {
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) - 1u) * 2u);
    uint16_t across = signed_byte(g, SILK_SHIELD_PLACE_DATA + g->x);
    if (!faces_right(g)) {
        across = (uint16_t)(0u - across);
    }
    add_obj16(g, OBJ_X, across);
    add_obj16(g, OBJ_Y, signed_byte(g, SILK_SHIELD_PLACE_DATA_2 + g->x));
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) - 1u);
    set_obj8(g, OBJ_ATTR, rom8(g, SILK_SHIELD_PLACE_DATA_3 + g->x) ^ obj8(g, OBJ_ATTR));
}

ROUTINE(silk_shield_face_player_way) {
    set_ram8(g, SCRATCH_AMOUNT, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & FACING_RIGHT) | ram8(g, SCRATCH_AMOUNT)));
}

ROUTINE(silk_shield_start_place) {
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) - 1u) * 4u);
    add_obj16(g, OBJ_X, rom16(g, SILK_SHIELD_START_PLACE_DATA + g->x));
    add_obj16(g, OBJ_Y, rom16(g, SILK_SHIELD_START_PLACE_DATA_2 + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SILK_SHIELD_BURST_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SILK_SHIELD_BURST_Y_SPEED + g->x));
}

ROUTINE(spawn_silk_shield) {
    for (g->y = 8u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_SHIELD_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_LIMIT, 1);
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, SHIELD_TYPE);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_SUB_STATE, 4u);
        set_ram16(g, g->x + OBJ_X, ram16(g, WRAM_PLAYER_X));
        set_ram16(g, g->x + OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(silk_shield_start) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        set_ram16(g, SCRATCH_AMOUNT, rom16(g, SILK_SHIELD_START_DATA));
        armour_halve_damage(g);
        set_ram16(g, SHIELD_ENERGY, (uint16_t)((ram16(g, SHIELD_ENERGY) + ram16(g, SCRATCH_AMOUNT)) | ENERGY_CHANGED));
        spawn_silk_shield(g);
        remove_enemy(g);
        return;
    }
    uint8_t material = ram8(g, WRAM_SECTION_DATA + 3u);
    set_obj8(g, OBJ_MATERIAL, material);
    if (material == 0x05u || material == 0x06u) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Cu);
        return;
    }
    check_silk_shield_held(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, OBJ_BURST, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    silk_shield_place(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x48u);
    material = ram8(g, WRAM_SECTION_DATA + 3u);
    set_obj8(g, OBJ_MATERIAL, material);
    g->x = (uint8_t)(material * 8u + obj8(g, OBJ_PARAM) - 1u);
    start_anim(g, rom8(g, SILK_SHIELD_START_DATA_2 + g->x));
    g->x = obj8(g, OBJ_MATERIAL);
    set_obj8(g, OBJ_TYPE, rom8(g, SILK_SHIELD_START_TYPE + g->x));
    g->y = rom8(g, SILK_SHOT_START_DATA_3 + g->x);
    g->x = 0x30u;
    load_palette_set_at(g);
    silk_shield_start_place(g);
    set_hitbox(g, SILK_SHIELD_START_HITBOX);
    set_obj8(g, OBJ_TIMER, 0x20u);
    if (obj8(g, OBJ_PARAM) == 1u) {
        play_sound_here(g, 0x4Bu);
        set_obj16(g, OBJ_TILE_SET, (uint16_t)SILK_SHOT_START_TILE_SET);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

static void let_go(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(silk_shield_gather) {
    check_silk_shield_held(g);
    if (g->z) {
        let_go(g);
        return;
    }
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    move_object(g);
    move_with_player(g);
}

ROUTINE(silk_shield_hold) {
    check_silk_shield_held(g);
    if (g->z) {
        let_go(g);
        return;
    }
    silk_shield_face_player_way(g);
    move_shot_to_player_muzzle(g);
    silk_shield_place(g);
}

static void start_throw(Game *g) {
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    silk_shield_face_player_way(g);
    set_speed_by_facing(g, 0x0400u);
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj16(g, OBJ_PROBE_X, 0u);
    set_ram16(g, SCRATCH_AMOUNT, rom16(g, SILK_SHIELD_START_DATA) >> 3);
    armour_halve_damage(g);
    uint16_t left = (uint16_t)((ram16(g, SHIELD_ENERGY) & ENERGY_MASK) - ram16(g, SCRATCH_AMOUNT));
    if (left >= 0x8000u) {
        left = 0u;
    }
    set_ram16(g, SHIELD_ENERGY, (uint16_t)(left | ENERGY_CHANGED));
    move_shot_to_player_muzzle(g);
    silk_shield_place(g);
}

ROUTINE(silk_shield_throw) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        start_throw(g);
        return;
    }
    probe_terrain_long(g);
    if ((uint8_t)g->a >= SOLID_TILE) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    move_brake_both(g);
    if ((uint8_t)(0xFBu - obj8(g, OBJ_Y_SPEED + 1u)) < 0x80u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFBu);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

static void drift_as_leaf(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        g->x = random8(g) & 0x03u;
        start_anim(g, rom8(g, SILK_PIECE_LEAF_DRIFT_DATA_3 + g->x));
        set_obj8(g, OBJ_TIMER, 0x3Cu);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - (random8(g) + 0x0100u)));
        return;
    }
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
    move_object_y(g);
}

static void burst_apart(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_BURST, 1);
        spawn_explosion(g);
        play_sound_here(g, 0x4Cu);
        g->x = (uint8_t)((obj8(g, OBJ_PARAM) - 1u) * 4u);
        set_obj16(g, OBJ_X_SPEED, rom16(g, SILK_SHIELD_BURST_X_SPEED + g->x));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, SILK_SHIELD_BURST_Y_SPEED + g->x));
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    move_object(g);
}

ROUTINE(silk_shield_burst) {
    if (obj8(g, OBJ_MATERIAL) == LEAF) {
        drift_as_leaf(g);
    } else {
        burst_apart(g);
    }
}

ROUTINE(silk_shield_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: silk_shield_gather(g); break;
    case 2u: silk_shield_hold(g); break;
    case 4u: silk_shield_throw(g); break;
    case 6u: silk_shield_burst(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) != 6u || obj8(g, OBJ_MATERIAL) != LEAF || (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(silk_shield_hit) {
    if (obj8(g, OBJ_BURST) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    spawn_explosion(g);
}

ROUTINE(silk_shield_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_SHIELD_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_SHOT_LIMIT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) & ~SHIELD_UP));
    remove_enemy(g);
}

ROUTINE(silk_energy_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    silk_shield_start_place(g);
    set_obj8(g, OBJ_TIMER, 0x1Eu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0xF0u) | 0x04u));
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) - 1u);
    add_obj16(g, OBJ_X, signed_byte(g, SILK_ENERGY_START_DATA + g->x));
    set_obj8(g, OBJ_SPRITE_SET, 0x12u);
    start_anim(g, 0x01u);
    if (obj8(g, OBJ_MATERIAL) != 0x05u) {
        set_obj8(g, OBJ_SPRITE_SET, 0x07u);
        start_anim(g, 0x01u);
    }
}

static void drop_item(Game *g, uint8_t type) {
    set_ram8(g, SCRATCH_AMOUNT, 0u);
    find_item_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, type);
        set_ram8(g, g->x + OBJ_PARAM, ram8(g, SCRATCH_AMOUNT));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void deliver_energy(Game *g) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    reset_charge_with_sound(g);
    g->y = (uint16_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x0100u);
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    drop_item(g, obj8(g, OBJ_MATERIAL) == 0x05u ? HEALTH_ITEM : ENERGY_ITEM);
}

ROUTINE(silk_energy_gather) {
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        deliver_energy(g);
        return;
    }
    move_object(g);
    move_with_player(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(silk_energy) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u:
    case 4u: silk_energy_start(g); break;
    case 2u: silk_energy_gather(g); break;
    default: break;
    }
}

ROUTINE(update_silk_shield) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: silk_shield_start(g); break;
    case 0x02u: silk_shield_run(g); break;
    case 0x04u:
    case 0x06u:
    case 0x08u: silk_shield_hit(g); break;
    case 0x0Au: silk_shield_remove(g); break;
    case 0x0Cu: silk_energy(g); break;
    default: break;
    }
}
