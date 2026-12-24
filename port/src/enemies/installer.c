#include "helpers.h"

#define INSTALLER_SPOT_X 0x33u
#define INSTALLER_SPOT_Y 0x35u
#define INSTALLER_TIMER 0x37u
#define INSTALLER_DIRECTION 0x38u
#define INSTALLER_ARM 0x39u
#define INSTALLER_OTHER_ARM 0x3Bu
#define INSTALLER_SCRIPT 0x3Du
#define INSTALLER_ARRIVALS 0x3Eu
#define INSTALLERS (WRAM_SCENE_VARS + 11u)
#define INSTALLER_DONE (WRAM_SCENE_VARS + 10u)
#define INSTALLER_GONE_FLAG 0x1F5Eu
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu
#define ARM_OWNER 0x1Eu
#define ARM_FLAGS 0x37u

static uint8_t arm8(Game *g, uint32_t arm, uint32_t field) {
    return mem8(g, 0x060000u + obj16(g, arm) + field);
}

static void set_arm8(Game *g, uint32_t arm, uint32_t field, uint8_t value) {
    reg_write8(g, 0x060000u + obj16(g, arm) + field, value);
}

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
}

static void move_and_animate(Game *g) {
    move_object(g);
    step_anim(g);
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t gap = (uint16_t)(from - to);
    return (gap & 0x8000u) ? (uint16_t)-gap : gap;
}

static void head_for_spot(Game *g) {
    installer_direction_to_spot(g);
    set_obj16(g, INSTALLER_DIRECTION, g->a);
}

static void fly_off_randomly(Game *g) {
    uint8_t entry;
    entry = random8(g) & 0x3Cu;
    g->x = entry;
    set_obj8(g, OBJ_X_SPEED, rom8(g, INSTALLER_FLY_TO_SPOT_X_SPEED + entry));
    set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, INSTALLER_BUILD_X_SPEED + entry));
    set_obj8(g, OBJ_Y_SPEED, rom8(g, INSTALLER_FLY_TO_SPOT_Y_SPEED + entry));
    set_obj8(g, OBJ_Y_SPEED + 1u, rom8(g, INSTALLER_BUILD_Y_SPEED + entry));
}

static void throw_debris(Game *g, uint8_t kind) {
    g->y = kind;
    spawn_debris(g);
}

static void take_damage(Game *g) {
    take_shot_hits(g);
    if (g->z) {
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    if ((obj8(g, OBJ_HEALTH) & 0x7Fu) != 0u) {
        return;
    }
    spawn_explosion(g);
    throw_debris(g, 6u);
    throw_debris(g, 6u);
    throw_debris(g, 6u);
    if (obj8(g, OBJ_STATE) != 6u) {
        throw_debris(g, 7u);
        throw_debris(g, 7u);
    }
    set_a8(g, 2u);
    drop_random_item(g);
    set_state(g, 0x0Au);
}

static bool player_between_arms(Game *g) {
    uint8_t contact;
    uint8_t phase;
    if ((uint8_t)(arm8(g, INSTALLER_ARM, 0u) | arm8(g, INSTALLER_OTHER_ARM, 0u)) == 0u) {
        return false;
    }
    if (arm8(g, INSTALLER_ARM, OBJ_TYPE) != 6u || arm8(g, INSTALLER_OTHER_ARM, OBJ_TYPE) != 6u) {
        return false;
    }
    contact = ram8(g, WRAM_PLAYER_CONTACT) & 0x03u;
    if (contact == 0u) {
        return false;
    }
    phase = ram8(g, WRAM_PLAYER_SUB_STATE);
    if (ram8(g, WRAM_PLAYER_STATE) == 2u && (phase == 0x26u || phase == 0x28u || phase == 0x2Au)) {
        return true;
    }
    return contact == 0x03u;
}

static void crush_player(Game *g) {
    if (!player_between_arms(g)) {
        return;
    }
    if (arm8(g, INSTALLER_ARM, ARM_FLAGS) & arm8(g, INSTALLER_OTHER_ARM, ARM_FLAGS) & 0x01u) {
        return;
    }
    set_ram8(g, WRAM_PLAYER_DAMAGE, 0x32u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    damage_player_knockback(g);
}

ROUTINE(update_installer) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, OBJ_X_ACCEL)));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: installer_start(g); break;
    case 0x02u: installer_wait(g); break;
    case 0x04u: installer_fly_to_spot(g); break;
    case 0x06u: installer_build(g); break;
    case 0x08u: installer_leave(g); break;
    case 0x0Au: installer_check_out_of_range(g); break;
    case 0x0Cu: installer_finish_at_once(g); break;
    case 0x0Eu: installer_fly_away(g); break;
    default: break;
    }
    if (obj8(g, OBJ_ACTIVE) == 0u) {
        return;
    }
    take_damage(g);
    crush_player(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (obj8(g, OBJ_STATE) != 0u && (obj8(g, OBJ_HEALTH) & 0x7Fu) != 0u && ram8(g, INSTALLERS) != 2u) {
        hurt_player_on_touch(g);
        draw_on_screen(g);
    }
}

