#include "helpers.h"

#define AGILE_TIMER 0x33u
#define HUNTER_MIRROR 0x34u
#define HUNTER_FLASH 0x35u
#define AGILE_SAVED_WEAKNESS 0x36u
#define AGILE_SAVED_SECTION 0x37u
#define AGILE_OTHER_HUNTER 0x38u
#define LOADING_FLAG 0x0040u
#define MIRROR_RIGHT 0x40u

static void queue_sound(Game *g, uint8_t command, uint8_t options) {
    set_a8(g, command);
    g->y = options;
    sound_queue_long(g);
}

static void message(Game *g, uint8_t number) {
    set_a8(g, number);
    open_message_window(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 1u));
}

static void set_animation(Game *g, uint8_t number) {
    set_a8(g, number);
    agile_set_anim(g);
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void apply_look(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, HUNTER_MIRROR)));
}

static void write_trail_gap(Game *g) {
    uint8_t at = obj8(g, OBJ_GROUP);
    set_ram8(g, WRAM_AGILE_TRAIL_HEIGHTS + at, 0xFFu);
    set_ram8(g, WRAM_AGILE_TRAIL_HEIGHTS + at + 1u, 0xFFu);
}

static void next_trail_entry(Game *g) {
    add_obj8(g, OBJ_GROUP, 2);
}

static void start_trail(Game *g) {
    spawn_agile_trail(g);
    clear_agile_trail(g);
    set_obj8(g, OBJ_GROUP, 0u);
}

ROUTINE(update_agile) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        g->x = obj8(g, OBJ_STATE);
        switch (g->x) {
        case 0u: agile_trail_start(g); break;
        case 2u: agile_trail_follow(g); break;
        case 4u: agile_trail_remove(g); break;
        default: break;
        }
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_intro(g); break;
    case 2u: agile_fight(g); break;
    case 4u: agile_defeated(g); break;
    case 6u: agile_remove(g); break;
    case 8u: agile_wait_other_hunter(g); break;
    default: break;
    }
}

ROUTINE(agile_intro) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: agile_lock_room(g); break;
    case 0x02u: agile_check_hunter(g); break;
    case 0x04u: agile_start(g); break;
    case 0x06u: agile_enter_drop(g); break;
    case 0x08u: agile_enter_wait(g); break;
    case 0x0Au: agile_enter_talk(g); break;
    case 0x0Cu: agile_enter_stand(g); break;
    case 0x0Eu: agile_enter_pose(g); break;
    case 0x10u: agile_enter_fill_health(g); break;
    default: break;
    }
}

ROUTINE(agile_lock_room) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_obj8(g, AGILE_SAVED_SECTION, ram8(g, WRAM_SECTION_DATA));
    find_hunter_in_stage(g);
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    if (g->n) {
        remove_object(g);
        return;
    }
    g->x = ram8(g, WRAM_STAGE);
    set_a8(g, (uint8_t)(rom8(g, AGILE_LOCK_ROOM_DATA + g->x) + ram8(g, 0x0000u)));
    set_ram8(g, WRAM_SECTION_DATA, (uint8_t)g->a);
    start_load_section_sprites_long(g);
}

ROUTINE(agile_check_hunter) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    find_hunter_in_stage(g);
    g->x = (uint8_t)(g->a * 2u);
    switch (g->x) {
    case 0u: agile_intro_is_agile(g); break;
    case 2u: agile_intro_is_serges(g); break;
    case 4u: agile_intro_is_violen(g); break;
    default: break;
    }
}

ROUTINE(agile_intro_is_agile) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

static void start_other_hunter(Game *g, uint8_t type) {
    set_ram8(g, 0x0000u, type);
    find_enemy_slot(g);
    if (g->z) {
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, type);
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        set_obj16(g, AGILE_OTHER_HUNTER, g->x);
        set_obj8(g, OBJ_STATE, 8u);
    }
    g->x &= 0xFFu;
}

ROUTINE(agile_intro_is_serges) {
    start_other_hunter(g, 0x56u);
}

