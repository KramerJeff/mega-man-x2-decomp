#include "helpers.h"

#define LIGHTNING_TIMER 0x33u
#define LIGHTNING_HIT 0x34u
#define FLASH_TIMER 0x35u
#define LIGHTNING_ARMED 0x36u
#define LIGHTNING_HELD 0x37u
#define TARGET_DISTANCE 0x38u
#define TARGET 0x3Au
#define ROD_TYPE 0x27u
#define ROD_CLAIMED 0x3Bu
#define ROD_LIST 0x0D18u
#define ROD_LIST_END 0x10D8u
#define ROD_SIZE 0x40u
#define STRIKES (WRAM_SCENE_VARS + 11u)
#define TAIL_TYPE 0x0Au

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static uint32_t rod_field(const Game *g, uint32_t field) {
    return 0x060000u + obj16(g, TARGET) + field;
}

static void set_brightness(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

static void flash_up(Game *g, uint8_t level) {
    set_brightness(g, level);
    add_obj8(g, OBJ_STEP, 2);
}

static void fade(Game *g, uint8_t amount) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) - amount);
    if (level & 0x80u) {
        set_phase(g, 0u);
        level = 0u;
    }
    set_brightness(g, level);
}

static bool counted_down(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

ROUTINE(update_lightning) {
    set_obj8(g, LIGHTNING_HELD, 0u);
    lightning_check_player_area(g);
    if (obj8(g, LIGHTNING_HELD) != 0u) {
        return;
    }
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lightning_start(g); break;
    case 2u: lightning_run(g); break;
    case 4u: lightning_remove(g); break;
    default: break;
    }
}

ROUTINE(lightning_remove) {
    remove_object(g);
}

ROUTINE(lightning_start) {
    init_object(g);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)LIGHTNING_START_HITBOX);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(lightning_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: lightning_wait(g); break;
    case 2u: lightning_far_flash(g); break;
    case 4u: lightning_strike(g); break;
    case 6u: lightning_near_flash(g); break;
    default: break;
    }
}

ROUTINE(lightning_wait) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: lightning_wait_begin(g); break;
    case 2u: lightning_wait_for_storm(g); break;
    case 4u: lightning_choose(g); break;
    default: break;
    }
}

ROUTINE(lightning_wait_begin) {
    set_obj8(g, LIGHTNING_TIMER, 0x78u);
    set_ram8(g, STRIKES, 0u);
    set_obj8(g, LIGHTNING_HIT, 0u);
    set_obj8(g, LIGHTNING_ARMED, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(lightning_wait_for_storm) {
    if (!counted_down(g, LIGHTNING_TIMER)) {
        return;
    }
    set_obj8(g, OBJ_STEP, 0u);
    if (ram8(g, WRAM_SCENE_VARS) == 3u && ram8(g, WRAM_SCENE_VARS + 2u) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(lightning_choose) {
    random(g);
    g->x = 4u;
    set_phase(g, 4u);
}

ROUTINE(lightning_choose_unused) {
    if ((uint8_t)g->a >= 0xB4u) {
        g->x = 2u;
    }
    set_phase(g, (uint8_t)g->x);
}

ROUTINE(lightning_far_flash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: lightning_far_flash_begin(g); break;
    case 2u: lightning_flash_dark_begin(g); break;
    case 4u: lightning_flash_dark_wait(g); break;
    case 6u: lightning_far_flash_begin(g); break;
    case 8u: lightning_far_flash_fade(g); break;
    default: break;
    }
}

ROUTINE(lightning_far_flash_begin) {
    flash_up(g, 0x10u);
}

ROUTINE(lightning_flash_dark_begin) {
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, FLASH_TIMER, 6u);
    set_brightness(g, 0u);
}

ROUTINE(lightning_flash_dark_wait) {
    if (counted_down(g, FLASH_TIMER)) {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(lightning_far_flash_fade) {
    fade(g, 2u);
}

ROUTINE(lightning_strike) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: lightning_strike_pick_target(g); break;
    case 2u: lightning_strike_begin(g); break;
    case 4u: lightning_strike_fall(g); break;
    case 6u: lightning_strike_land(g); break;
    default: break;
    }
    if (obj8(g, LIGHTNING_ARMED) == 0u) {
        return;
    }
    hurt_player_on_touch(g);
    if (obj8(g, LIGHTNING_HIT) == 0u) {
        lightning_hit_target(g);
    }
    draw_on_screen(g);
}

ROUTINE(lightning_strike_pick_target) {
    lightning_find_target(g);
    if (!g->c) {
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_phase(g, 2u);
}

ROUTINE(lightning_strike_begin) {
    if (mem8(g, rod_field(g, 0u)) == 0u || mem8(g, rod_field(g, OBJ_TYPE)) != ROD_TYPE) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_phase(g, 2u);
        return;
    }
    if (mem8(g, rod_field(g, ROD_CLAIMED)) != 0u) {
        return;
    }
    set_obj16(g, OBJ_X, mem16(g, rod_field(g, OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x20u));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    add_obj8(g, LIGHTNING_ARMED, 1);
    start_anim(g, 3u);
    play_sound_here(g, 0x2Bu);
    set_obj8(g, OBJ_PARAM, 0u);
    set_ram8(g, 0x0000u, 0x10u);
    set_ram8(g, 0x0001u, 0u);
    spawn_lightning_tail(g);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(lightning_strike_fall) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        add_ram8(g, STRIKES, 1);
        start_anim(g, 0x0Au);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(lightning_strike_land) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 6u);
    }
}

ROUTINE(lightning_near_flash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: lightning_near_flash_begin(g); break;
    case 2u: lightning_flash_dark_begin(g); break;
    case 4u: lightning_flash_dark_wait(g); break;
    case 6u: lightning_near_flash_begin(g); break;
    case 8u: lightning_near_flash_fade(g); break;
    default: break;
    }
}

