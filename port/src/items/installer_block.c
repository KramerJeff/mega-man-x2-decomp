#include "common.h"

#define BLOCK_SET OBJ_GROUP
#define BLOCK_LEAD OBJ_HEALTH
#define BLOCK_MACHINE OBJ_Y_ACCEL
#define BLOCK_RIDER OBJ_PROBE_X
#define MACHINE_FLAGS 0x37u
#define MACHINE_WAIT 0x38u
#define MACHINE_TARGET_X 0x3Du
#define RIDER_SIDES 0x1Eu
#define PLAYER_SLOT 0x09D8u

ROUTINE(update_installer_block) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: installer_block_start(g); break;
    case 2u: installer_block_run(g); break;
    default: break;
    }
    if (ram8(g, WRAM_SCENE_VARS + 10u) == 0u) {
        draw_near_screen(g);
    } else {
        remove_object(g);
    }
}

static void change_map(Game *g) {
    uint8_t param = obj8(g, OBJ_PARAM);
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    uint16_t top = (uint16_t)(obj16(g, OBJ_Y) - rom16(g, INSTALLER_BLOCK_START_DATA_2 + (uint8_t)(param * 2u)));
    set_ram16(g, 0x002Eu, top);
    g->a = top;
    set_a8(g, rom8(g, INSTALLER_BLOCK_START_DATA_4 + param));
    change_blocks_at(g);
}

ROUTINE(installer_block_start) {
    set_obj8(g, OBJ_WEAKNESS, 0u);
    uint8_t twice = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, INSTALLER_BLOCK_START_SPRITE_SET + twice));
    uint8_t set = rom8(g, INSTALLER_BLOCK_START_DATA + twice);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + set)));
    set_obj8(g, BLOCK_SET, set);
    set_obj16(g, OBJ_HITBOX, rom16(g, INSTALLER_BLOCK_START_HITBOX + (uint8_t)(obj8(g, OBJ_PARAM) * 2u)));
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, rom8(g, INSTALLER_BLOCK_START_DATA_3 + obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_STATE, 2u);
    uint16_t lead = (obj8(g, OBJ_ATTR) & 0x40u) != 0u ? 0xFFF8u : 0x0008u;
    set_obj16(g, BLOCK_LEAD, lead);
    add_obj16(g, OBJ_X, lead);
    change_map(g);
    installer_block_run(g);
}

static bool is_machine_near(Game *g) {
    uint16_t machine = obj16(g, BLOCK_MACHINE);
    if ((slot16(g, machine, MACHINE_WAIT) & 0x00FFu) == 0u) {
        return false;
    }
    uint16_t distance = (uint16_t)(slot16(g, machine, MACHINE_TARGET_X) - obj16(g, OBJ_X));
    if ((distance & 0x8000u) != 0u) {
        distance = (uint16_t)(0u - distance);
    }
    return is_below(distance, 0x0018u);
}

static bool is_carried_by_machine(Game *g) {
    uint16_t rider = obj16(g, BLOCK_RIDER);
    if (slot8(g, rider, OBJ_ACTIVE) == 0u || slot8(g, rider, OBJ_TYPE) != 4u) {
        return false;
    }
    uint16_t machine = obj16(g, BLOCK_MACHINE);
    if (slot8(g, machine, OBJ_TYPE) != 6u || (slot8(g, machine, MACHINE_FLAGS) & 0x7Fu) != 0u) {
        return false;
    }
    if ((slot8(g, machine, MACHINE_FLAGS) & 0x80u) != 0u) {
        return true;
    }
    uint8_t wait = slot8(g, machine, MACHINE_WAIT);
    return (wait & 0x80u) != 0u || wait == 0u;
}

static void stand_on(Game *g) {
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        platform_push_player(g);
        touch_player(g);
    }
}

static bool is_machine_held(Game *g) {
    return (slot8(g, obj16(g, BLOCK_MACHINE), MACHINE_FLAGS) & 0x01u) != 0u;
}

static bool ride(Game *g) {
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        platform_push_player(g);
        touch_player(g);
        if (obj8(g, OBJ_CONTACT) != 0u) {
            carry_player(g);
        }
    }
    if (!is_machine_held(g)) {
        move_object_x(g);
    }
    step_anim(g);
    if ((obj8(g, OBJ_X) & 0x0Fu) == 8u && obj8(g, OBJ_Y_SPEED) != 0u && !is_machine_held(g)) {
        installer_block_draw_on_map(g);
    }
    uint16_t machine = obj16(g, BLOCK_MACHINE);
    if ((uint16_t)(slot16(g, machine, MACHINE_TARGET_X) + obj16(g, BLOCK_LEAD)) != obj16(g, OBJ_X)) {
        return false;
    }
    set_slot8(g, machine, MACHINE_FLAGS, slot8(g, machine, MACHINE_FLAGS) | 0x01u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    return true;
}

