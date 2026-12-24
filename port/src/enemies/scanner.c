#include "helpers.h"

#define SCANNER_FORM 0x33u
#define SCANNER_TIMER 0x34u
#define SCANNER_PARTS 0x35u
#define SCANNER_BLINK_TIMER 0x36u
#define SCANNER_BLINK_MASK 0x37u
#define SCANNER_TARGET_X 0x38u
#define SCANNER_TARGET_Y 0x3Au
#define SCANNER_LIMIT_X 0x3Cu
#define SCAN_COUNT (WRAM_SCENE_VARS + 6u)
#define SCANNER_HITBOXES 0xD46Au
#define NEAR 0x0018u

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void start_leaving(Game *g, uint8_t timer) {
    set_obj8(g, SCANNER_BLINK_TIMER, timer);
    set_obj8(g, SCANNER_BLINK_MASK, 3u);
    set_phase(g, 4u);
}

ROUTINE(update_scanner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scanner_start(g); break;
    case 2u: scanner_run(g); break;
    case 4u: scanner_remove(g); break;
    default: break;
    }
}

ROUTINE(scanner_start) {
    uint8_t which;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        if (ram16(g, WRAM_PLAYER_X) >= rom16(g, SCANNER_START_DATA + g->x)) {
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    which = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    g->x = which;
    g->y = (uint8_t)(which * 2u);
    set_obj16(g, SCANNER_LIMIT_X, rom16(g, SCANNER_START_DATA_2 + which));
    set_obj16(g, OBJ_X, rom16(g, SCANNER_START_X + g->y));
    set_obj16(g, OBJ_Y, rom16(g, SCANNER_START_Y + g->y));
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, SCANNER_FORM, 0u);
        set_ram8(g, SCAN_COUNT, 0u);
    }
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 0x0Au);
    set_obj8(g, SCANNER_BLINK_TIMER, 0x18u);
    set_obj8(g, SCANNER_BLINK_MASK, 7u);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(scanner_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scanner_appear(g); break;
    case 2u: scanner_chase(g); break;
    case 4u: scanner_leave(g); break;
    case 6u: scanner_scan(g); break;
    default: break;
    }
}

ROUTINE(scanner_appear) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scanner_spawn_corners(g); break;
    case 2u: scanner_wait_corners(g); break;
    case 4u: scanner_spawn_arrows(g); break;
    case 6u: scanner_wait_arrows(g); break;
    case 8u: scanner_open(g); break;
    case 10u: scanner_appear_done(g); break;
    default: break;
    }
    add_obj8(g, SCANNER_BLINK_TIMER, -1);
    if (obj8(g, SCANNER_BLINK_TIMER) == 0u) {
        set_obj8(g, SCANNER_BLINK_MASK, obj8(g, SCANNER_BLINK_MASK) >> 1);
        if (obj8(g, SCANNER_BLINK_MASK) == 0u) {
            set_phase(g, 2u);
            return;
        }
        set_obj8(g, SCANNER_BLINK_TIMER, 0x18u);
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & obj8(g, SCANNER_BLINK_MASK)) {
        draw_on_screen(g);
    }
}

static void add_parts(Game *g, int last, uint8_t kind) {
    for (int i = last; i >= 0; i--) {
        find_item_slot(g);
        if (!g->z) {
            break;
        }
        init_scanner_part(g);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(i | kind));
    }
    g->x &= 0xFFu;
}

ROUTINE(scanner_spawn_corners) {
    set_obj8(g, SCANNER_PARTS, 0u);
    add_parts(g, 3, 4u);
    set_step(g, 2u);
}

ROUTINE(scanner_wait_corners) {
    if (obj8(g, SCANNER_PARTS) == 0u) {
        set_step(g, 4u);
    }
}

ROUTINE(scanner_spawn_arrows) {
    set_obj8(g, SCANNER_PARTS, 0u);
    add_parts(g, 3, 0u);
    set_step(g, 6u);
}

ROUTINE(scanner_wait_arrows) {
    if (obj8(g, SCANNER_PARTS) == 0u) {
        set_obj8(g, SCANNER_PARTS, 0xFFu);
        start_anim(g, (uint8_t)(obj8(g, SCANNER_FORM) + 4u));
        set_step(g, 8u);
    }
}

ROUTINE(scanner_open) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, obj8(g, SCANNER_FORM));
        set_ram16(g, 0x0000u, obj8(g, SCANNER_FORM));
        set_obj16(g, OBJ_HITBOX, (uint16_t)(obj8(g, SCANNER_FORM) * 5u + SCANNER_HITBOXES));
        set_step(g, 0x0Au);
    }
}