ROUTINE(agile_intro_is_violen) {
    start_other_hunter(g, 0x5Au);
}

ROUTINE(agile_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, HUNTER_MIRROR, 0u);
    set_obj8(g, OBJ_WEAKNESS, 7u);
    set_obj8(g, HUNTER_FLASH, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)AGILE_START_HITBOX);
    place_hunter_in_room(g);
    start_trail(g);
    set_obj8(g, AGILE_TIMER, 0x14u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_animation(g, 0u);
    set_a8(g, 0x62u);
    sound_upload_long(g);
    set_a8(g, 0x1Bu);
    sound_play_song_long(g);
}

ROUTINE(agile_enter_drop) {
    move_brake_both(g);
    if (obj8(g, AGILE_TIMER) != 0u) {
        add_obj8(g, AGILE_TIMER, -1);
        record_agile_trail(g);
    } else {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, AGILE_TIMER, 0x20u);
            g->x = obj8(g, OBJ_GROUP);
            write_trail_gap(g);
        } else {
            record_agile_trail(g);
        }
    }
    draw_on_screen(g);
}

ROUTINE(agile_enter_wait) {
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        uint8_t hunters = ram8(g, WRAM_HUNTER_STATE);
        if (!(hunters & 0x20u)) {
            set_ram8(g, WRAM_HUNTER_STATE, (uint8_t)(hunters | 0x20u));
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            message(g, 0x1Au);
        }
    }
    next_trail_entry(g);
    draw_on_screen(g);
}

ROUTINE(agile_enter_talk) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
    draw_on_screen(g);
}

ROUTINE(agile_enter_stand) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_animation(g, 1u);
    }
    agile_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(agile_enter_pose) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_obj8(g, AGILE_TIMER, 2u);
    }
    agile_step_anim(g);
    draw_on_screen(g);
}

ROUTINE(agile_enter_fill_health) {
    hunter_fill_health(g);
}

ROUTINE(agile_fight) {
    end_if_player_dead(g);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 73u));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: agile_choose_attack(g); break;
    case 0x02u: agile_dash(g); break;
    case 0x04u: agile_jump_slash(g); break;
    case 0x06u: agile_guard(g); break;
    case 0x08u: agile_turn(g); break;
    case 0x0Au: agile_stand_after_win(g); break;
    default: break;
    }
    g->y = 0u;
    hunter_hurt_flash(g);
    apply_look(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_ram8(g, WRAM_BOSS_BEATEN, 4u);
            collide_terrain(g);
            play_sound_here(g, 0x21u);
            return;
        }
        play_sound_here(g, 0x21u);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        set_obj8(g, HUNTER_FLASH, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 5u);
    }
    hurt_player_on_touch(g);
    collide_terrain(g);
    draw_on_screen(g);
}

ROUTINE(agile_choose_attack) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_animation(g, 2u);
    }
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        go_sub_state(g, 0x0Au);
        return;
    }
    agile_pick_attack_row(g);
    uint8_t row = (uint8_t)g->x;
    set_ram8(g, 0x0000u, row);
    g->x = (uint8_t)((random8(g) & 7u) + row);
    go_sub_state(g, rom8(g, AGILE_CHOOSE_ATTACK_DATA + g->x));
}

ROUTINE(agile_dash) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, (obj8(g, HUNTER_MIRROR) & MIRROR_RIGHT) ? 0x0500u : 0xFB00u);
        set_obj8(g, OBJ_GROUP, 0u);
        set_animation(g, 7u);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        play_sound_here(g, 0x71u);
    }
    spawn_agile_dash_dust(g);
    agile_dash_hit(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        go_sub_state(g, 0u);
        return;
    }
    move_object_x(g);
    agile_step_anim(g);
}

ROUTINE(agile_jump_slash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: agile_jump_slash_start(g); break;
    case 2u: agile_jump_slash_crouch(g); break;
    case 4u: agile_jump_slash_rise(g); break;
    case 6u: agile_jump_slash_fall(g); break;
    case 8u: agile_jump_slash_land(g); break;
    default: break;
    }
}

