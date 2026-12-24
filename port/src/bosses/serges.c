#include "helpers.h"

#define TIMER 0x33u
#define FACING_ATTR 0x34u
#define FLASH_TIMER 0x35u
#define BARRIER_TIMER 0x33u
#define PLATFORM_FLAGS 0x37u
#define MINE_SPOT 0x38u
#define MINED_SPOTS 0x39u
#define SPIN_SHOTS 0x3Au
#define SPIN_ANGLE 0x3Bu
#define SPAWNER 0x3Au
#define PART_BARRIER_TIMER 0x30u
#define SPIN_SPRITE_SET 0x97u
#define BODY_SPRITE_SET 0x7Cu
#define BOSS_ATTR (WRAM_SPRITE_SET_ATTR + 126u)

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    serges_set_anim(g);
}

static void sub_state(Game *g, uint8_t number) {
    set_a8(g, number);
    serges_set_sub_state(g);
}

static void set_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) | bits));
}

static void clear_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) & ~bits));
}

static void apply_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, FACING_ATTR)));
}

static bool on_floor(const Game *g) {
    return (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u;
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, TIMER, -1);
    return obj8(g, TIMER) == 0u;
}

static bool first_step(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static void idle(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void talk(Game *g, uint8_t message) {
    set_a8(g, message);
    open_message_window(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 1u));
}

static void freeze_shots(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FREEZE_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, value);
}

static void charge_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (obj16(g, TIMER) & 0x4000u) != 0u ? 0x0100u : 0xFF00u);
}

ROUTINE(serges_mine_spot_check) {
    for (int entry = 8; entry >= 0; entry -= 2) {
        uint16_t gap = (uint16_t)(rom16(g, SERGES_MINE_SPOT_CHECK_DATA + (uint32_t)entry)
                                  + ram16(g, WRAM_CAMERA_X) - obj16(g, OBJ_X) + 4u);
        if (gap < 8u) {
            uint8_t spot = (uint8_t)(entry >> 1);
            set_obj8(g, MINE_SPOT, spot);
            g->x = spot;
            set_a8(g, rom8(g, SERGES_LAY_MINE_DATA + spot));
            if (((uint8_t)g->a & obj8(g, MINED_SPOTS)) == 0u) {
                sub_state(g, 4u);
            }
            return;
        }
    }
}

static void spawn_helper(Game *g, uint8_t kind) {
    set_ram8(g, 0x0000u, kind);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x56u);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
        g->a = obj16(g, OBJ_SPAWN_FLAG);
        set_ram16(g, slot + SPAWNER, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(serges_spawn_shot) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, ram8(g, 0x0000u));
        set_ram8(g, shot + MINE_SPOT, obj8(g, MINE_SPOT));
        copy_look(g);
        g->a = g->dp;
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(update_serges) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: serges_boss(g); break;
    case 2u: serges_hover_platform(g); break;
    case 4u: serges_barrier(g); break;
    default: break;
    }
}

ROUTINE(serges_boss) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_enter(g); break;
    case 2u: serges_fight(g); break;
    case 4u: serges_dying(g); break;
    case 6u: serges_remove(g); break;
    default: break;
    }
}

ROUTINE(serges_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: serges_enter_start(g); break;
    case 0x2u: serges_enter_drop(g); break;
    case 0x4u: serges_enter_land(g); break;
    case 0x6u: serges_enter_talk(g); break;
    case 0x8u: serges_enter_pose(g); break;
    case 0xAu: serges_fill_health(g); break;
    default: break;
    }
}

ROUTINE(serges_enter_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FACING_ATTR, 0u);
    set_obj8(g, OBJ_WEAKNESS, 9u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, MINED_SPOTS, 0u);
    set_obj8(g, PLATFORM_FLAGS, 0x40u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_ENTER_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SERGES_ENTER_START_TILE_SET);
    place_hunter_in_room(g);
    set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    serges_spawn_platform(g);
    anim(g, 0u);
    set_a8(g, 0x61u);
    sound_upload_long(g);
    set_a8(g, 0x1Bu);
    sound_play_song_long(g);
}

