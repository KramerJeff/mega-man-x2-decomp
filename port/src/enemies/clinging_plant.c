#include "helpers.h"

#define PLANT_ATTR 0x33u
#define PLANT_MODE 0x34u
#define PLANT_AIM_TIMER 0x35u
#define PLANT_STORM_FORM 0x36u
#define PLANT_SHAKE_TIMER 0x37u
#define PLANT_SHAKES 0x38u
#define PLANT_COUNTED 0x39u
#define PLANT_TIMER 0x3Au
#define PLANT_STRUCK 0x3Bu
#define PLANT_FLASH_TIMER 0x3Cu
#define PLANT_FLASH_SPEED 0x3Du
#define PLANT_FLASH_COUNT 0x3Eu
#define WEATHER WRAM_SCENE_VARS
#define PLANTS_ALIVE (WRAM_SCENE_VARS + 10u)
#define PLANTS_CLINGING (WRAM_SCENE_VARS + 13u)
#define WEATHER_HIDE 2u
#define WEATHER_STORM 3u
#define PLAYER_OBJECT 0x09D8u
#define FIRE_TILE 0x3Fu

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_mode(Game *g, uint8_t mode, uint8_t phase) {
    set_obj8(g, PLANT_MODE, mode);
    set_phase(g, phase);
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_box(Game *g, uint8_t low) {
    set_obj8(g, OBJ_HITBOX, low);
    set_obj8(g, OBJ_HITBOX + 1u, 0xCAu);
}

static void animate_and_advance(Game *g, uint8_t anim) {
    start_anim(g, anim);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
}

static void become_stormy(Game *g, uint8_t step) {
    set_step(g, step);
    set_obj8(g, PLANT_STORM_FORM, 1u);
    set_box(g, 0x24u);
}

static void become_calm(Game *g, uint8_t step) {
    set_step(g, step);
    set_obj8(g, PLANT_STORM_FORM, 0u);
    set_box(g, 0x1Au);
}

static bool animation_done(Game *g) {
    step_anim(g);
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static uint8_t player_health(const Game *g) {
    return ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
}

ROUTINE(update_clinging_plant) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: clinging_plant_start(g); break;
    case 2u: clinging_plant_run(g); break;
    case 4u: clinging_plant_remove(g); break;
    case 6u: clinging_plant_explode(g); break;
    default: break;
    }
}

ROUTINE(clinging_plant_start) {
    uint8_t attr;
    init_object(g);
    attr = (uint8_t)(obj8(g, OBJ_ATTR) + 2u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, PLANT_ATTR, attr);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLANT_COUNTED, 0u);
    set_obj8(g, PLANT_STRUCK, 0u);
    set_obj8(g, PLANT_FLASH_TIMER, 0x14u);
    set_obj8(g, PLANT_FLASH_SPEED, 5u);
    set_obj8(g, PLANT_FLASH_COUNT, 5u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CLINGING_PLANT_START_HITBOX);
    collide_terrain(g);
    if (obj8(g, OBJ_FLOOR_TILE) == FIRE_TILE) {
        clinging_plant_explode(g);
        return;
    }
    set_mode(g, 0u, 0u);
}

ROUTINE(clinging_plant_explode) {
    spawn_explosion(g);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(clinging_plant_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, PLANT_ATTR)));
    g->x = obj8(g, PLANT_MODE);
    switch (g->x) {
    case 0u: clinging_plant_free(g); break;
    case 2u: clinging_plant_on_player(g); break;
    case 4u: clinging_plant_float_away(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            set_a8(g, 3u);
            drop_random_item(g);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    clinging_plant_flash(g);
    draw_on_screen(g);
}

ROUTINE(clinging_plant_free) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: clinging_plant_sprout(g); break;
    case 2u: clinging_plant_chase(g); break;
    case 4u: clinging_plant_sleep(g); break;
    case 6u: clinging_plant_drop(g); break;
    default: break;
    }
}

ROUTINE(clinging_plant_sprout) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: clinging_plant_sprout_begin(g); break;
    case 2u: clinging_plant_sprout_wait(g); break;
    case 4u: clinging_plant_sprout_step(g); break;
    default: break;
    }
}

ROUTINE(clinging_plant_sprout_begin) {
    start_anim(g, 0x19u);
    set_obj8(g, PLANT_STORM_FORM, 0u);
    set_step(g, 2u);
}

ROUTINE(clinging_plant_sprout_wait) {
    if (ram8(g, WEATHER) != WEATHER_HIDE) {
        set_step(g, 4u);
    }
}

