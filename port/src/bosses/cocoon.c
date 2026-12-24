#include "helpers.h"

#define BASE_ATTR 0x33u
#define COCOON_TIMER 0x34u
#define HURT_TIMER 0x35u
#define COUNT 0x36u
#define UPLOAD_STEP 0x37u
#define SWING_SPEED 0x38u
#define DRAWN_ANGLE 0x3Au
#define ANIMATION 0x3Cu
#define LAST_SWING_SIDE 0x3Du
#define SCALE 0x3Eu

#define ANGLE (WRAM_SCENE_VARS)
#define THREAD_HIT (WRAM_SCENE_VARS + 2u)
#define THREAD_LENGTH (WRAM_SCENE_VARS + 3u)
#define THREAD_STEP_X (WRAM_SCENE_VARS + 4u)
#define THREAD_STEP_Y (WRAM_SCENE_VARS + 6u)
#define HEAD_SLOT (WRAM_SCENE_VARS + 9u)

#define LOADING_FLAG 0x0040u
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu
#define CX4_WINDOW 0x7F80u

static bool count_down(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void next_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_animation(Game *g, uint8_t number) {
    set_a8(g, number);
    cocoon_set_anim(g);
}

static void run_cx4(Game *g, uint8_t function) {
    set_a8(g, 2u);
    g->y = function;
    cx4_run(g);
}

static void shake_x(Game *g) {
    set_a8(g, 0x10u);
    start_shake_x(g);
    play_sound_here(g, 0x22u);
}

static void shake_y(Game *g) {
    set_a8(g, 0x10u);
    start_shake_y(g);
    play_sound_here(g, 0x22u);
}

static void bump(Game *g, uint16_t slot) {
    set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
}

static void fill_slot(Game *g, uint16_t slot, uint8_t type, uint8_t param) {
    bump(g, slot);
    set_ram8(g, slot + OBJ_TYPE, type);
    set_ram8(g, slot + OBJ_PARAM, param);
}

static void put_at_object(Game *g, uint16_t slot) {
    set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
}

static void draw_hanging(Game *g) {
    cocoon_draw_turned(g);
    cocoon_thread_step_from_angle(g);
}

ROUTINE(update_cocoon) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cocoon_enter(g); break;
    case 2u: cocoon_fight(g); break;
    case 4u: cocoon_hatch(g); break;
    default: break;
    }
}

ROUTINE(cocoon_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cocoon_check_beaten(g); break;
    case 2u: cocoon_load(g); break;
    case 4u: cocoon_lower(g); break;
    case 6u: cocoon_fill_health(g); break;
    default: break;
    }
}