ROUTINE(installer_remove) {
    set_ram8(g, INSTALLER_GONE_FLAG, 0u);
    remove_and_respawn(g);
}

static void set_up_arm(Game *g, uint16_t arm, uint8_t type) {
    set_ram8(g, arm + OBJ_TYPE, type);
    set_ram8(g, arm + OBJ_PARAM, 0u);
    set_ram8(g, arm + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, arm + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram16(g, arm + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, arm + OBJ_Y, obj16(g, OBJ_Y));
    set_ram16(g, arm + ARM_OWNER, g->dp);
}

static bool claim_arms(Game *g) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    set_ram16(g, 0x0000u, g->x);
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    find_effect_slot(g);
    if (!g->z) {
        g->x = ram16(g, 0x0000u);
        add_ram8(g, g->x + OBJ_ACTIVE, -1);
        return false;
    }
    set_ram16(g, 0x0002u, g->x);
    set_up_arm(g, ram16(g, 0x0000u), 3u);
    add_ram8(g, ram16(g, 0x0002u) + OBJ_ACTIVE, 1);
    set_up_arm(g, ram16(g, 0x0002u), 5u);
    return true;
}

ROUTINE(installer_start) {
    uint16_t entry;
    if (ram8(g, INSTALLERS) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_ram8(g, INSTALLERS, 1);
    init_object(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)(obj8(g, OBJ_ATTR) & 0x0Eu));
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)INSTALLER_START_HITBOX);
    entry = (uint16_t)(obj8(g, OBJ_PARAM) << 2);
    set_obj16(g, INSTALLER_SPOT_X, (uint16_t)(rom16(g, INSTALLER_START_DATA + entry) & 0xFFFEu));
    set_obj16(g, INSTALLER_SPOT_Y, (uint16_t)(rom16(g, INSTALLER_START_DATA_2 + entry) & 0xFFFEu));
    set_ram8(g, INSTALLER_DONE, 0u);
    start_anim(g, 1u);
    if (!claim_arms(g)) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        add_ram8(g, INSTALLER_DONE, 1);
        remove_and_respawn(g);
        set_ram8(g, INSTALLERS, 0u);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, INSTALLER_ARRIVALS, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    installer_wait(g);
}

ROUTINE(installer_wait) {
    if (distance(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)) < 0x60u && distance(ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_Y)) < 0x40u) {
        set_obj16(g, INSTALLER_TIMER, 1u);
        head_for_spot(g);
        start_anim(g, 2u);
        set_obj8(g, OBJ_HITBOX, 0x4Fu);
        set_state(g, 4u);
    }
    step_anim(g);
    installer_check_out_of_range(g);
}

ROUTINE(installer_fly_to_spot) {
    head_for_spot(g);
    g->x = (uint8_t)(g->a << 2);
    set_obj16(g, OBJ_X_SPEED, rom16(g, INSTALLER_FLY_TO_SPOT_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, INSTALLER_FLY_TO_SPOT_Y_SPEED + g->x));
    set_obj8(g, INSTALLER_TIMER, 0x1Eu);
    move_and_animate(g);
    installer_at_spot(g);
    if (g->z) {
        set_obj8(g, OBJ_X_SUB, 0u);
        set_obj8(g, OBJ_X, obj8(g, INSTALLER_SPOT_X));
        set_obj8(g, OBJ_X + 1u, obj8(g, INSTALLER_SPOT_X + 1u));
        set_obj8(g, OBJ_Y_SUB, 0u);
        set_obj8(g, OBJ_Y, obj8(g, INSTALLER_SPOT_Y));
        set_obj8(g, OBJ_Y + 1u, obj8(g, INSTALLER_SPOT_Y + 1u));
        set_state(g, 6u);
    }
    installer_check_out_of_range(g);
}