ROUTINE(clinging_plant_sprout_step) {
    if (animation_done(g)) {
        set_box(g, 0x1Au);
        set_obj8(g, PLANT_AIM_TIMER, 1u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        start_anim(g, 0x12u);
        set_phase(g, 2u);
    }
}

static void aim_at_player(Game *g) {
    direction_to_player(g);
    g->x = (uint8_t)(g->a * 4u);
    g->a = rom16(g, SINE_TABLE + g->x);
    three_quarter_speed(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    g->a = rom16(g, COSINE_TABLE + g->x);
    three_quarter_speed(g);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(clinging_plant_chase) {
    if (obj8(g, OBJ_STEP) == 0u) {
        clinging_plant_check_garden_edge(g);
        if (g->c) {
            set_mode(g, 4u, 0u);
            return;
        }
    }
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: clinging_plant_chase_check_weather(g); break;
    case 2u: clinging_plant_chase_storm_begin(g); break;
    case 4u: clinging_plant_chase_storm_step(g); break;
    case 6u: clinging_plant_chase_normal_begin(g); break;
    case 8u: clinging_plant_chase_normal_step(g); break;
    default: break;
    }
    if (ram8(g, PLANTS_CLINGING) == 0u && player_health(g) != 0u) {
        g->x = PLAYER_OBJECT;
        check_overlap(g);
        g->x &= 0xFFu;
        if (g->c) {
            set_obj8(g, PLANT_SHAKES, 0u);
            set_obj8(g, PLANT_SHAKE_TIMER, 0x80u);
            set_mode(g, 2u, 0u);
            return;
        }
    }
    add_obj8(g, PLANT_AIM_TIMER, -1);
    if (obj8(g, PLANT_AIM_TIMER) == 0u) {
        set_obj8(g, PLANT_AIM_TIMER, 0x0Fu);
        aim_at_player(g);
    }
    move_object(g);
}

ROUTINE(clinging_plant_chase_check_weather) {
    uint8_t weather;
    uint8_t stormy;
    step_anim(g);
    weather = ram8(g, WEATHER);
    stormy = obj8(g, PLANT_STORM_FORM);
    if (weather == WEATHER_HIDE) {
        if (stormy != 0u) {
            set_step(g, 6u);
        } else {
            set_phase(g, 6u);
        }
    } else if (weather == WEATHER_STORM) {
        if (stormy == 0u) {
            set_step(g, 2u);
        }
    } else if (stormy != 0u) {
        set_step(g, 6u);
    }
}

ROUTINE(clinging_plant_chase_storm_begin) {
    animate_and_advance(g, 0x16u);
}

ROUTINE(clinging_plant_chase_storm_step) {
    if (animation_done(g)) {
        start_anim(g, 0x0Cu);
        become_stormy(g, 0u);
    }
}

ROUTINE(clinging_plant_chase_normal_begin) {
    animate_and_advance(g, 0x1Bu);
}

ROUTINE(clinging_plant_chase_normal_step) {
    if (animation_done(g)) {
        start_anim(g, 0x12u);
        become_calm(g, 0u);
    }
}

ROUTINE(clinging_plant_sleep) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: clinging_plant_sleep_begin(g); break;
    case 2u: clinging_plant_sleep_step(g); break;
    case 4u: clinging_plant_sleep_wait(g); break;
    default: break;
    }
}

ROUTINE(clinging_plant_sleep_begin) {
    start_anim(g, 0x14u);
    set_step(g, 2u);
}

ROUTINE(clinging_plant_sleep_step) {
    if (animation_done(g)) {
        set_box(g, 0x2Eu);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_step(g, 4u);
    }
}

ROUTINE(clinging_plant_sleep_wait) {
    if (ram8(g, WEATHER) != WEATHER_HIDE) {
        set_phase(g, 0u);
    }
}

ROUTINE(clinging_plant_drop) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        start_anim(g, 0x12u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_phase(g, 4u);
        return;
    }
    move_fall(g);
}

ROUTINE(clinging_plant_on_player) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: clinging_plant_cling(g); break;
    case 2u: clinging_plant_thrown(g); break;
    case 4u: clinging_plant_landed(g); break;
    default: break;
    }
}

static uint16_t sign_extend(uint8_t value) {
    return (uint16_t)((value & 0x80u) ? (value | 0xFF00u) : value);
}