ROUTINE(installer_block_run) {
    bool near = is_machine_near(g);
    if (near) {
        uint16_t machine = obj16(g, BLOCK_MACHINE);
        set_slot8(g, machine, MACHINE_FLAGS, slot8(g, machine, MACHINE_FLAGS) & 0x7Fu);
        set_slot8(g, machine, MACHINE_WAIT, 0xFFu);
    }
    if (near || is_carried_by_machine(g)) {
        if (!ride(g)) {
            return;
        }
    } else {
        stand_on(g);
    }
    uint16_t machine = obj16(g, BLOCK_MACHINE);
    if (slot8(g, machine, OBJ_TYPE) == 6u) {
        set_slot8(g, machine, MACHINE_FLAGS, slot8(g, machine, MACHINE_FLAGS) | 0x80u);
    }
    uint16_t rider = obj16(g, BLOCK_RIDER);
    uint8_t side = obj8(g, OBJ_ATTR) & 0x40u;
    if (side == 0u) {
        side = 0x80u;
    }
    set_slot8(g, rider, RIDER_SIDES, slot8(g, rider, RIDER_SIDES) | side);
}

static void add_contact(Game *g, uint16_t sides) {
    set_ram16(g, WRAM_PLAYER_CONTACT, ram16(g, WRAM_PLAYER_CONTACT) | sides);
}

static void push_down_or_up(Game *g) {
    uint16_t sides = 0x0008u;
    uint16_t shift = ram16(g, 0x0006u);
    if ((ram16(g, 0x0002u) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_CONTACT, obj16(g, OBJ_CONTACT) | 0x0001u);
        sides = 0x0004u;
        if (shift >= 6u) {
            shift = 5u;
        }
        shift = (uint16_t)(0u - (uint16_t)(shift - 1u));
    } else if (shift >= 6u) {
        shift = 0u;
    }
    add_ram16(g, WRAM_PLAYER_Y, shift);
    add_contact(g, sides);
}

static uint8_t side_gap(Game *g) {
    uint8_t height = (uint8_t)(obj16(g, OBJ_Y) - ram16(g, PLAYER_SLOT + PLAYER_Y));
    set_ram8(g, 0x000Au, height);
    uint32_t bank = (uint32_t)g->db << 16;
    uint16_t box = ram16(g, PLAYER_SLOT + PLAYER_HITBOX);
    uint8_t reach = (uint8_t)(mem8(g, bank | (uint16_t)(box + 1u)) + mem8(g, bank | (uint16_t)(box + 3u)));
    set_ram8(g, 0x000Cu, reach);
    box = obj16(g, OBJ_HITBOX);
    uint16_t sum = (uint16_t)((uint8_t)(0u - mem8(g, bank | (uint16_t)(box + 1u))) + mem8(g, bank | (uint16_t)(box + 3u)));
    uint8_t gap = (uint8_t)((uint8_t)sum + reach + (sum >> 8) - height);
    return (gap & 0x80u) != 0u ? (uint8_t)(0u - gap) : gap;
}

static void push_sideways(Game *g) {
    bool flipped = (obj8(g, OBJ_ATTR) & 0x40u) != 0u;
    uint16_t sides = flipped ? 0x0002u : PLAYER_SLOT;
    uint16_t shift = ram16(g, 0x0004u);
    if (shift >= 6u) {
        shift = 5u;
    }
    shift--;
    if ((ram16(g, 0x0000u) & 0x8000u) != 0u) {
        if (!flipped) {
            sides = 0x0001u;
        }
        shift = (uint16_t)(0u - shift);
    }
    add_ram16(g, WRAM_PLAYER_X, shift);
    add_contact(g, sides);
}

ROUTINE(platform_push_player) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    if (ram16(g, 0x0004u) >= 8u) {
        push_down_or_up(g);
    }
    if (side_gap(g) >= 5u) {
        push_sideways(g);
    }
}

ROUTINE(installer_block_draw_on_map) {
    change_map(g);
}