ROUTINE(installer_build) {
    if (obj8(g, OBJ_Y_ACCEL) == 0xC0u) {
        play_sound_here(g, 0x5Du);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    if ((uint8_t)(arm8(g, INSTALLER_ARM, OBJ_STATE) & arm8(g, INSTALLER_OTHER_ARM, OBJ_STATE)) == 4u) {
        add_obj8(g, INSTALLER_ARRIVALS, 1);
    }
    if (!(arm8(g, INSTALLER_ARM, ARM_FLAGS) & arm8(g, INSTALLER_OTHER_ARM, ARM_FLAGS) & 0x01u)) {
        set_arm8(g, INSTALLER_ARM, ARM_FLAGS, arm8(g, INSTALLER_ARM, ARM_FLAGS) & 0xFEu);
        set_arm8(g, INSTALLER_OTHER_ARM, ARM_FLAGS, arm8(g, INSTALLER_OTHER_ARM, ARM_FLAGS) & 0xFEu);
    }
    if ((uint8_t)(arm8(g, INSTALLER_ARM, OBJ_STATE) | arm8(g, INSTALLER_OTHER_ARM, OBJ_STATE)) == 8u) {
        set_state(g, 8u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        fly_off_randomly(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    step_anim(g);
    installer_check_out_of_range(g);
}

ROUTINE(installer_leave) {
    check_far_off_screen(g);
    if (!g->c) {
        move_and_animate(g);
        installer_check_out_of_range(g);
        return;
    }
    set_state(g, 0x0Au);
    add_ram8(g, INSTALLERS, 1);
}

ROUTINE(installer_check_out_of_range) {
    installer_out_of_range(g);
    if (!g->c) {
        return;
    }
    set_obj8(g, INSTALLER_SCRIPT, 0u);
    set_state(g, 0x0Cu);
    add_ram8(g, INSTALLER_DONE, 1);
    if ((obj8(g, OBJ_X_SPEED + 1u) | obj8(g, OBJ_Y_SPEED + 1u)) != 0u) {
        return;
    }
    start_anim(g, 2u);
    fly_off_randomly(g);
}

ROUTINE(installer_finish_at_once) {
    uint16_t script = (uint16_t)(obj8(g, OBJ_PARAM) << 1);
    uint16_t entry = (uint16_t)(obj8(g, INSTALLER_SCRIPT) + rom16(g, INSTALLER_FINISH_AT_ONCE_DATA + script));
    uint8_t change = rom8(g, INSTALLER_FINISH_AT_ONCE_DATA + entry);
    g->x = entry;
    if (change == 0xFFu) {
        set_state(g, 0x0Eu);
        return;
    }
    set_ram16(g, BLOCK_X, rom16(g, INSTALLER_FINISH_AT_ONCE_DATA_2 + entry));
    set_ram16(g, BLOCK_Y, rom16(g, INSTALLER_FINISH_AT_ONCE_DATA_3 + entry));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, change);
    change_blocks_at(g);
    add_obj8(g, INSTALLER_SCRIPT, 5);
    move_and_animate(g);
}

ROUTINE(installer_fly_away) {
    check_far_off_screen(g);
    if (!g->c) {
        move_and_animate(g);
        return;
    }
    remove_and_respawn(g);
    set_ram8(g, INSTALLERS, 0u);
}

ROUTINE(installer_direction_to_spot) {
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0004u, obj16(g, INSTALLER_SPOT_X));
    set_ram16(g, 0x0006u, obj16(g, INSTALLER_SPOT_Y));
    direction_between(g);
    g->a = (uint16_t)(((uint16_t)(g->a + 1u) & 0x001Fu) >> 1);
}

ROUTINE(installer_at_spot) {
    uint16_t gap = distance(obj16(g, OBJ_X), obj16(g, INSTALLER_SPOT_X)) & 0xFFFCu;
    if (gap == 0u) {
        gap = distance(obj16(g, OBJ_Y), obj16(g, INSTALLER_SPOT_Y)) & 0xFFFCu;
    }
    g->z = gap == 0u;
}

ROUTINE(installer_out_of_range) {
    uint16_t across = (uint16_t)(obj16(g, INSTALLER_SPOT_X) - ram16(g, WRAM_CAMERA_X) + 0x80u);
    uint16_t margin;
    if (across >= 0x0200u) {
        g->c = true;
        return;
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) << 1);
    margin = rom16(g, INSTALLER_OUT_OF_RANGE_DATA + g->x);
    set_ram16(g, 0x0000u, (uint16_t)(margin * 2u + 0xE0u));
    g->c = (uint16_t)(obj16(g, INSTALLER_SPOT_Y) - ram16(g, WRAM_PLAYER_Y) + margin) >= ram16(g, 0x0000u);
}

ROUTINE(spawn_debris) {
    uint16_t x = g->x;
    uint8_t kind = (uint8_t)g->y;
    uint16_t piece;
    find_effect_slot(g);
    if (g->z) {
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
        set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(kind | 0x80u));
        set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = x;
}