ROUTINE(cocoon_check_beaten) {
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u)) {
        set_ram8(g, WRAM_STAGE_END, 1u);
        set_a8(g, 1u);
        remove_object(g);
        return;
    }
    player_enter_door(g);
    set_a8(g, 0x5Au);
    sound_upload_long(g);
    set_a8(g, 0x27u);
    sound_play_song_long(g);
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_SECTION_DATA, 0x0Eu);
        set_a8(g, 0x0Eu);
        start_load_section_sprites_long(g);
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(cocoon_load) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 0x16u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, BASE_ATTR, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_TILE_SET, (uint16_t)COCOON_LOAD_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)COCOON_LOAD_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    set_obj16(g, SWING_SPEED, 0u);
    set_ram16(g, ANGLE, 0x8000u);
    set_obj16(g, DRAWN_ANGLE, 0x8000u);
    set_obj16(g, SCALE, 0x1000u);
    set_obj8(g, ANIMATION, 0u);
    start_anim(g, 0u);
    set_obj8(g, HURT_TIMER, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG, 0u);
    set_obj8(g, UPLOAD_STEP, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG + 1u, 0u);
    set_obj8(g, COUNT, 0u);
    set_obj8(g, COCOON_TIMER, 0x60u);
    cocoon_clear_thread_list(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(cocoon_lower) {
    uint8_t timer = obj8(g, COCOON_TIMER);
    if (timer == 0u) {
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        set_obj8(g, COCOON_TIMER, 2u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    } else {
        set_obj8(g, COCOON_TIMER, (uint8_t)(timer - 1u));
        move_object(g);
        if ((obj8(g, COCOON_TIMER) & 7u) == 0u) {
            set_ram16(g, 0x0000u, obj16(g, OBJ_X));
            set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
            spawn_cocoon_thread_link(g);
            add_obj8(g, COUNT, 2);
        }
    }
    draw_hanging(g);
    draw_on_screen(g);
}

ROUTINE(cocoon_fill_health) {
    if (count_down(g, COCOON_TIMER)) {
        uint8_t health = obj8(g, OBJ_HEALTH);
        if (health != 0x20u) {
            set_obj8(g, OBJ_HEALTH, (uint8_t)(health + 1u));
            set_obj8(g, COCOON_TIMER, 2u);
            play_sound_here(g, 0x15u);
        } else {
            set_a8(g, 0x1Au);
            sound_play_song_long(g);
            player_leave_door(g);
            set_obj8(g, OBJ_STATE, 2u);
            next_sub_state(g, 0u);
        }
    }
    draw_hanging(g);
    draw_on_screen(g);
}

static void start_hatching(Game *g) {
    set_obj8(g, OBJ_WEAKNESS, 0u);
    cocoon_remove_thread(g);
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        uint16_t head = ram16(g, HEAD_SLOT);
        set_ram16(g, head, 0u);
        set_ram16(g, head + 2u, 0u);
        g->x = head & 0xFFu;
        g->y &= 0xFFu;
    }
    set_obj8(g, OBJ_STATE, 4u);
    next_sub_state(g, 0u);
}

ROUTINE(cocoon_fight) {
    if (obj8(g, OBJ_HEALTH) < 0x0Cu || obj16(g, SCALE) < 0x0A10u) {
        start_hatching(g);
        return;
    }
    cocoon_damage_look(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cocoon_swing(g); break;
    case 2u: cocoon_roll(g); break;
    case 4u: cocoon_climb(g); break;
    case 6u: cocoon_spin(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            start_hatching(g);
            return;
        }
        cocoon_take_damage(g);
    }
    draw_hanging(g);
    hurt_player_on_touch(g);
    if (obj8(g, UPLOAD_STEP) == 0u) {
        step_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(cocoon_swing) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cocoon_swing_start(g); break;
    case 2u: cocoon_swing_grow(g); break;
    case 4u: cocoon_swing_steady(g); break;
    case 6u: cocoon_swing_let_go(g); break;
    case 8u: cocoon_swing_fly(g); break;
    default: break;
    }
}

ROUTINE(cocoon_swing_start) {
    set_obj16(g, SWING_SPEED, 0u);
    set_ram16(g, ANGLE, 0x8000u);
    set_obj16(g, DRAWN_ANGLE, 0x8000u);
    set_obj8(g, LAST_SWING_SIDE, 0u);
    set_obj8(g, UPLOAD_STEP, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    set_obj8(g, BASE_ATTR, (uint8_t)(obj8(g, BASE_ATTR) & ~0x40u));
    set_obj8(g, COUNT, 7u);
    set_obj8(g, LAST_SWING_SIDE, 0u);
    set_animation(g, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void follow_last_link(Game *g) {
    cocoon_find_last_link(g);
    uint16_t link = ram16(g, 0x0000u);
    set_obj16(g, OBJ_X_SUB, mem16(g, 0x060000u + link + 4u));
    set_obj16(g, OBJ_Y_SUB, mem16(g, 0x060000u + link + 7u));
    set_obj8(g, OBJ_X + 1u, mem8(g, 0x060000u + link + 6u));
    set_obj8(g, OBJ_Y + 1u, mem8(g, 0x060000u + link + 9u));
    set_a8(g, mem8(g, 0x060000u + link + 9u));
    g->x = link & 0xFFu;
}

ROUTINE(cocoon_swing_grow) {
    if (obj8(g, COUNT) == 0u) {
        set_obj8(g, COUNT, (uint8_t)((random8(g) & 3u) + 2u));
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    cocoon_accelerate_swing(g);
    cocoon_count_swing(g);
    follow_last_link(g);
}

ROUTINE(cocoon_swing_steady) {
    if (((ram8(g, ANGLE + 1u) ^ obj8(g, LAST_SWING_SIDE)) & 0x80u) && count_down(g, COUNT)) {
        set_obj8(g, COCOON_TIMER, (uint8_t)((random8(g) & 0x1Fu) + 1u));
        set_obj8(g, OBJ_STEP, 6u);
    }
    cocoon_accelerate_swing(g);
    set_ram16(g, 0x0000u, 0xFFF4u);
    spawn_cocoon_junk(g);
    follow_last_link(g);
}

ROUTINE(cocoon_swing_let_go) {
    if (!count_down(g, COCOON_TIMER)) {
        add_ram16(g, ANGLE, obj16(g, SWING_SPEED));
        follow_last_link(g);
        return;
    }
    cocoon_remove_thread(g);
    cocoon_speed_from_angle(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, COCOON_TIMER, 0x0Cu);
    set_obj8(g, OBJ_STEP, 8u);
}

ROUTINE(cocoon_swing_fly) {
    move_brake_both(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        shake_x(g);
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        shake_y(g);
        next_sub_state(g, 2u);
    }
}

ROUTINE(cocoon_roll) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cocoon_roll_straighten(g); break;
    case 2u: cocoon_roll_turn(g); break;
    case 4u: cocoon_roll_move(g); break;
    case 6u: cocoon_roll_stop(g); break;
    default: break;
    }
}

ROUTINE(cocoon_roll_straighten) {
    set_obj8(g, SWING_SPEED, 0u);
    set_obj8(g, SWING_SPEED + 1u, 0u);
    uint8_t side = ram8(g, ANGLE + 1u);
    if (side != 0x80u) {
        set_obj8(g, SWING_SPEED + 1u, side < 0x80u ? 2u : 0xFEu);
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, UPLOAD_STEP, 0u);
    set_obj8(g, COUNT, 0u);
    set_animation(g, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(cocoon_roll_turn) {
    uint8_t side = ram8(g, ANGLE + 1u);
    if (!((side ^ obj8(g, LAST_SWING_SIDE)) & 0x80u)) {
        set_obj8(g, LAST_SWING_SIDE, ram8(g, ANGLE + 1u));
        add_ram16(g, ANGLE, obj16(g, SWING_SPEED));
        return;
    }
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
        set_obj8(g, BASE_ATTR, (uint8_t)(obj8(g, BASE_ATTR) | 0x40u));
    }
    set_obj8(g, OBJ_X_ACCEL, 8u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, COUNT, 0u);
    set_obj8(g, COCOON_TIMER, (uint8_t)((random8(g) & 7u) + 2u));
    set_animation(g, 3u);
    set_obj8(g, OBJ_STEP, 4u);
}

static void drop_junk_below(Game *g) {
    set_ram8(g, 0x0000u, 0u);
    set_ram8(g, 0x0001u, 0u);
    spawn_cocoon_junk(g);
}

ROUTINE(cocoon_roll_move) {
    bool right = (obj8(g, OBJ_ATTR) & 0x40u) != 0u;
    if (obj8(g, COUNT) != 0u && (obj8(g, OBJ_X) & 0xF8u) == (right ? 0xA8u : 0x58u)
        && count_down(g, COCOON_TIMER)) {
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    if (right) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        play_sound_here(g, 0x22u);
        add_obj8(g, COUNT, 1);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, BASE_ATTR, obj8(g, BASE_ATTR) ^ 0x40u);
        set_a8(g, obj8(g, BASE_ATTR));
        set_obj16(g, OBJ_X_SPEED, 0u);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        set_a8(g, 7u);
        start_shake_y(g);
        play_sound_here(g, 0x72u);
    }
    drop_junk_below(g);
}

ROUTINE(cocoon_roll_stop) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x72u);
    }
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    if (obj8(g, OBJ_X_SPEED + 1u) != 0u) {
        drop_junk_below(g);
        return;
    }
    next_sub_state(g, 4u);
}

