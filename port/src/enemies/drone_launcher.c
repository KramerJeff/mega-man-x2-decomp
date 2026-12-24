#include "helpers.h"

#define BOSS_PALETTE 0x33u
#define BOSS_TIMER 0x34u
#define BOSS_OLD_CAMERA_MAX 0x35u
#define BOSS_LAUNCH_DELAY 0x37u
#define BOSS_FLASH 0x39u
#define BOSS_WALL_STAGE 0x3Au
#define BOSS_OLD_PHASE 0x3Bu
#define ARENA_X 0x0B00u
#define ARENA_TRIGGER_X 0x0B30u
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu
#define SHOT_LIST 0x10D8u
#define SHOT_LIST_END 0x1318u
#define SHOT_SIZE 0x40u
#define SHOT_HIT_DONE 0x30u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void throw_debris(Game *g, uint8_t kind) {
    g->y = kind;
    spawn_debris_tinted(g);
}

static void launch_drone(Game *g) {
    find_enemy_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x4Cu);
    }
}

static void change_wall(Game *g, uint8_t change) {
    set_ram16(g, BLOCK_X, (uint16_t)(obj16(g, OBJ_X) & 0xFFF0u));
    set_ram16(g, BLOCK_Y, (uint16_t)(obj16(g, OBJ_Y) & 0xFFF0u));
    set_a8(g, change);
    change_blocks_at(g);
}

static uint8_t weakness(Game *g, uint8_t calm) {
    return obj8(g, BOSS_FLASH) != 0u ? 5u : calm;
}

ROUTINE(update_drone_launcher) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drone_launcher_enter(g); break;
    case 2u: drone_launcher_fight(g); break;
    case 4u: drone_launcher_dying(g); break;
    default: break;
    }
}

ROUTINE(drone_launcher_enter) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drone_launcher_start(g); break;
    case 2u: drone_launcher_wait_for_player(g); break;
    case 4u: drone_launcher_wait_camera(g); break;
    default: break;
    }
    if ((obj8(g, OBJ_STATE) | obj8(g, OBJ_SUB_STATE)) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(drone_launcher_start) {
    if (ram8(g, 0x0040u) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_phase(g, 2u);
    set_obj8(g, BOSS_PALETTE, (uint8_t)(obj8(g, OBJ_ATTR) & 0x0Eu));
    set_obj8(g, OBJ_HEALTH, 0x14u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, BOSS_FLASH, 0u);
    set_obj8(g, BOSS_WALL_STAGE, 0u);
    set_ram8(g, WRAM_SCENE_VARS, 0u);
    start_anim(g, 0u);
    set_obj16(g, BOSS_LAUNCH_DELAY, 0x0500u);
    drone_launcher_wait_for_player(g);
}

ROUTINE(drone_launcher_wait_for_player) {
    if ((uint16_t)(ARENA_TRIGGER_X - ram16(g, WRAM_PLAYER_X)) & 0x8000u) {
        return;
    }
    set_obj16(g, BOSS_OLD_CAMERA_MAX, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ARENA_X);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ARENA_X);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(drone_launcher_wait_camera) {
    if (ram16(g, WRAM_CAMERA_X) == ARENA_X) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

static void begin_flinch(Game *g, uint8_t flash) {
    set_obj8(g, BOSS_FLASH, flash);
    set_obj8(g, BOSS_OLD_PHASE, obj8(g, OBJ_SUB_STATE));
    set_phase(g, 4u);
}

static void take_weak_point_hit(Game *g) {
    take_shot_hits(g);
    if (g->z) {
        return;
    }
    set_obj8(g, BOSS_FLASH, 0x1Eu);
    set_ram8(g, 0x0000u, 2u);
    throw_debris(g, 0x0Cu);
    throw_debris(g, 0x0Du);
    begin_flinch(g, 0x1Eu);
}

static void take_body_hit(Game *g) {
    set_obj8(g, OBJ_WEAKNESS, weakness(g, 8u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRONE_LAUNCHER_FIGHT_HITBOX_2);
    take_shot_hits(g);
    if (!g->z) {
        begin_flinch(g, 0x3Cu);
    }
}

static void take_hits(Game *g) {
    uint8_t shot;
    find_touching_shot(g);
    if (g->z) {
        return;
    }
    for (g->x = 0u;; g->x = (uint8_t)(g->x + 1u)) {
        shot = rom8(g, DRONE_LAUNCHER_FIGHT_DATA + g->x);
        if (shot & 0x80u) {
            take_body_hit(g);
            return;
        }
        if (shot == ram8(g, WRAM_HIT_SHOT_TYPE)) {
            take_weak_point_hit(g);
            return;
        }
    }
}

ROUTINE(drone_launcher_fight) {
    uint16_t delay = obj16(g, BOSS_LAUNCH_DELAY);
    if (delay == 1u) {
        launch_drone(g);
    }
    delay = (uint16_t)(delay - 1u);
    if (delay & 0x8000u) {
        delay++;
    }
    set_obj16(g, BOSS_LAUNCH_DELAY, delay);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BOSS_PALETTE)));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drone_launcher_launch(g); break;
    case 2u: drone_launcher_idle(g); break;
    case 4u: drone_launcher_flinch(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, weakness(g, 0x18u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRONE_LAUNCHER_FIGHT_HITBOX);
    hurt_player_on_touch(g);
    take_hits(g);
    if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    drone_launcher_break_wall(g);
    drone_launcher_flash(g);
    draw_on_screen(g);
}

ROUTINE(drone_launcher_launch) {
    launch_drone(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_phase(g, 2u);
    step_anim(g);
}

ROUTINE(drone_launcher_idle) {
    step_anim(g);
}

ROUTINE(drone_launcher_flinch) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: drone_launcher_flinch_start(g); break;
    case 2u: drone_launcher_flinch_wait(g); break;
    default: break;
    }
}

ROUTINE(drone_launcher_flinch_start) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 1u);
    drone_launcher_flinch_wait(g);
}