ROUTINE(serges_enter_drop) {
    move_speed_y_brake_x(g);
    if (((0xFF00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    collide_terrain(g);
    if (on_floor(g)) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, TIMER, 0x1Eu);
    }
    serges_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(serges_enter_land) {
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        anim(g, 1u);
        uint8_t seen = ram8(g, WRAM_HUNTER_STATE + 1u);
        set_a8(g, seen);
        if ((seen & 0x20u) == 0u) {
            set_ram8(g, WRAM_HUNTER_STATE + 1u, (uint8_t)(seen | 0x20u));
            set_obj8(g, OBJ_SUB_STATE, 6u);
            talk(g, 0x1Eu);
        }
    }
    draw_on_screen(g);
}

ROUTINE(serges_enter_talk) {
    if (ram8(g, WRAM_MESSAGE_STATE) < 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(serges_enter_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        serges_drop_object(g);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, PLATFORM_FLAGS, 0u);
        set_obj8(g, TIMER, 2u);
    }
    serges_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(serges_fill_health) {
    hunter_fill_health(g);
    if (obj8(g, OBJ_STATE) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, TIMER, 0x14u);
    }
}

ROUTINE(serges_fight) {
    set_obj8(g, OBJ_ATTR, ram8(g, BOSS_ATTR));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: serges_choose(g); break;
    case 0x2u: serges_glide(g); break;
    case 0x4u: serges_lay_mine(g); break;
    case 0x6u: serges_hit_wind_up(g); break;
    case 0x8u: serges_guard(g); break;
    case 0xAu: serges_spin_jump(g); break;
    case 0xCu: serges_pause(g); break;
    default: break;
    }
    end_if_player_dead(g);
    collide_terrain(g);
    g->y = 1u;
    hunter_hurt_flash(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_a8(g, 4u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_ram8(g, WRAM_BOSS_BEATEN, 4u);
            play_sound_here(g, 0x21u);
            return;
        }
        play_sound_here(g, 0x21u);
        set_a8(g, obj8(g, OBJ_SUB_STATE));
        if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
            sub_state(g, 6u);
        }
        set_a8(g, 0x0Eu);
        clear_bits(g, OBJ_ATTR, 0x0Eu);
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 5u);
        set_a8(g, 5u);
    }
    if (obj8(g, OBJ_SUB_STATE) < 4u && (ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        sub_state(g, 8u);
    }
    hurt_player_on_touch(g);
    apply_facing(g);
    draw_on_screen(g);
}

ROUTINE(serges_pause) {
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(serges_choose) {
    g->x = 2u;
    random(g);
    set_a8(g, (uint8_t)g->a & 3u);
    if ((uint8_t)g->a == 0u) {
        g->x = 0x0Au;
    }
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
    set_obj8(g, OBJ_STEP, 0u);
    set_a8(g, 1u);
    clear_bits(g, PLATFORM_FLAGS, 1u);
}

ROUTINE(serges_glide) {
    if (first_step(g)) {
        hunter_face_player(g);
        charge_speed(g);
        random(g);
        set_obj8(g, TIMER, (uint8_t)(((uint8_t)g->a & 0x3Fu) + 0x10u));
        set_bits(g, PLATFORM_FLAGS, 1u);
        anim(g, 3u);
        return;
    }
    if (timer_ran_out(g)) {
        idle(g);
    }
    move_object_x(g);
    serges_mine_spot_check(g);
}

ROUTINE(serges_lay_mine) {
    if (first_step(g)) {
        set_bits(g, PLATFORM_FLAGS, 0x80u);
        anim(g, 4u);
        return;
    }
    set_a8(g, 0x80u);
    clear_bits(g, PLATFORM_FLAGS, 0x80u);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        g->x = obj8(g, MINE_SPOT);
        set_a8(g, rom8(g, SERGES_LAY_MINE_DATA + g->x));
        set_bits(g, MINED_SPOTS, (uint8_t)g->a);
        serges_spawn_mine(g);
    }
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        sub_state(g, 2u);
        set_a8(g, 1u);
        set_bits(g, PLATFORM_FLAGS, 1u);
    }
    serges_step_anim(g);
}

ROUTINE(serges_hit_wind_up) {
    if (first_step(g)) {
        set_bits(g, PLATFORM_FLAGS, 1u);
        anim(g, 5u);
        return;
    }
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        sub_state(g, 0x0Au);
    }
    serges_step_anim(g);
}