ROUTINE(cocoon_climb) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cocoon_climb_shoot_thread(g); break;
    case 2u: cocoon_climb_wait_thread(g); break;
    case 4u: cocoon_climb_rise(g); break;
    case 6u: cocoon_climb_rebuild_thread(g); break;
    default: break;
    }
}

static uint16_t shoot_thread_head(Game *g) {
    find_item_slot(g);
    uint16_t slot = g->x;
    fill_slot(g, slot, 0x13u, 0u);
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    put_at_object(g, slot);
    return slot;
}

ROUTINE(cocoon_climb_shoot_thread) {
    cocoon_remove_thread(g);
    set_animation(g, 0u);
    find_item_slot(g);
    set_ram16(g, HEAD_SLOT, g->x);
    uint16_t slot = g->x;
    fill_slot(g, slot, 0x13u, 0u);
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    put_at_object(g, slot);
    set_ram16(g, ANGLE, 0x8000u);
    set_obj16(g, SWING_SPEED, 0u);
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, THREAD_HIT, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x16u);
    set_obj8(g, UPLOAD_STEP, 0u);
    set_obj8(g, COCOON_TIMER, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(cocoon_climb_wait_thread) {
    uint8_t timer = obj8(g, COCOON_TIMER);
    if (timer < 3u) {
        set_obj8(g, COCOON_TIMER, (uint8_t)(timer + 1u));
    }
    set_a8(g, ram8(g, THREAD_HIT));
    if (ram8(g, THREAD_HIT) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
        set_obj8(g, COCOON_TIMER, 0u);
        set_obj8(g, COUNT, 0u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

static void cut_top_link(Game *g) {
    g->x = obj8(g, COUNT);
    uint16_t link = ram16(g, WRAM_PART_LIST + g->x);
    set_ram16(g, link, 0u);
    set_ram16(g, link + 2u, 0u);
    g->x = link & 0xFFu;
    g->y &= 0xFFu;
    add_obj8(g, COUNT, 2);
}

ROUTINE(cocoon_climb_rise) {
    move_object(g);
    add_obj8(g, COCOON_TIMER, 1);
    if (obj8(g, COCOON_TIMER) & 7u) {
        return;
    }
    cut_top_link(g);
    uint8_t length = (uint8_t)(ram8(g, THREAD_LENGTH) - 1u);
    set_ram8(g, THREAD_LENGTH, length);
    set_a8(g, length);
    if (length == 0x0Cu) {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(cocoon_climb_rebuild_thread) {
    cocoon_remove_thread(g);
    set_obj8(g, COUNT, 0u);
    do {
        set_ram16(g, 0x0000u, obj16(g, OBJ_X));
        set_ram16(g, 0x0002u, (uint16_t)(obj8(g, COUNT) * 4u + obj16(g, OBJ_Y) - 0x58u));
        spawn_cocoon_thread_link(g);
        add_obj8(g, COUNT, 2);
    } while (obj8(g, COUNT) < 0x18u);
    next_sub_state(g, 6u);
}

ROUTINE(cocoon_spin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cocoon_spin_start(g); break;
    case 2u: cocoon_spin_fire(g); break;
    default: break;
    }
}

ROUTINE(cocoon_spin_start) {
    play_sound_here(g, 0x70u);
    set_animation(g, 6u);
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_X) >= 0x80u ? 0xFFu : 1u);
    set_obj8(g, COUNT, (uint8_t)((random8(g) & 3u) + 2u));
    set_obj8(g, COCOON_TIMER, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void aim_from_spin(Game *g, uint16_t turn, uint16_t length) {
    reg_write16(g, CX4_WINDOW, (uint16_t)((obj16(g, COCOON_TIMER) * 4u + turn) & 0x1FFu));
    reg_write16(g, CX4_WINDOW + 3u, length);
    reg_write8(g, CX4_WINDOW + 2u, 0u);
    reg_write8(g, CX4_WINDOW + 5u, 0u);
    run_cx4(g, 0x13u);
}

static void fire_spin_shot(Game *g) {
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_ram16(g, HEAD_SLOT, slot);
    fill_slot(g, slot, 0x22u, 2u);
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    set_ram16(g, slot + OBJ_STEP, 0u);
    set_ram16(g, slot + 0x38u, g->dp);
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
    aim_from_spin(g, 0x80u, 0x00C0u);
    slot = ram16(g, HEAD_SLOT);
    set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + reg_read16(g, CX4_WINDOW + 7u)));
    set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + reg_read16(g, CX4_WINDOW + 10u)));
    g->x = slot & 0xFFu;
    aim_from_spin(g, 0x180u, 0x0800u);
    slot = ram16(g, HEAD_SLOT);
    set_ram16(g, slot + OBJ_X_SPEED, reg_read16(g, CX4_WINDOW + 7u));
    set_ram16(g, slot + OBJ_Y_SPEED, (uint16_t)(0u - reg_read16(g, CX4_WINDOW + 10u)));
    g->x = slot;
}

ROUTINE(cocoon_spin_fire) {
    if ((obj8(g, COCOON_TIMER) & 3u) == 0u) {
        fire_spin_shot(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    uint8_t before = obj8(g, COCOON_TIMER);
    set_ram8(g, 0x0000u, before);
    set_obj8(g, COCOON_TIMER, (uint8_t)(before + obj8(g, OBJ_CONTACT)));
    set_a8(g, obj8(g, COCOON_TIMER) ^ before);
    if ((obj8(g, COCOON_TIMER) ^ before) & 0x80u) {
        uint16_t hitbox = (uint16_t)(obj16(g, OBJ_HITBOX) + 0x0Au);
        if (hitbox >= 0xD350u) {
            hitbox = (uint16_t)COCOON_SPIN_FIRE_HITBOX;
        }
        set_obj16(g, OBJ_HITBOX, hitbox);
        if (count_down(g, COUNT)) {
            set_animation(g, 0u);
            set_obj8(g, OBJ_WEAKNESS, 0x16u);
            next_sub_state(g, 0u);
            return;
        }
    }
    set_a8(g, obj8(g, COCOON_TIMER) & 3u);
    if ((obj8(g, COCOON_TIMER) & 3u) == 0u) {
        play_sound_here(g, 0x71u);
    }
}

ROUTINE(cocoon_hatch) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR)));
    set_a8(g, obj8(g, BASE_ATTR));
    take_shot_hits(g);
    hurt_player_on_touch(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: cocoon_hatch_start(g); break;
    case 0x2u: cocoon_hatch_fall(g); break;
    case 0x4u: cocoon_hatch_wait_thread(g); break;
    case 0x6u: cocoon_hatch_rise(g); break;
    case 0x8u: cocoon_hatch_break_room(g); break;
    case 0xAu: cocoon_hatch_spawn_moth(g); break;
    default: break;
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    cocoon_draw_turned(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(cocoon_hatch_start) {
    if (obj8(g, OBJ_HEALTH) <= 0x0Cu) {
        set_obj8(g, OBJ_HEALTH, 0x0Cu);
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR)));
    start_anim(g, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    cocoon_speed_from_angle(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 2u) {
        set_obj16(g, OBJ_X_SPEED, 0xFFFFu);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 1u) {
        set_obj16(g, OBJ_X_SPEED, 1u);
    }
    set_ram16(g, ANGLE, 0x8000u);
    set_obj16(g, DRAWN_ANGLE, 0x8000u);
    set_obj16(g, SWING_SPEED, 0x8000u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(cocoon_hatch_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        shake_x(g);
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        shake_y(g);
        uint16_t slot = shoot_thread_head(g);
        g->x = slot & 0xFFu;
        g->y &= 0xFFu;
        set_ram8(g, THREAD_HIT, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(cocoon_hatch_wait_thread) {
    set_a8(g, ram8(g, THREAD_HIT));
    if (ram8(g, THREAD_HIT) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, COUNT, 0u);
        set_obj8(g, COCOON_TIMER, 0x80u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(cocoon_hatch_rise) {
    if (!count_down(g, COCOON_TIMER)) {
        move_object(g);
        if (!(ram8(g, THREAD_LENGTH) & 0x80u) && (obj8(g, COCOON_TIMER) & 3u) == 0u) {
            cut_top_link(g);
            add_ram8(g, THREAD_LENGTH, -1);
        }
        return;
    }
    set_obj8(g, COUNT, 0u);
    set_obj8(g, COCOON_TIMER, 1u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    check_stage_12(g);
    if (g->z) {
        set_obj8(g, OBJ_X_ACCEL, 8u);
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

static void break_blocks(Game *g, uint32_t table) {
    g->x = obj8(g, COUNT);
    if (obj8(g, OBJ_X_ACCEL) != 0u) {
        g->x = (uint8_t)(g->x + 0x10u);
    }
    set_a8(g, rom8(g, table + g->x));
    change_blocks_at(g);
    set_ram16(g, 0x0000u, ram16(g, BLOCK_X));
    set_ram16(g, 0x0002u, (uint16_t)(ram16(g, BLOCK_Y) + 0x10u));
    set_ram16(g, 0x0004u, 0x0508u);
    set_a8(g, 8u);
    spawn_effect_at(g);
}

static void burst_open(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0xFF80u);
    set_obj8(g, COUNT, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    do {
        find_effect_slot(g);
        uint16_t slot = g->x;
        fill_slot(g, slot, 0x37u, 2u);
        uint8_t attr = obj8(g, OBJ_ATTR) & 0xF1u;
        set_ram8(g, slot + OBJ_ATTR, attr);
        set_obj8(g, OBJ_ATTR, attr ^ 0x40u);
        set_ram8(g, slot + OBJ_X_ACCEL, 0u);
        set_ram8(g, slot + OBJ_Y_ACCEL, 8u);
        set_ram8(g, slot + OBJ_STATE, 0u);
        set_ram16(g, slot + OBJ_SUB_STATE, 0u);
        uint16_t speed = obj16(g, OBJ_X_SPEED);
        set_ram16(g, slot + OBJ_X_SPEED, speed);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - speed));
        set_ram16(g, slot + OBJ_Y_SPEED, 0u);
        set_ram16(g, slot + OBJ_SPAWN_FLAG, 0u);
        put_at_object(g, slot);
    } while (!count_down(g, COUNT));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    start_anim(g, 4u);
    set_obj8(g, COCOON_TIMER, 0x78u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
}

ROUTINE(cocoon_hatch_break_room) {
    if (!count_down(g, COCOON_TIMER)) {
        return;
    }
    set_obj8(g, COCOON_TIMER, 4u);
    g->x = obj8(g, OBJ_X_ACCEL);
    set_ram16(g, 0x0000u, rom16(g, COCOON_HATCH_BREAK_ROOM_DATA_3 + g->x));
    set_ram16(g, BLOCK_Y, rom16(g, COCOON_HATCH_BREAK_ROOM_DATA_4 + g->x));
    set_obj16(g, SWING_SPEED, (uint16_t)(obj8(g, COUNT) * 16u));
    set_ram16(g, BLOCK_X, (uint16_t)(ram16(g, 0x0000u) - obj16(g, SWING_SPEED)));
    break_blocks(g, COCOON_HATCH_BREAK_ROOM_DATA);
    g->x = obj8(g, OBJ_X_ACCEL);
    set_ram16(g, BLOCK_X, (uint16_t)(rom16(g, COCOON_HATCH_BREAK_ROOM_DATA_5 + g->x) + obj16(g, SWING_SPEED)));
    set_ram16(g, BLOCK_Y, rom16(g, COCOON_HATCH_BREAK_ROOM_DATA_6 + g->x));
    break_blocks(g, COCOON_HATCH_BREAK_ROOM_DATA_2);
    play_sound_here(g, 0x23u);
    uint8_t broken = (uint8_t)(obj8(g, COUNT) + 1u);
    set_obj8(g, COUNT, broken);
    set_a8(g, broken);
    if (broken >= 8u) {
        burst_open(g);
    }
}

ROUTINE(cocoon_hatch_spawn_moth) {
    if (!count_down(g, COCOON_TIMER)) {
        return;
    }
    find_enemy_slot(g);
    uint16_t slot = g->x;
    fill_slot(g, slot, 0x4Bu, 0u);
    set_ram8(g, slot + OBJ_HEALTH, obj8(g, OBJ_HEALTH));
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_obj8(g, OBJ_X, 0x80u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    put_at_object(g, slot);
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, (uint8_t)obj16(g, OBJ_Y));
    remove_object(g);
}

ROUTINE(spawn_cocoon_junk) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        fill_slot(g, slot, 0x22u, 0u);
        set_ram8(g, slot + OBJ_STATE, 0u);
        set_ram16(g, slot + OBJ_SUB_STATE, 0u);
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0000u)));
        set_ram16(g, slot + 0x38u, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_cocoon_thread_link) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    fill_slot(g, slot, 0x2Du, obj8(g, COUNT));
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    set_ram16(g, slot + OBJ_X, ram16(g, 0x0000u));
    set_ram16(g, slot + OBJ_Y, ram16(g, 0x0002u));
    set_ram16(g, WRAM_PART_LIST + obj8(g, COUNT), slot);
    g->x = obj8(g, COUNT);
    g->y = slot & 0xFFu;
}

ROUTINE(cocoon_draw_turned) {
    if (obj8(g, UPLOAD_STEP) == 0u) {
        set_obj16(g, DRAWN_ANGLE, ram16(g, ANGLE));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    load_frame_tiles_cx4(g);
    reg_write8(g, CX4_WINDOW + 2u, 0u);
    reg_write8(g, CX4_WINDOW + 0x11u, 0u);
    reg_write8(g, CX4_WINDOW + 0x14u, 0u);
    reg_write8(g, CX4_WINDOW + 0x17u, 0u);
    reg_write16(g, CX4_WINDOW + 4u, 0u);
    reg_write16(g, CX4_WINDOW + 7u, 0u);
    reg_write16(g, CX4_WINDOW + 10u, 0u);
    reg_write16(g, CX4_WINDOW + 13u, 0u);
    uint16_t turn = obj8(g, DRAWN_ANGLE + 1u);
    set_ram16(g, 0x0000u, turn);
    reg_write16(g, CX4_WINDOW, (uint16_t)((0x80u - turn) & 0x1FFu));
    reg_write8(g, CX4_WINDOW + 3u, 0x19u);
    reg_write8(g, CX4_WINDOW + 6u, 0x18u);
    reg_write8(g, CX4_WINDOW + 9u, 0x30u);
    reg_write8(g, CX4_WINDOW + 0x0Cu, 0x30u);
    reg_write16(g, CX4_WINDOW + 0x0Fu, obj16(g, SCALE));
    reg_write16(g, CX4_WINDOW + 0x12u, obj16(g, SCALE));
    reg_write8(g, CX4_WINDOW + 0x16u, 8u);
    g->x = obj8(g, UPLOAD_STEP);
    reg_write8(g, CX4_WINDOW + 0x15u, rom8(g, COCOON_DRAW_TURNED_DATA + g->x));
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, UPLOAD_STEP) + 0x0Fu));
    copy_cx4_picture(g);
    add_obj8(g, UPLOAD_STEP, 1);
    if (obj8(g, OBJ_SPAWN_FLAG + 1u) != 0u || obj8(g, UPLOAD_STEP) == 6u) {
        g->x = 0x30u;
        load_boss_tiles(g);
        set_obj8(g, UPLOAD_STEP, 0u);
        set_obj8(g, OBJ_SPAWN_FLAG + 1u, 0u);
    }
}

static void turn_thread(Game *g, uint16_t length) {
    reg_write16(g, CX4_WINDOW, (uint16_t)(ram16(g, ANGLE) >> 8));
    reg_write16(g, CX4_WINDOW + 3u, length);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    reg_write8(g, CX4_WINDOW + 2u, 0u);
    reg_write8(g, CX4_WINDOW + 5u, 0u);
    run_cx4(g, 0x13u);
}

ROUTINE(cocoon_thread_step_from_angle) {
    turn_thread(g, 0x0800u);
    set_ram16(g, THREAD_STEP_X, reg_read16(g, CX4_WINDOW + 7u));
    g->a = reg_read16(g, CX4_WINDOW + 10u);
    set_ram16(g, THREAD_STEP_Y, g->a);
}

ROUTINE(cocoon_speed_from_angle) {
    turn_thread(g, 0x0400u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_WINDOW + 7u));
    g->a = reg_read16(g, CX4_WINDOW + 10u);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(cocoon_remove_thread) {
    for (int at = 0x3A; at >= 0; at -= 2) {
        uint16_t link = ram16(g, WRAM_PART_LIST + (uint32_t)at);
        g->y = link;
        if (link != 0u) {
            set_ram16(g, link, 0u);
            set_ram16(g, link + 2u, 0u);
        }
        set_ram16(g, WRAM_PART_LIST + (uint32_t)at, 0u);
    }
    g->x = 0xFFFEu;
    g->a = 0u;
}

ROUTINE(cocoon_clear_thread_list) {
    for (int at = 0x3A; at >= 0; at -= 2) {
        set_ram16(g, WRAM_PART_LIST + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
    g->a = 0u;
}

ROUTINE(cocoon_find_last_link) {
    uint16_t link = 0u;
    for (int at = 0x16; at >= 0 && link == 0u; at -= 2) {
        link = ram16(g, WRAM_PART_LIST + (uint32_t)at);
    }
    set_ram16(g, 0x0000u, link);
    g->a = link;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(cocoon_accelerate_swing) {
    set_obj8(g, LAST_SWING_SIDE, ram8(g, ANGLE + 1u));
    uint16_t angle = ram16(g, ANGLE);
    uint16_t speed = (uint16_t)(obj16(g, SWING_SPEED) + (angle >= 0x8000u ? 0xFFF0u : 0x0010u));
    set_obj16(g, SWING_SPEED, speed);
    g->a = (uint16_t)(speed + angle);
    set_ram16(g, ANGLE, g->a);
}

ROUTINE(cocoon_count_swing) {
    set_a8(g, obj8(g, LAST_SWING_SIDE) ^ ram8(g, ANGLE + 1u));
    if (!(g->a & 0x80u)) {
        return;
    }
    uint16_t speed = obj16(g, SWING_SPEED);
    g->a = (uint16_t)(speed + ((speed & 0x8000u) ? 0xFF80u : 0x0080u));
    set_obj16(g, SWING_SPEED, g->a);
    add_obj8(g, COUNT, -1);
}

ROUTINE(cocoon_damage_look) {
    g->x = obj8(g, OBJ_SPAWN_FLAG);
    switch (g->x) {
    case 0u: cocoon_damage_flash(g); break;
    case 2u: cocoon_burn_start(g); break;
    case 4u: cocoon_burn_wait(g); break;
    case 6u: cocoon_burn_end(g); break;
    default: break;
    }
}

static void show_base_attr(Game *g) {
    set_a8(g, obj8(g, BASE_ATTR));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR)));
}

ROUTINE(cocoon_damage_flash) {
    uint8_t timer = obj8(g, HURT_TIMER);
    if (timer & 0x80u) {
        play_sound_here(g, 0x5Fu);
        start_anim(g, 1u);
        set_obj8(g, UPLOAD_STEP, 0u);
        set_a8(g, 2u);
        set_obj8(g, OBJ_SPAWN_FLAG, 2u);
        return;
    }
    if (timer == 0u) {
        show_base_attr(g);
        return;
    }
    set_obj8(g, HURT_TIMER, (uint8_t)(timer - 1u));
    if (((timer - 1u) & 2u) == 0u) {
        show_base_attr(g);
    } else {
        set_a8(g, 0x0Eu);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    set_a8(g, obj8(g, HURT_TIMER));
    if (obj8(g, HURT_TIMER) != 0u) {
        return;
    }
    set_obj8(g, OBJ_WEAKNESS, obj8(g, OBJ_SUB_STATE) == 2u ? 0u : 0x16u);
    start_anim(g, obj8(g, ANIMATION));
}

ROUTINE(cocoon_burn_start) {
    spawn_cocoon_smoke(g);
    set_a8(g, obj8(g, UPLOAD_STEP));
    if (obj8(g, UPLOAD_STEP) != 5u) {
        return;
    }
    uint8_t attr = (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Cu);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, BASE_ATTR, attr);
    set_a8(g, 4u);
    set_obj8(g, OBJ_SPAWN_FLAG, 4u);
}

ROUTINE(cocoon_burn_wait) {
    spawn_cocoon_smoke(g);
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    start_anim(g, obj8(g, ANIMATION));
    set_obj8(g, HURT_TIMER, 0u);
    set_a8(g, 6u);
    set_obj8(g, OBJ_SPAWN_FLAG, 6u);
}

ROUTINE(cocoon_burn_end) {
    set_a8(g, obj8(g, UPLOAD_STEP));
    if (obj8(g, UPLOAD_STEP) != 5u) {
        return;
    }
    uint8_t attr = obj8(g, BASE_ATTR) & 0xF1u;
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, BASE_ATTR, (uint8_t)(attr | 8u));
    set_obj8(g, OBJ_SPAWN_FLAG, 0u);
    uint8_t sub_state = obj8(g, OBJ_SUB_STATE);
    set_a8(g, sub_state == 2u ? 2u : 0x16u);
    set_obj8(g, OBJ_WEAKNESS, sub_state == 2u ? 0u : 0x16u);
}

ROUTINE(spawn_cocoon_smoke) {
    static const uint8_t area[] = {0x03u, 0u, 0x1Cu, 0u, 0x1Cu, 0u, 0x10u, 0u, 0x0Cu, 0u};
    for (uint32_t i = 0u; i < 10u; i++) {
        set_ram8(g, i, area[i]);
    }
    set_a8(g, 0x0Cu);
    spawn_random_smoke(g);
}

static uint16_t smoke_offset(Game *g, uint32_t mask) {
    random(g);
    return (uint16_t)((g->a & ram16(g, mask)) - ram16(g, 0x0006u));
}

ROUTINE(spawn_random_smoke) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & ram8(g, 0x0000u));
    if ((uint8_t)g->a == 0u) {
        find_effect_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            fill_slot(g, slot, 0x10u, 0x14u);
            set_ram8(g, slot + OBJ_STATE, 0u);
            set_ram8(g, slot + OBJ_SUB_STATE, 0x10u);
            set_ram8(g, slot + OBJ_STEP, 0u);
            set_ram8(g, slot + OBJ_ATTR, 0x34u);
            set_ram16(g, slot + OBJ_X, (uint16_t)(smoke_offset(g, 0x0002u) + obj16(g, OBJ_X)));
            g->a = (uint16_t)(smoke_offset(g, 0x0004u) + obj16(g, OBJ_Y));
            set_ram16(g, slot + OBJ_Y, g->a);
            set_ram16(g, slot + OBJ_X_SPEED, 0u);
            set_ram16(g, slot + OBJ_Y_SPEED, 0x0180u);
            g->a = 0x0180u;
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(cocoon_take_damage) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    set_obj8(g, OBJ_WEAKNESS, 5u);
    set_obj8(g, HURT_TIMER, 0x3Cu);
    uint8_t shot = ram8(g, WRAM_HIT_SHOT_TYPE);
    set_a8(g, shot);
    if (shot == 0x0Eu || shot == 0x17u || shot == 0x23u) {
        set_a8(g, 0xFFu);
        set_obj8(g, HURT_TIMER, 0xFFu);
        return;
    }
    play_sound_here(g, 0x21u);
    start_anim(g, 5u);
}

ROUTINE(cocoon_set_anim) {
    set_obj8(g, ANIMATION, (uint8_t)g->a);
    if (!(obj8(g, HURT_TIMER) & 0x80u)) {
        start_anim(g, obj8(g, ANIMATION));
    }
}