ROUTINE(lightning_near_flash_begin) {
    flash_up(g, 0x1Fu);
}

ROUTINE(lightning_near_flash_fade) {
    fade(g, 4u);
}

ROUTINE(lightning_find_target) {
    uint16_t slot;
    uint16_t gap;
    set_obj16(g, TARGET_DISTANCE, 0x7FFFu);
    for (slot = ROD_LIST; slot < ROD_LIST_END; slot = (uint16_t)(slot + ROD_SIZE)) {
        if (ram8(g, slot + OBJ_ACTIVE) == 0u || ram8(g, slot + OBJ_TYPE) != ROD_TYPE) {
            continue;
        }
        gap = (uint16_t)(ram16(g, slot + OBJ_X) - ram16(g, WRAM_PLAYER_X));
        if (gap & 0x8000u) {
            gap = (uint16_t)-gap;
        }
        if (gap < obj16(g, TARGET_DISTANCE)) {
            set_obj16(g, TARGET_DISTANCE, gap);
            set_obj16(g, TARGET, slot);
        }
    }
    g->y = obj8(g, TARGET_DISTANCE);
    if (obj16(g, TARGET_DISTANCE) == 0x7FFFu) {
        g->x = (uint8_t)slot;
        g->c = true;
        return;
    }
    reg_write8(g, rod_field(g, ROD_CLAIMED), 1u);
    g->x = obj16(g, TARGET) & 0xFFu;
    g->c = false;
}

ROUTINE(lightning_hit_target) {
    uint16_t rod;
    touch_enemies(g);
    if (g->z || (uint8_t)g->a != ROD_TYPE) {
        return;
    }
    rod = ram16(g, 0x0000u);
    reg_write8(g, 0x060000u + rod + OBJ_STATE, 6u);
    reg_write8(g, 0x060000u + rod + OBJ_SUB_STATE, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    add_obj8(g, LIGHTNING_HIT, 1);
}

ROUTINE(spawn_lightning_tail) {
    uint16_t tail;
    find_item_slot(g);
    if (g->z) {
        tail = g->x;
        add_ram8(g, tail + OBJ_ACTIVE, 1);
        set_ram8(g, tail + OBJ_TYPE, TAIL_TYPE);
        set_ram8(g, tail + OBJ_PARAM, (uint8_t)(obj8(g, OBJ_PARAM) + 1u));
        set_ram8(g, tail + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, tail + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, tail + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, tail + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, tail + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - ram16(g, 0x0000u)));
        set_ram16(g, tail + OBJ_X_SPEED, 0u);
        set_ram16(g, tail + OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED));
        set_ram8(g, tail + OBJ_X_ACCEL, 0u);
        set_ram8(g, tail + OBJ_Y_ACCEL, obj8(g, OBJ_Y_ACCEL));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(lightning_check_player_area) {
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    if (x >= 0x1780u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (x >= 0x1500u) {
        add_obj8(g, LIGHTNING_HELD, 1);
    }
}