static void follow_player(Game *g) {
    uint16_t pose;
    uint16_t offset;
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xBFu) | (ram8(g, WRAM_PLAYER_ATTR) & 0x40u)));
    pose = (uint16_t)(mem8(g, 0x2F0000u + ram16(g, WRAM_PLAYER_ANIM_STEP) + 2u) * 2u);
    offset = sign_extend(rom8(g, CLINGING_PLANT_CLING_DATA + pose));
    if (!(obj16(g, OBJ_GROUP) & 0x4000u)) {
        offset = (uint16_t)-offset;
    }
    set_obj16(g, OBJ_X, (uint16_t)(offset + ram16(g, WRAM_PLAYER_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(sign_extend(rom8(g, CLINGING_PLANT_CLING_DATA_2 + pose)) + ram16(g, WRAM_PLAYER_Y)));
    g->x = PLAYER_OBJECT & 0xFFu;
    g->y = pose & 0xFFu;
}

static void count_shakes(Game *g) {
    add_obj8(g, PLANT_SHAKE_TIMER, -1);
    if (obj8(g, PLANT_SHAKE_TIMER) == 0u) {
        set_obj8(g, PLANT_SHAKE_TIMER, 0x80u);
        set_obj8(g, PLANT_SHAKES, 0u);
        return;
    }
    if (ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x0Fu) {
        add_obj8(g, PLANT_SHAKES, 1);
        if (obj8(g, PLANT_SHAKES) == 0x14u) {
            set_phase(g, 2u);
        }
    }
}

ROUTINE(clinging_plant_cling) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: clinging_plant_cling_begin(g); break;
    case 0x2u: clinging_plant_cling_grab(g); break;
    case 0x4u: clinging_plant_cling_hold(g); break;
    case 0x6u: clinging_plant_cling_storm_begin(g); break;
    case 0x8u: clinging_plant_cling_storm_step(g); break;
    case 0xAu: clinging_plant_cling_normal_begin(g); break;
    case 0xCu: clinging_plant_cling_normal_step(g); break;
    default: break;
    }
    follow_player(g);
    count_shakes(g);
}

ROUTINE(clinging_plant_cling_begin) {
    add_ram8(g, PLANTS_CLINGING, 1);
    set_obj8(g, PLANT_COUNTED, 1u);
    g->x = obj8(g, PLANT_STORM_FORM);
    start_anim(g, g->x == 0u ? 0x13u : 0x1Cu);
    set_step(g, 2u);
}

ROUTINE(clinging_plant_cling_grab) {
    if (animation_done(g)) {
        set_step(g, 4u);
    }
}

static void let_go(Game *g) {
    set_phase(g, 2u);
}

ROUTINE(clinging_plant_cling_hold) {
    uint8_t weather;
    uint8_t stormy;
    if (player_health(g) == 0u) {
        let_go(g);
        return;
    }
    clinging_plant_check_garden_edge(g);
    if (g->c) {
        let_go(g);
        return;
    }
    weather = ram8(g, WEATHER);
    stormy = obj8(g, PLANT_STORM_FORM);
    if (weather == WEATHER_HIDE) {
        if (stormy != 0u) {
            set_step(g, 0x0Au);
        } else {
            let_go(g);
        }
    } else if (weather == WEATHER_STORM) {
        if (stormy == 0u) {
            set_step(g, 6u);
        }
    } else if (stormy != 0u) {
        set_step(g, 0x0Au);
    }
}

ROUTINE(clinging_plant_cling_storm_begin) {
    animate_and_advance(g, 0x0Du);
}

ROUTINE(clinging_plant_cling_storm_step) {
    if (animation_done(g)) {
        become_stormy(g, 4u);
    }
}

ROUTINE(clinging_plant_cling_normal_begin) {
    animate_and_advance(g, 0x1Au);
}

ROUTINE(clinging_plant_cling_normal_step) {
    if (animation_done(g)) {
        become_calm(g, 4u);
    }
}

ROUTINE(clinging_plant_thrown) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: clinging_plant_thrown_begin(g); break;
    case 2u: clinging_plant_thrown_fly(g); break;
    case 4u: clinging_plant_thrown_fall(g); break;
    default: break;
    }
    move_fall(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        return;
    }
    if (obj8(g, OBJ_FLOOR_TILE) == FIRE_TILE) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_phase(g, 0u);
        return;
    }
    set_phase(g, 4u);
}

ROUTINE(clinging_plant_thrown_begin) {
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        set_obj16(g, OBJ_X_SPEED, rom16(g, CLINGING_PLANT_THROWN_BEGIN_X_SPEED_2));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, CLINGING_PLANT_THROWN_BEGIN_Y_SPEED_2));
    } else {
        set_obj16(g, OBJ_X_SPEED, rom16(g, CLINGING_PLANT_THROWN_BEGIN_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, CLINGING_PLANT_THROWN_BEGIN_Y_SPEED));
    }
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, PLANT_COUNTED, 0u);
    set_ram8(g, PLANTS_CLINGING, 0u);
    set_obj8(g, PLANT_TIMER, 0x10u);
    g->x = obj8(g, PLANT_STORM_FORM);
    start_anim(g, g->x == 0u ? 0x15u : 0x1Du);
    set_step(g, 2u);
}