ROUTINE(agile_jump_slash_start) {
    set_obj8(g, OBJ_STEP, 2u);
    set_animation(g, 3u);
}

ROUTINE(agile_jump_slash_crouch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, AGILE_TIMER, 0x0Fu);
        set_obj16(g, OBJ_Y_SPEED, 0x0800u);
        spawn_agile_wave(g);
    }
    agile_step_anim(g);
}

ROUTINE(agile_jump_slash_rise) {
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_animation(g, 5u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    }
    move_object_y(g);
}

ROUTINE(agile_jump_slash_fall) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_animation(g, 6u);
    }
    move_brake_both(g);
}

ROUTINE(agile_jump_slash_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        go_sub_state(g, 0u);
        return;
    }
    agile_step_anim(g);
}

ROUTINE(agile_guard) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, AGILE_TIMER, 0x40u);
        set_animation(g, 2u);
        return;
    }
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) == 0u) {
        go_sub_state(g, 0u);
        return;
    }
    agile_step_anim(g);
}

ROUTINE(agile_turn) {
    hunter_face_player(g);
    go_sub_state(g, 0u);
}

ROUTINE(agile_stand_after_win) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        hunter_face_player(g);
        set_animation(g, 0u);
        return;
    }
    agile_step_anim(g);
}

ROUTINE(agile_defeated) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: agile_defeat_start(g); break;
    case 0x02u: agile_defeat_check_floor(g); break;
    case 0x04u: agile_defeat_fall(g); break;
    case 0x06u: agile_defeat_talk(g); break;
    case 0x08u: agile_defeat_rise(g); break;
    case 0x0Au: agile_defeat_call(g); break;
    case 0x0Cu: agile_defeat_call_wait(g); break;
    case 0x0Eu: agile_defeat_restore_room(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) < 0x0Au) {
        apply_look(g);
        draw_on_screen(g);
    }
}

ROUTINE(agile_defeat_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_HUNTER_STATE, (uint8_t)(ram8(g, WRAM_STAGE) | 0xC0u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 73u));
    set_obj8(g, AGILE_TIMER, 0x3Cu);
    set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
    set_a8(g, 1u);
    player_hold_for_scene(g);
}

ROUTINE(agile_defeat_check_floor) {
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) != 0u) {
        return;
    }
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    player_resume(g);
    player_enter_door(g);
    uint8_t next = 4u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_animation(g, 0u);
        hunter_face_player(g);
        message(g, 0x1Bu);
        next = 6u;
    }
    g->x = next;
    set_obj8(g, OBJ_SUB_STATE, next);
}

ROUTINE(agile_defeat_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        message(g, 0x1Bu);
        hunter_face_player(g);
        set_animation(g, 0u);
    }
}

ROUTINE(agile_defeat_talk) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        start_trail(g);
        set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    }
    agile_step_anim(g);
}

ROUTINE(agile_defeat_rise) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, AGILE_TIMER, 0x20u);
        g->x = obj8(g, OBJ_GROUP);
        write_trail_gap(g);
        return;
    }
    move_object_y(g);
    record_agile_trail(g);
}

ROUTINE(agile_defeat_call) {
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        queue_sound(g, 0xF6u, 2u);
        find_hunter_in_stage(g);
        g->x = (uint8_t)g->a;
        message(g, rom8(g, AGILE_DEFEAT_CALL_DATA + g->x));
    }
    next_trail_entry(g);
}

ROUTINE(agile_defeat_call_wait) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_a8(g, obj8(g, AGILE_SAVED_SECTION));
        set_ram8(g, WRAM_SECTION_DATA, (uint8_t)g->a);
        start_load_section_sprites_long(g);
    }
}

static void open_exit_blocks(Game *g) {
    g->x = ram8(g, WRAM_STAGE);
    uint8_t blocks = rom8(g, SPAWN_AGILE_DASH_DUST_DATA + g->x);
    set_a8(g, blocks);
    if (!(blocks & 0x80u)) {
        change_blocks(g);
    }
}