ROUTINE(serges_guard) {
    if (first_step(g)) {
        set_bits(g, PLATFORM_FLAGS, 1u);
        set_obj8(g, TIMER, 0x3Cu);
        anim(g, 2u);
        return;
    }
    if (timer_ran_out(g)) {
        idle(g);
    }
    serges_step_anim(g);
}

ROUTINE(serges_spin_jump) {
    if (first_step(g)) {
        set_bits(g, PLATFORM_FLAGS, 1u);
        set_obj8(g, OBJ_SPRITE_SET, SPIN_SPRITE_SET);
        anim(g, 0u);
        hunter_face_player(g);
        set_obj8(g, SPIN_SHOTS, 0u);
        set_obj8(g, TIMER, 0x1Eu);
        set_obj16(g, SPIN_ANGLE, 0u);
        charge_speed(g);
        set_obj16(g, OBJ_Y_SPEED, 0x0480u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0018u);
        set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    }
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        idle(g);
        set_obj8(g, OBJ_SPRITE_SET, BODY_SPRITE_SET);
        anim(g, 2u);
    }
    move_brake_both(g);
    serges_draw_spin(g);
    serges_spin_fire(g);
}

ROUTINE(serges_dying) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: serges_dying_start(g); break;
    case 2u: serges_dying_freeze(g); break;
    case 4u: serges_dying_fall(g); break;
    case 6u: serges_dying_talk(g); break;
    case 8u: serges_leave(g); break;
    default: break;
    }
    apply_facing(g);
    draw_on_screen(g);
}

ROUTINE(serges_dying_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_HUNTER_STATE + 1u, (uint8_t)(ram8(g, WRAM_STAGE) | 0xC0u));
    set_obj8(g, OBJ_ATTR, ram8(g, BOSS_ATTR));
    set_obj8(g, TIMER, 0x3Cu);
    set_a8(g, 1u);
    freeze_shots(g, 1u);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 1u);
    player_hold_for_scene(g);
}

ROUTINE(serges_dying_freeze) {
    if (!timer_ran_out(g)) {
        return;
    }
    freeze_shots(g, 0u);
    player_resume(g);
    player_enter_door(g);
    set_obj8(g, OBJ_SPRITE_SET, BODY_SPRITE_SET);
    anim(g, 2u);
    uint8_t next = 4u;
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    g->x = 4u;
    if (on_floor(g)) {
        hunter_face_player(g);
        talk(g, 0x1Fu);
        next = 6u;
        g->x = 6u;
    }
    set_obj8(g, OBJ_SUB_STATE, next);
}

ROUTINE(serges_dying_fall) {
    move_brake_both(g);
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (on_floor(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        talk(g, 0x1Fu);
        hunter_face_player(g);
    }
}

ROUTINE(serges_dying_talk) {
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    if (ram8(g, WRAM_MESSAGE_STATE) < 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_bits(g, PLATFORM_FLAGS, 0x40u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        set_a8(g, 0x40u);
    }
    serges_step_anim(g);
}

ROUTINE(serges_leave) {
    set_a8(g, obj8(g, OBJ_VISIBLE));
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_a8(g, 6u);
        set_obj8(g, OBJ_STATE, 6u);
    }
    move_speed_y_brake_x(g);
}

ROUTINE(serges_remove) {
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_BOSS_BEATEN, 0u);
    remove_object(g);
}

ROUTINE(serges_spawn_barrier) {
    spawn_helper(g, 4u);
}

ROUTINE(serges_spawn_platform) {
    spawn_helper(g, 2u);
}

ROUTINE(serges_drop_object) {
    set_a8(g, 0x27u);
    set_ram8(g, 0x0000u, 0x27u);
    serges_spawn_shot(g);
}

ROUTINE(serges_spawn_mine) {
    set_a8(g, 0x25u);
    set_ram8(g, 0x0000u, 0x25u);
    serges_spawn_shot(g);
}

ROUTINE(serges_set_palette_5) {
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au));
    set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
}

ROUTINE(serges_hover_platform) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_hover_platform_start(g); break;
    case 2u: serges_hover_platform_run(g); break;
    case 4u: serges_hover_platform_remove(g); break;
    default: break;
    }
}

