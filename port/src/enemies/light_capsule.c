#include "helpers.h"

#define CAPSULE_TIMER 0x33u
#define SPARK_LEVEL 0x34u
#define SPARK_TIMER 0x35u
#define SPARK_COUNT 0x36u
#define FLASH_TIMER 0x37u
#define FLASH_PERIOD 0x38u
#define FLASH_COLOUR 0x39u
#define FLASH_COUNT 0x3Au
#define DEMO_STEP 0x3Bu
#define DEMO_TIMER 0x3Cu
#define DEMO_PAD 0x3Du
#define DEMO_PAD_HIGH 0x3Eu
#define SAVED_CAMERA 0x1F000u
#define SAVED_PAD_CONFIG 0x1F008u
#define PAD_CONFIG_SIZE 6u
#define FINAL_STAGE 0x0Bu
#define OPEN_HITBOX 0xD6C9u
#define SECOND_HITBOX 0xD6CDu
#define ENTRY_HITBOX 0xD6E9u
#define CAPSULE_HITBOX 0xD6EDu

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_step(g, 0u);
}

static bool first_step(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static bool counted_down(Game *g) {
    add_obj8(g, CAPSULE_TIMER, -1);
    return obj8(g, CAPSULE_TIMER) == 0u;
}

static uint16_t stage_entry(const Game *g) {
    return (uint16_t)(ram8(g, WRAM_STAGE) * 4u);
}

static void sound_long(Game *g, uint8_t command) {
    set_a8(g, command);
    sound_queue_long(g);
}

static void push_and_touch(Game *g, uint16_t base) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)((obj16(g, OBJ_FRAME_FLAGS) & 0x000Fu) + base));
    push_player_out(g);
    light_capsule_next_hitbox(g);
    touch_player(g);
}

static void spawn_part(Game *g, uint8_t step) {
    set_a8(g, step);
    light_capsule_spawn_armour_part(g);
}

static void sparks(Game *g, uint8_t fading) {
    set_a8(g, fading);
    light_capsule_spawn_sparks(g);
}

static void flash(Game *g, uint8_t slower) {
    g->x = slower;
    light_capsule_flash_palette(g);
}

static bool may_appear(const Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    if (stage == FINAL_STAGE) {
        if ((ram8(g, WRAM_UPPERCUT) & 0x80u) || (ram8(g, WRAM_ARMOUR) & ram8(g, WRAM_HEART_TANKS)) != 0xFFu) {
            return false;
        }
        if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0x20u) {
            return true;
        }
    }
    uint8_t part = rom8(g, LIGHT_CAPSULE_START_PARAM + stage);
    return (rom8(g, ARMOUR_PIECE_LAND_DATA + part) & ram8(g, WRAM_ARMOUR)) == 0u;
}

ROUTINE(update_light_capsule) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: light_capsule_start(g); break;
    case 2u: light_capsule_run(g); break;
    case 4u: light_capsule_remove(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_start) {
    uint16_t entry;
    if (!may_appear(g)) {
        remove_object(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_TILE_BASE, 0x20u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_FRAME_FLAGS, 0u);
    set_obj8(g, OBJ_GROUP, 0x88u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    entry = stage_entry(g);
    g->x = entry;
    set_obj16(g, OBJ_X, rom16(g, LIGHT_CAPSULE_START_X + entry));
    set_obj16(g, OBJ_Y, rom16(g, LIGHT_CAPSULE_START_Y + entry));
    set_obj16(g, OBJ_HITBOX, (uint16_t)LIGHT_CAPSULE_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)LIGHT_CAPSULE_START_TILE_SET);
    if (ram8(g, WRAM_STAGE) == 7u) {
        set_ram8(g, WRAM_SCENE_VARS, 7u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1640u);
    }
}

ROUTINE(light_capsule_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_CONTACT, (uint8_t)(obj8(g, OBJ_CONTACT) | 0x80u));
    push_and_touch(g, OPEN_HITBOX);
    push_and_touch(g, SECOND_HITBOX);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: light_capsule_rise(g); break;
    case 2u: light_capsule_wait(g); break;
    case 4u: light_capsule_hologram(g); break;
    case 6u: light_capsule_wait_entry(g); break;
    case 8u: light_capsule_upgrade(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_near_screen(g);
}

ROUTINE(light_capsule_rise) {
    if (first_step(g)) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_obj16(g, OBJ_PROBE_X, 0x2C00u);
        set_a8(g, 0x40u);
        start_shake_x(g);
        start_anim(g, 0u);
    }
    probe_terrain_long(g);
    if ((uint8_t)g->a < 0x33u) {
        set_phase(g, 2u);
    }
    move_object_y(g);
    step_anim(g);
}