ROUTINE(agile_defeat_restore_room) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 6u);
    g->x = ram8(g, WRAM_STAGE);
    set_a8(g, rom8(g, STAGE_LOAD_DATA + g->x));
    sound_play_song_long(g);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 4u);
    player_leave_door(g);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_BOSS_BEATEN, 0u);
    g->x = (uint8_t)(ram8(g, WRAM_STAGE) * 4u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, rom16(g, AGILE_DEFEAT_RESTORE_ROOM_CAMERA_TARGET_MIN_X + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, rom16(g, AGILE_DEFEAT_RESTORE_ROOM_CAMERA_TARGET_MAX_X + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, rom16(g, AGILE_DEFEAT_RESTORE_ROOM_CAMERA_TARGET_MIN_Y + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, rom16(g, AGILE_DEFEAT_RESTORE_ROOM_CAMERA_TARGET_MAX_Y + g->x));
    open_exit_blocks(g);
}

ROUTINE(agile_remove) {
    remove_object(g);
}

ROUTINE(agile_trail_start) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, HUNTER_MIRROR)));
    set_obj8(g, OBJ_LAYER, 4u);
    set_animation(g, 0u);
    agile_trail_follow(g);
}

ROUTINE(agile_trail_follow) {
    read_agile_trail(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(agile_trail_remove) {
    remove_object(g);
}

ROUTINE(agile_wait_other_hunter) {
    g->x = obj8(g, AGILE_OTHER_HUNTER);
    uint16_t other = obj16(g, AGILE_OTHER_HUNTER);
    if (mem8(g, 0x060000u + other) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, AGILE_TIMER, 1u);
    }
}

ROUTINE(agile_set_anim) {
    set_anim(g);
}

ROUTINE(agile_step_anim) {
    step_anim(g);
}

ROUTINE(spawn_agile_trail) {
    for (g->y = 2u; g->y != 0u; g->y--) {
        find_enemy_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x36u);
        set_ram8(g, slot + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, slot + HUNTER_MIRROR, obj8(g, HUNTER_MIRROR));
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(clear_agile_trail) {
    uint16_t height = obj16(g, OBJ_Y);
    for (int at = 0xFE; at >= 0; at -= 2) {
        set_ram16(g, WRAM_AGILE_TRAIL_HEIGHTS + (uint32_t)at, height);
    }
}

ROUTINE(record_agile_trail) {
    g->x = obj8(g, OBJ_GROUP);
    set_ram16(g, WRAM_AGILE_TRAIL_HEIGHTS + g->x, obj16(g, OBJ_Y));
    next_trail_entry(g);
}

ROUTINE(read_agile_trail) {
    uint16_t leader = obj16(g, OBJ_SPAWN_FLAG);
    uint16_t which = (uint16_t)((obj8(g, OBJ_PARAM) - 1u) * 2u);
    uint16_t at = (uint16_t)((mem8(g, 0x060000u + leader + 0x10u) + rom16(g, READ_AGILE_TRAIL_DATA + which)) & 0xFFu);
    uint16_t height = ram16(g, WRAM_AGILE_TRAIL_HEIGHTS + at);
    g->z = height == 0xFFFFu;
    if (!g->z) {
        set_obj16(g, OBJ_Y, height);
    }
}

ROUTINE(hunter_face_player) {
    uint8_t mirror = (uint8_t)(obj8(g, HUNTER_MIRROR) & ~MIRROR_RIGHT);
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        mirror |= MIRROR_RIGHT;
    }
    set_obj8(g, HUNTER_MIRROR, mirror);
}

ROUTINE(hunter_hurt_flash) {
    if (obj8(g, HUNTER_FLASH) == 0u) {
        return;
    }
    g->x = rom8(g, HUNTER_HURT_FLASH_DATA + g->y);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + g->x));
    if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    add_obj8(g, HUNTER_FLASH, -1);
    if (obj8(g, HUNTER_FLASH) != 0u) {
        return;
    }
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + g->x));
    if (ram8(g, WRAM_STAGE) == 9u) {
        set_obj8(g, OBJ_WEAKNESS, 0x1Fu);
    } else {
        set_obj8(g, OBJ_WEAKNESS, rom8(g, HUNTER_HURT_FLASH_WEAKNESS + g->y));
    }
}