ROUTINE(serges_hover_platform_start) {
    init_object(g);
    serges_set_palette_5(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_HOVER_PLATFORM_START_HITBOX);
    serges_spawn_barrier(g);
    anim(g, 7u);
}

ROUTINE(serges_hover_platform_run) {
    uint16_t parent = obj16(g, OBJ_SPAWN_FLAG);
    g->x = parent;
    set_a8(g, ram8(g, (uint16_t)(parent + OBJ_STATE)));
    if ((uint8_t)g->a == 6u) {
        set_a8(g, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    uint8_t flags = ram8(g, (uint16_t)(parent + PLATFORM_FLAGS));
    if (flags >= 0x80u) {
        anim(g, 8u);
    } else {
        set_a8(g, (uint8_t)(flags >> 1));
        if ((flags & 1u) != 0u) {
            anim(g, 7u);
        }
    }
    g->x = obj16(g, OBJ_SPAWN_FLAG);
    set_obj8(g, OBJ_CONTACT, 0u);
    if ((ram8(g, (uint16_t)(g->x + PLATFORM_FLAGS)) & 0x40u) == 0u) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_a8(g, 0x80u);
        set_obj8(g, OBJ_CONTACT, 0x80u);
        push_player_out(g);
        touch_player(g);
        serges_hover_platform_hurt(g);
    }
    parent = obj16(g, OBJ_SPAWN_FLAG);
    g->a = ram16(g, (uint16_t)(parent + OBJ_X));
    set_obj16(g, OBJ_X, g->a);
    if ((ram16(g, (uint16_t)(parent + 0x36u)) & 0x4000u) != 0u) {
        g->a = (uint16_t)(ram16(g, (uint16_t)(parent + OBJ_Y)) + 0x001Cu);
        set_obj16(g, OBJ_Y, g->a);
    }
    g->x = parent & 0xFFu;
    g->y &= 0xFFu;
    uint8_t contact = obj8(g, OBJ_CONTACT);
    set_a8(g, (uint8_t)(contact >> 1));
    if ((contact & 1u) != 0u) {
        carry_player(g);
    }
    serges_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(serges_hover_platform_remove) {
    remove_object(g);
}

ROUTINE(serges_barrier) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        init_object(g);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, OBJ_HEALTH, 0x7Fu);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_BARRIER_HITBOX);
        set_obj8(g, BARRIER_TIMER, 0u);
        anim(g, 0x0Cu);
        return;
    }
    uint16_t parent = obj16(g, OBJ_SPAWN_FLAG);
    set_obj16(g, OBJ_X, ram16(g, (uint16_t)(parent + OBJ_X)));
    g->a = ram16(g, (uint16_t)(parent + OBJ_Y));
    set_obj16(g, OBJ_Y, g->a);
    set_a8(g, ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u));
    if (((uint8_t)g->a & 0x40u) != 0u) {
        set_a8(g, 0x46u);
        set_obj8(g, BARRIER_TIMER, 0x46u);
    }
    uint16_t boss = obj16(g, SPAWNER);
    g->x = boss;
    set_a8(g, ram8(g, boss));
    if ((uint8_t)g->a == 0u) {
        remove_object(g);
        return;
    }
    set_a8(g, obj8(g, BARRIER_TIMER));
    if (obj8(g, BARRIER_TIMER) == 0u) {
        return;
    }
    add_obj8(g, BARRIER_TIMER, -1);
    uint8_t left = obj8(g, BARRIER_TIMER);
    set_a8(g, left);
    if (left >= 0x3Cu) {
        return;
    }
    set_a8(g, left & 0x0Fu);
    if ((uint8_t)g->a == 0u) {
        play_sound_here(g, 0x77u);
    }
    set_a8(g, obj8(g, BARRIER_TIMER));
    set_ram8(g, (uint16_t)(boss + PART_BARRIER_TIMER), (uint8_t)g->a);
    g->x = boss & 0xFFu;
    g->y &= 0xFFu;
    take_shot_hits(g);
    uint8_t frame = ram8(g, WRAM_FRAME_COUNTER);
    set_a8(g, (uint8_t)(frame >> 1));
    if ((frame & 1u) != 0u) {
        draw_on_screen(g);
    }
}