static void lock_camera_on_capsule(Game *g) {
    uint16_t entry;
    uint16_t x;
    set_ram16(g, SAVED_CAMERA, ram16(g, WRAM_CAMERA_TARGET_MIN_X));
    set_ram16(g, SAVED_CAMERA + 2u, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_ram16(g, SAVED_CAMERA + 4u, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
    set_ram16(g, SAVED_CAMERA + 6u, ram16(g, WRAM_CAMERA_TARGET_MAX_Y));
    entry = stage_entry(g);
    g->x = entry;
    x = rom16(g, LIGHT_CAPSULE_WAIT_DATA + entry);
    if (x != 0u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, x);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, x);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, rom16(g, LIGHT_CAPSULE_WAIT_CAMERA_TARGET_MIN_Y + entry));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, rom16(g, LIGHT_CAPSULE_WAIT_CAMERA_TARGET_MIN_Y + entry));
    }
}

ROUTINE(light_capsule_wait) {
    if (first_step(g)) {
        start_anim(g, 0u);
    }
    set_obj16(g, OBJ_HITBOX, ENTRY_HITBOX);
    hurt_player_on_touch(g);
    if (!g->z) {
        sound_long(g, 0xF1u);
        set_phase(g, 4u);
        player_enter_door(g);
        lock_camera_on_capsule(g);
    }
    step_anim(g);
}

ROUTINE(light_capsule_hologram) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: light_capsule_wait_camera(g); break;
    case 2u: light_capsule_open(g); break;
    case 4u: light_capsule_opening(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_wait_camera) {
    uint16_t entry = stage_entry(g);
    g->x = entry;
    if (rom16(g, LIGHT_CAPSULE_WAIT_DATA + entry) != 0u
        && (ram16(g, WRAM_CAMERA_X) != ram16(g, WRAM_CAMERA_LAST_X) || ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_LAST_Y))) {
        return;
    }
    set_step(g, 2u);
}

ROUTINE(light_capsule_open) {
    set_step(g, 4u);
    play_sound_here(g, 0x5Cu);
    start_anim(g, 1u);
    light_capsule_opening(g);
}

ROUTINE(light_capsule_opening) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 6u);
        clear_shots(g);
        light_capsule_spawn_hologram(g);
        return;
    }
    step_anim(g);
}

ROUTINE(light_capsule_wait_entry) {
    if (first_step(g)) {
        start_anim(g, 2u);
    }
    set_obj16(g, OBJ_HITBOX, CAPSULE_HITBOX);
    hurt_player_on_touch(g);
    if (!g->z) {
        set_phase(g, 8u);
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 8u);
        add_ram8(g, WRAM_PAUSE_OFF, 1);
    }
    step_anim(g);
}

ROUTINE(light_capsule_upgrade) {
    switch (obj8(g, OBJ_STEP)) {
    case 0x00u: light_capsule_lock_player(g); break;
    case 0x02u: light_capsule_beam_start(g); break;
    case 0x04u: light_capsule_beam_grow(g); break;
    case 0x06u: light_capsule_beam_shrink(g); break;
    case 0x08u: light_capsule_spawn_part(g); break;
    case 0x0Au: light_capsule_pose_player(g); break;
    case 0x0Cu: light_capsule_demo_start(g); break;
    case 0x0Eu: light_capsule_demo_play(g); break;
    case 0x10u: light_capsule_leave(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_lock_player) {
    set_step(g, 2u);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PAD1_HELD, 0u);
    set_ram16(g, WRAM_PAD1_LAST, 0u);
    set_ram16(g, WRAM_PAD1_PRESSED, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_obj8(g, CAPSULE_TIMER, 0x14u);
    set_ram8(g, WRAM_PAD1_OFF, 0x14u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x14u);
    set_ram8(g, WRAM_PLAYER_WEAPON, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) & ~0x04u));
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_PLAYER_SHOT_LIMIT, 3u);
    set_a8(g, 3u);
    g->x = 0x30u;
    g->y = 0x40u;
    load_palette_set_at(g);
    g->y = 0x0100u;
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    clear_shots(g);
    play_sound_here(g, 0x1Bu);
    player_enter_door(g);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
}