ROUTINE(agile_dash_hit) {
    set_obj8(g, AGILE_SAVED_WEAKNESS, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)AGILE_DASH_HIT_HITBOX);
    apply_look(g);
    take_shot_hits(g);
    hurt_player_on_touch(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)AGILE_START_HITBOX);
    set_obj8(g, OBJ_WEAKNESS, obj8(g, AGILE_SAVED_WEAKNESS));
}

ROUTINE(spawn_agile_wave) {
    find_enemy_shot_slot(g);
    if (g->z) {
        play_sound_here(g, 0x72u);
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x18u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, HUNTER_MIRROR));
        set_ram8(g, slot + OBJ_PARAM, obj8(g, HUNTER_MIRROR));
        g->y = (uint16_t)(obj16(g, OBJ_Y) + 0xFFE0u) >= ram16(g, WRAM_PLAYER_Y) ? 0u : 1u;
        set_ram8(g, slot + OBJ_PARAM, (uint8_t)g->y);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(agile_pick_attack_row) {
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    bool too_near;
    bool near;
    if (!(obj8(g, HUNTER_MIRROR) & MIRROR_RIGHT)) {
        uint16_t edge = (uint16_t)(obj16(g, OBJ_X) + 0x10u);
        too_near = edge < player;
        near = (uint16_t)(edge - 0x20u) < player;
    } else {
        uint16_t edge = (uint16_t)(obj16(g, OBJ_X) + 0xFFF0u);
        too_near = edge >= player;
        near = (uint16_t)(edge + 0x20u) >= player;
    }
    if (too_near) {
        g->x = 0x18u;
    } else if (near) {
        g->x = 0x10u;
    } else {
        g->x = (uint16_t)(obj16(g, OBJ_Y) + 0xFFE0u) >= ram16(g, WRAM_PLAYER_Y) ? 0x08u : 0u;
    }
}

ROUTINE(spawn_agile_dash_dust) {
    if (obj8(g, OBJ_GROUP) >= 6u || (ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_obj8(g, OBJ_GROUP, 1);
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x31u);
        set_ram8(g, slot + OBJ_PARAM, 0u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x1Cu));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(place_hunter_in_room) {
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    g->x = (uint8_t)(ram8(g, WRAM_STAGE) * 4u);
    uint16_t left = rom16(g, PLACE_HUNTER_IN_ROOM_CAMERA_TARGET_MIN_X + g->x);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, left);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, left);
    set_obj16(g, OBJ_X, (uint16_t)(left + 0xD0u));
    uint16_t top = rom16(g, PLACE_HUNTER_IN_ROOM_CAMERA_TARGET_MIN_Y + g->x);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, top);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, top);
    set_obj16(g, OBJ_Y, top);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(hunter_fill_health) {
    add_obj8(g, AGILE_TIMER, -1);
    if (obj8(g, AGILE_TIMER) == 0u) {
        set_obj8(g, AGILE_TIMER, 2u);
        uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
        if (health != 0x20u) {
            set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
            play_sound_here(g, 0x15u);
        } else {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            player_leave_door(g);
        }
    }
    draw_on_screen(g);
}

ROUTINE(find_hunter_in_stage) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    uint8_t who = 0u;
    while (who < 3u && (ram8(g, WRAM_HUNTER_STATE + who) & 0x0Fu) != stage) {
        who++;
    }
    if (who == 3u) {
        who = 0xFFu;
    }
    g->y = who;
    set_a8(g, who);
    g->n = (who & 0x80u) != 0u;
}