ROUTINE(scanner_appear_done) {
    (void)g;
}

ROUTINE(scanner_chase) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scanner_chase_aim(g); break;
    case 2u: scanner_chase_move(g); break;
    case 4u: scanner_chase_overshoot(g); break;
    case 6u: scanner_chase_pause(g); break;
    case 8u: scanner_player_escaped(g); break;
    default: break;
    }
    if (ram8(g, WRAM_BOSS_BEATEN) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        g->x = 0x09D8u;
        check_overlap(g);
        g->x &= 0xFFu;
        if (g->c) {
            set_phase(g, 6u);
        }
    }
    draw_on_screen(g);
}

ROUTINE(scanner_chase_aim) {
    set_obj16(g, SCANNER_TARGET_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, SCANNER_TARGET_Y, ram16(g, WRAM_PLAYER_Y));
    set_step(g, 2u);
}

static void check_player_passed(Game *g) {
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, SCANNER_LIMIT_X)) {
        start_anim(g, (uint8_t)(obj8(g, SCANNER_FORM) + 0x13u));
        set_step(g, 8u);
    }
}

static uint16_t distance(uint16_t a, uint16_t b) {
    uint16_t difference = (uint16_t)(a - b);
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

ROUTINE(scanner_chase_move) {
    scanner_move_to_target(g);
    if (distance(obj16(g, OBJ_X), obj16(g, SCANNER_TARGET_X)) < NEAR &&
        distance(obj16(g, OBJ_Y), obj16(g, SCANNER_TARGET_Y)) < NEAR) {
        set_obj8(g, SCANNER_TIMER, 5u);
        set_step(g, 4u);
    }
    check_player_passed(g);
}

ROUTINE(scanner_chase_overshoot) {
    scanner_move_to_target(g);
    add_obj8(g, SCANNER_TIMER, -1);
    if (obj8(g, SCANNER_TIMER) == 0u) {
        set_obj8(g, SCANNER_TIMER, 0x0Fu);
        set_step(g, 6u);
    }
    check_player_passed(g);
}

ROUTINE(scanner_chase_pause) {
    step_anim(g);
    add_obj8(g, SCANNER_TIMER, -1);
    if (obj8(g, SCANNER_TIMER) == 0u) {
        set_step(g, 0u);
    }
    check_player_passed(g);
}

ROUTINE(scanner_player_escaped) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        if (obj8(g, SCANNER_FORM) != 2u) {
            add_obj8(g, SCANNER_FORM, 1);
        }
        start_leaving(g, 0x20u);
    }
}

ROUTINE(scanner_leave) {
    uint8_t mask;
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scanner_spawn_next(g); break;
    case 2u: scanner_wait_scatter(g); break;
    case 4u: scanner_leave_done(g); break;
    default: break;
    }
    add_obj8(g, SCANNER_BLINK_TIMER, -1);
    if (obj8(g, SCANNER_BLINK_TIMER) == 0u) {
        mask = obj8(g, SCANNER_BLINK_MASK);
        if (mask & 0x80u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, SCANNER_BLINK_MASK, (uint8_t)(mask | 0x80u));
        set_obj8(g, SCANNER_BLINK_TIMER, 0x20u);
    }
    mask = obj8(g, SCANNER_BLINK_MASK);
    if (mask & 0x80u) {
        if ((mask & 0x0Fu & ram8(g, WRAM_FRAME_COUNTER)) == 0u) {
            draw_on_screen(g);
        }
    } else if ((mask & ram8(g, WRAM_FRAME_COUNTER)) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(scanner_spawn_next) {
    if (obj8(g, OBJ_PARAM) != 2u) {
        find_enemy_slot(g);
        if (g->z) {
            uint16_t next = g->x;
            add_ram8(g, next + OBJ_ACTIVE, 1);
            set_ram8(g, next + OBJ_TYPE, 0x3Du);
            set_ram8(g, next + OBJ_PARAM, (uint8_t)(obj8(g, OBJ_PARAM) + 1u));
            set_ram8(g, next + SCANNER_FORM, obj8(g, SCANNER_FORM));
        }
        g->x &= 0xFFu;
    }
    scanner_scatter_parts(g);
}

ROUTINE(scanner_scatter_parts) {
    set_obj8(g, SCANNER_PARTS, 0u);
    add_parts(g, 7, 0x80u);
    start_anim(g, 0x0Au);
    set_step(g, 2u);
}

ROUTINE(scanner_wait_scatter) {
    if (obj8(g, SCANNER_PARTS) == 4u) {
        set_obj8(g, SCANNER_PARTS, 0xFFu);
        set_step(g, 4u);
    }
}

ROUTINE(scanner_leave_done) {
    (void)g;
}

ROUTINE(scanner_scan) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scanner_scan_freeze(g); break;
    case 2u: scanner_scan_centre(g); break;
    case 4u: scanner_scan_flash(g); break;
    case 6u: scanner_scan_read(g); break;
    case 8u: scanner_scan_unfreeze(g); break;
    case 10u: scanner_scan_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

static void set_freeze(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FREEZE_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMIES, value);
    set_ram8(g, WRAM_FREEZE_ITEMS, value);
    set_ram8(g, WRAM_FREEZE_EFFECTS, value);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, value);
    set_ram8(g, WRAM_FREEZE_CAMERA, value);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, value);
}