ROUTINE(light_capsule_beam_start) {
    if (!counted_down(g)) {
        return;
    }
    set_step(g, 4u);
    set_obj8(g, CAPSULE_TIMER, 0xFFu);
    set_obj8(g, FLASH_PERIOD, 8u);
    set_obj8(g, FLASH_TIMER, 8u);
    set_obj8(g, FLASH_COUNT, 3u);
    set_obj8(g, FLASH_COLOUR, 0u);
    set_obj8(g, SPARK_COUNT, 8u);
    set_obj8(g, SPARK_TIMER, 8u);
    set_obj8(g, SPARK_LEVEL, 1u);
}

ROUTINE(light_capsule_beam_grow) {
    sparks(g, 0u);
    if (counted_down(g)) {
        set_step(g, 6u);
        set_obj8(g, CAPSULE_TIMER, 0x80u);
        return;
    }
    if (obj8(g, CAPSULE_TIMER) == 0x14u) {
        spawn_part(g, 0u);
    }
    flash(g, 0u);
}

ROUTINE(light_capsule_beam_shrink) {
    sparks(g, 1u);
    if (!counted_down(g)) {
        flash(g, 1u);
        return;
    }
    set_step(g, 8u);
    set_obj8(g, CAPSULE_TIMER, 0x1Eu);
    g->y = 0x0162u;
    load_palette_set(g);
    g->a = (uint16_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x0100u + (g->c ? 1u : 0u));
    g->y = g->a;
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(light_capsule_spawn_part) {
    if (counted_down(g)) {
        set_step(g, 0x0Au);
        set_obj8(g, CAPSULE_TIMER, 0x1Eu);
        spawn_part(g, 1u);
    }
}

ROUTINE(light_capsule_pose_player) {
    if (counted_down(g)) {
        set_step(g, 0x0Cu);
        set_obj8(g, CAPSULE_TIMER, 0x3Cu);
        force_weapon_pose(g);
    }
}

ROUTINE(light_capsule_demo_start) {
    if (!counted_down(g)) {
        return;
    }
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_step(g, 0x0Eu);
    set_obj8(g, DEMO_STEP, 0u);
    set_obj8(g, DEMO_TIMER, 1u);
    for (uint32_t i = PAD_CONFIG_SIZE; i != 0u; i--) {
        set_ram8(g, SAVED_PAD_CONFIG + i - 1u, ram8(g, WRAM_PAD_CONFIG + i - 1u));
    }
    for (uint32_t i = PAD_CONFIG_SIZE; i != 0u; i--) {
        set_ram8(g, WRAM_PAD_CONFIG + i - 1u, rom8(g, TASK_BOOT_PAD_CONFIG + i - 1u));
    }
    g->x = 0x00FFu;
}

static void end_demo(Game *g) {
    set_step(g, 0x10u);
    set_ram8(g, WRAM_PAD1_OFF, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    for (uint32_t i = PAD_CONFIG_SIZE; i != 0u; i--) {
        set_ram8(g, WRAM_PAD_CONFIG + i - 1u, ram8(g, SAVED_PAD_CONFIG + i - 1u));
    }
    g->x = 0x00FFu;
}

ROUTINE(light_capsule_demo_play) {
    uint8_t entry;
    uint8_t time;
    uint16_t held;
    add_obj8(g, DEMO_TIMER, -1);
    if (obj8(g, DEMO_TIMER) == 0u) {
        entry = (uint8_t)(rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + ram8(g, WRAM_STAGE)) + obj8(g, DEMO_STEP));
        g->x = entry;
        time = rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + entry);
        if (time == 0xFFu) {
            end_demo(g);
            return;
        }
        set_obj8(g, DEMO_TIMER, time);
        set_obj8(g, DEMO_PAD, rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA_2 + entry));
        set_obj8(g, DEMO_PAD_HIGH, rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA_3 + entry));
        add_obj8(g, DEMO_STEP, 3);
    }
    set_ram16(g, WRAM_PAD1_LAST, ram16(g, WRAM_PAD1_HELD));
    held = obj16(g, DEMO_PAD);
    set_ram16(g, WRAM_PAD1_HELD, held);
    set_ram16(g, WRAM_PAD1_PRESSED, (uint16_t)((held ^ ram16(g, WRAM_PAD1_LAST)) & held));
}

ROUTINE(light_capsule_leave) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(light_capsule_remove) {
    remove_object(g);
}