ROUTINE(drone_launcher_flinch_wait) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, BOSS_OLD_PHASE));
        start_anim(g, 0u);
    }
    step_anim(g);
}

ROUTINE(drone_launcher_dying) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drone_launcher_dying_start(g); break;
    case 2u: drone_launcher_dying_blasts(g); break;
    case 4u: drone_launcher_dying_end(g); break;
    default: break;
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x01u) {
        draw_on_screen(g);
    }
}

ROUTINE(drone_launcher_dying_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BOSS_PALETTE)));
    add_ram8(g, WRAM_SCENE_VARS, 1);
    set_obj8(g, BOSS_TIMER, 0x78u);
    drone_launcher_dying_blasts(g);
}

ROUTINE(drone_launcher_dying_blasts) {
    add_obj8(g, BOSS_TIMER, -1);
    if (obj8(g, BOSS_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    if ((obj8(g, BOSS_TIMER) & 0x03u) == 0u) {
        set_ram8(g, 0x0000u, 2u);
        throw_debris(g, 0x0Cu);
        throw_debris(g, 0x0Du);
    }
    set_ram16(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0x0012u);
    set_ram16(g, 0x0006u, 0x0020u);
    set_ram8(g, 0x0008u, 0x07u);
    spawn_random_explosions(g);
}

ROUTINE(drone_launcher_dying_end) {
    set_ram8(g, 0x0000u, 0u);
    throw_debris(g, 0x09u);
    throw_debris(g, 0x0Au);
    throw_debris(g, 0x0Bu);
    throw_debris(g, 0x0Bu);
    throw_debris(g, 0x0Bu);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, obj16(g, BOSS_OLD_CAMERA_MAX));
    change_wall(g, 0x0Du);
    add_ram8(g, WRAM_SCENE_VARS, 1);
    set_a8(g, 1u);
    drop_random_item(g);
    remove_object(g);
}

ROUTINE(drone_launcher_fire) {
    uint16_t slot;
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    slot = g->x;
    add_ram8(g, slot, 1);
    set_ram8(g, slot + 0x0Au, 0x24u);
    set_ram8(g, slot + 0x0Bu, 0u);
    set_ram8(g, slot + 0x11u, obj8(g, 0x11u));
    set_ram8(g, slot + 0x05u, obj8(g, 0x05u));
    set_ram8(g, slot + 0x08u, obj8(g, 0x08u));
}

ROUTINE(find_touching_shot) {
    uint16_t slot;
    for (slot = SHOT_LIST; slot < SHOT_LIST_END; slot = (uint16_t)(slot + SHOT_SIZE)) {
        if (ram8(g, slot) == 0u || ram8(g, slot + SHOT_HIT_DONE) != 0u) {
            continue;
        }
        g->x = slot;
        check_overlap(g);
        if (!g->c) {
            continue;
        }
        set_ram8(g, WRAM_HIT_SHOT_TYPE, ram8(g, slot + 0x0Au));
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_a8(g, 1u);
        g->z = false;
        return;
    }
    g->x = (uint8_t)slot;
    g->y &= 0xFFu;
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(spawn_debris_tinted) {
    uint16_t slot;
    uint16_t x = g->x;
    uint8_t kind = (uint8_t)g->y;
    find_effect_slot(g);
    if (g->z) {
        slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x37u);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + ram8(g, 0x0000u)));
        set_ram8(g, slot + OBJ_PARAM, (uint8_t)(kind | 0x80u));
        set_ram16(g, slot + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = x;
}

ROUTINE(drone_launcher_flash) {
    uint8_t plain;
    if (obj8(g, BOSS_FLASH) == 0u) {
        return;
    }
    plain = (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, BOSS_PALETTE));
    set_obj8(g, OBJ_ATTR, plain);
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x02u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(plain & ~0x0Eu));
    }
    add_obj8(g, BOSS_FLASH, -1);
    if (obj8(g, BOSS_FLASH) == 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, BOSS_PALETTE)));
    }
}

ROUTINE(drone_launcher_break_wall) {
    uint8_t health = (uint8_t)(obj8(g, OBJ_HEALTH) & 0x7Fu);
    uint8_t limit = rom8(g, DRONE_LAUNCHER_BREAK_WALL_DATA + obj8(g, BOSS_WALL_STAGE));
    if (!((uint8_t)(health - limit) & 0x80u)) {
        return;
    }
    set_ram8(g, 0x0000u, 2u);
    throw_debris(g, 0x0Cu);
    throw_debris(g, 0x0Cu);
    throw_debris(g, 0x0Du);
    throw_debris(g, 0x0Du);
    throw_debris(g, 0x0Du);
    change_wall(g, 0x0Cu);
    add_obj8(g, BOSS_WALL_STAGE, 1);
}