ROUTINE(scanner_scan_freeze) {
    player_hold_for_scene(g);
    set_freeze(g, 0x7Fu);
    set_obj8(g, OBJ_ACTIVE, 0x80u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    g->y = 0x80u;
    set_a8(g, 0xFFu);
    sound_queue_long(g);
    set_step(g, 2u);
}

static bool step_towards(Game *g, uint32_t field, uint16_t target) {
    uint16_t value = obj16(g, field);
    if (value == target) {
        return false;
    }
    set_obj16(g, field, (uint16_t)(value < target ? value + 1u : value - 1u));
    return true;
}

ROUTINE(scanner_scan_centre) {
    uint8_t moved = step_towards(g, OBJ_X, ram16(g, WRAM_PLAYER_X)) ? 1u : 0u;
    if (step_towards(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y))) {
        moved++;
    }
    g->x = moved;
    if (moved == 0u) {
        scanner_scan_darken(g);
    }
}

ROUTINE(scanner_scan_darken) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x83u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_step(g, 4u);
}

static uint8_t set_shade(Game *g, uint8_t shade) {
    set_ram8(g, WRAM_FIXED_RED, shade);
    set_ram8(g, WRAM_FIXED_GREEN, shade);
    set_ram8(g, WRAM_FIXED_BLUE, shade);
    return shade;
}

ROUTINE(scanner_scan_flash) {
    if (set_shade(g, (uint8_t)(ram8(g, WRAM_FIXED_RED) + 1u)) == 0x10u) {
        set_obj8(g, SCANNER_TIMER, 0x3Cu);
        start_anim(g, (uint8_t)(obj8(g, SCANNER_FORM) + 7u));
        set_step(g, 6u);
    }
}

ROUTINE(scanner_scan_read) {
    step_anim(g);
    scanner_play_scan_sound(g);
    add_obj8(g, SCANNER_TIMER, -1);
    if (obj8(g, SCANNER_TIMER) == 0u) {
        if (ram8(g, SCAN_COUNT) != 3u) {
            add_ram8(g, SCAN_COUNT, 1);
        }
        set_step(g, 8u);
    }
}

ROUTINE(scanner_scan_unfreeze) {
    if (set_shade(g, (uint8_t)(ram8(g, WRAM_FIXED_RED) - 1u)) != 0u) {
        return;
    }
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    player_resume(g);
    set_freeze(g, 0u);
    set_obj8(g, OBJ_ACTIVE, 1u);
    g->y = 0xFFu;
    set_a8(g, 0xFEu);
    sound_queue_long(g);
    start_anim(g, 0x15u);
    set_step(g, 0x0Au);
}

ROUTINE(scanner_scan_end) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_leaving(g, 0x20u);
    }
}

ROUTINE(scanner_remove) {
    remove_object(g);
}

ROUTINE(scanner_move_to_target) {
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0004u, obj16(g, SCANNER_TARGET_X));
    set_ram16(g, 0x0006u, obj16(g, SCANNER_TARGET_Y));
    direction_between(g);
    g->x = (uint8_t)((uint8_t)g->a * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SINE_TABLE + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, COSINE_TABLE + g->x));
    move_object(g);
    step_anim(g);
}

ROUTINE(init_scanner_part) {
    uint16_t part = g->x;
    add_obj8(g, SCANNER_PARTS, 1);
    add_ram8(g, part + OBJ_ACTIVE, 1);
    set_ram8(g, part + OBJ_TYPE, 0x14u);
    set_ram8(g, part + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, part + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_ram8(g, part + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_ram16(g, part + OBJ_PROBE_X, obj16(g, OBJ_X));
    set_ram16(g, part + OBJ_TERRAIN_TOUCH, obj16(g, OBJ_Y));
    set_ram16(g, part + OBJ_WALL_TILE, g->dp);
}

ROUTINE(scanner_play_scan_sound) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) {
        set_obj8(g, OBJ_FRAME_FLAGS, 0u);
        play_sound_here(g, 0x75u);
    }
}