ROUTINE(clinging_plant_thrown_fly) {
    add_obj8(g, PLANT_TIMER, -1);
    if (obj8(g, PLANT_TIMER) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_step(g, 4u);
    }
    clinging_plant_thrown_fall(g);
}

ROUTINE(clinging_plant_thrown_fall) {
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        step_anim(g);
    }
}

ROUTINE(clinging_plant_landed) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: clinging_plant_landed_begin(g); break;
    case 0x2u: clinging_plant_landed_change(g); break;
    case 0x4u: clinging_plant_landed_curl_begin(g); break;
    case 0x6u: clinging_plant_landed_curl_step(g); break;
    case 0x8u: clinging_plant_landed_rest(g); break;
    case 0xAu: clinging_plant_landed_wait_weather(g); break;
    default: break;
    }
}

ROUTINE(clinging_plant_landed_begin) {
    if (obj8(g, PLANT_STORM_FORM) != 0u) {
        start_anim(g, 0x1Au);
        set_step(g, 2u);
    } else {
        set_step(g, 4u);
    }
}

ROUTINE(clinging_plant_landed_change) {
    if (animation_done(g)) {
        set_step(g, 4u);
    }
}

ROUTINE(clinging_plant_landed_curl_begin) {
    start_anim(g, 0x14u);
    set_step(g, 6u);
}

ROUTINE(clinging_plant_landed_curl_step) {
    if (animation_done(g)) {
        set_box(g, 0x2Eu);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, PLANT_TIMER, 0x3Cu);
        set_step(g, 8u);
    }
}

ROUTINE(clinging_plant_landed_rest) {
    add_obj8(g, PLANT_TIMER, -1);
    if (obj8(g, PLANT_TIMER) == 0u) {
        set_step(g, 0x0Au);
    }
}

ROUTINE(clinging_plant_landed_wait_weather) {
    if (ram8(g, WEATHER) != WEATHER_HIDE) {
        set_mode(g, 0u, 0u);
    }
}

ROUTINE(clinging_plant_float_away) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    step_anim(g);
    move_object(g);
}

ROUTINE(clinging_plant_remove) {
    if (obj8(g, PLANT_COUNTED) != 0u) {
        set_obj8(g, PLANT_COUNTED, 0u);
        set_ram8(g, PLANTS_CLINGING, 0u);
    }
    add_ram8(g, PLANTS_ALIVE, -1);
    remove_object(g);
}

ROUTINE(three_quarter_speed) {
    uint16_t speed = g->a;
    uint16_t sign = speed & 0x8000u;
    uint16_t quarter = (uint16_t)((uint16_t)((speed >> 1) | sign) >> 1 | sign);
    set_ram16(g, 0x0000u, speed);
    set_ram16(g, 0x0002u, quarter);
    g->a = (uint16_t)(speed - quarter);
}

static void stop_flashing_colour(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
}

ROUTINE(clinging_plant_flash) {
    if (obj8(g, PLANT_STRUCK) == 0u) {
        return;
    }
    add_obj8(g, PLANT_FLASH_TIMER, -1);
    if (obj8(g, PLANT_FLASH_TIMER) != 0u) {
        add_obj8(g, PLANT_FLASH_COUNT, -1);
        if (obj8(g, PLANT_FLASH_COUNT) & 0x80u) {
            set_obj8(g, PLANT_FLASH_COUNT, obj8(g, PLANT_FLASH_SPEED));
            return;
        }
    } else {
        set_obj8(g, PLANT_FLASH_TIMER, 0x14u);
        set_obj8(g, PLANT_FLASH_SPEED, (uint8_t)(obj8(g, PLANT_FLASH_SPEED) - 2u));
        set_obj8(g, PLANT_FLASH_COUNT, obj8(g, PLANT_FLASH_SPEED));
        if (obj8(g, PLANT_FLASH_SPEED) & 0x80u) {
            set_obj8(g, PLANT_FLASH_SPEED, 5u);
            set_obj8(g, PLANT_FLASH_COUNT, 5u);
            set_obj8(g, PLANT_STRUCK, 0u);
        }
    }
    stop_flashing_colour(g);
}

ROUTINE(clinging_plant_check_garden_edge) {
    uint16_t x = obj16(g, OBJ_X);
    g->c = x < 0x0B88u || x >= 0x12F0u;
}