ROUTINE(light_capsule_spawn_sparks) {
    uint16_t spark;
    uint16_t x;
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    add_obj8(g, SPARK_TIMER, -1);
    if (obj8(g, SPARK_TIMER) != 0u) {
        return;
    }
    g->c = obj8(g, SPARK_LEVEL) <= 9u;
    set_obj8(g, SPARK_TIMER, (uint8_t)(9u - obj8(g, SPARK_LEVEL)));
    add_obj8(g, SPARK_COUNT, -1);
    if (obj8(g, SPARK_COUNT) == 0u) {
        if (ram8(g, 0x0000u) == 0u) {
            light_capsule_more_sparks(g);
        } else {
            light_capsule_fewer_sparks(g);
        }
    }
    for (uint8_t left = 4u; left != 0u; left--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        spark = g->x;
        add_ram8(g, spark + OBJ_ACTIVE, 1);
        set_ram8(g, spark + OBJ_TYPE, 0x39u);
        set_ram8(g, spark + OBJ_PARAM, obj8(g, SPARK_LEVEL));
        set_ram16(g, spark + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFE8u));
        random(g);
        set_ram16(g, 0x0000u, g->a & 0x001Fu);
        x = (uint16_t)(obj16(g, OBJ_X) + 0xFFF0u);
        g->c = (uint32_t)x + ram16(g, 0x0000u) > 0xFFFFu;
        set_ram16(g, spark + OBJ_X, (uint16_t)(x + ram16(g, 0x0000u)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(light_capsule_more_sparks) {
    uint8_t level = obj8(g, SPARK_LEVEL);
    g->c = level >= 7u;
    if (level != 7u) {
        add_obj8(g, SPARK_LEVEL, 1);
    }
    set_obj8(g, SPARK_COUNT, 3u);
}

ROUTINE(light_capsule_fewer_sparks) {
    uint8_t level = obj8(g, SPARK_LEVEL);
    g->c = level >= 1u;
    if (level != 1u) {
        add_obj8(g, SPARK_LEVEL, -1);
    }
    set_obj8(g, SPARK_COUNT, 1u);
}

ROUTINE(light_capsule_spawn_armour_part) {
    uint16_t part;
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_enemy_slot(g);
    if (g->z) {
        part = g->x;
        add_ram8(g, part + OBJ_ACTIVE, 1);
        set_ram8(g, part + OBJ_TYPE, 0x4Eu);
        set_ram8(g, part + OBJ_STEP, ram8(g, 0x0000u));
        g->y = ram8(g, WRAM_STAGE);
        set_ram8(g, part + OBJ_PARAM, rom8(g, LIGHT_CAPSULE_START_PARAM + g->y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(light_capsule_flash_palette) {
    add_obj8(g, FLASH_TIMER, -1);
    if (obj8(g, FLASH_TIMER) != 0u) {
        return;
    }
    set_obj8(g, FLASH_TIMER, obj8(g, FLASH_PERIOD));
    add_obj8(g, FLASH_COUNT, -1);
    if (obj8(g, FLASH_COUNT) == 0u) {
        set_obj8(g, FLASH_COUNT, 3u);
        if ((uint8_t)g->x == 0u) {
            light_capsule_flash_faster(g);
        } else {
            light_capsule_flash_slower(g);
        }
    }
    set_obj8(g, FLASH_COLOUR, (uint8_t)((obj8(g, FLASH_COLOUR) + 1u) & 0x03u));
    g->y = (uint16_t)(obj8(g, FLASH_COLOUR) * 2u + 0x0162u);
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(light_capsule_flash_faster) {
    if (obj8(g, FLASH_PERIOD) != 1u) {
        add_obj8(g, FLASH_PERIOD, -1);
    }
}

ROUTINE(light_capsule_flash_slower) {
    if (obj8(g, FLASH_PERIOD) != 8u) {
        add_obj8(g, FLASH_PERIOD, 1);
    }
}

ROUTINE(light_capsule_next_hitbox) {
    add_obj16(g, OBJ_HITBOX, 0x10);
}

ROUTINE(light_capsule_spawn_hologram) {
    uint16_t hologram;
    find_enemy_slot(g);
    if (g->z) {
        hologram = g->x;
        add_ram8(g, hologram + OBJ_ACTIVE, 1);
        set_ram8(g, hologram + OBJ_TYPE, 0x5Cu);
        set_ram8(g, hologram + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, hologram + OBJ_PARAM, 0u);
        set_ram16(g, hologram + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x0Au));
        set_ram16(g, hologram + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
