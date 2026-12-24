#include "helpers.h"

#define SHIFT_TIMER 0x33u
#define GUNS_SEEN 0x34u
#define TANK_POINTER 0x34u
#define DRIVE_TIME 0x35u
#define GUN_NUMBER 0x36u
#define LOADING_FLAG 0x0040u
#define BACK_LAYER_SPARE 0x1EAAu
#define TANK_PLACE WRAM_BOSS_VARS + 64u
#define TANK_PHASE WRAM_BOSS_VARS + 68u
#define TANK_FIRING_GUN WRAM_BOSS_VARS + 69u
#define TANK_HALT_STEP WRAM_BOSS_VARS + 70u
#define TANK_GUN_BROKE WRAM_BOSS_VARS + 71u
#define TANK_GUNS_BROKEN WRAM_BOSS_VARS + 72u
#define TANK_FINISHED WRAM_BOSS_VARS + 76u
#define DEBRIS_SPREAD 0x0000u

static void publish_place(Game *g) {
    set_ram16(g, TANK_PLACE, obj16(g, OBJ_X));
    set_ram16(g, TANK_PLACE + 2u, obj16(g, OBJ_Y));
}

static void block_player(Game *g) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HUNTER_TANK_FIGHT_HITBOX_2);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
}

static void shake(Game *g) {
    set_a8(g, 0x80u);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
}

static void open_blocks(Game *g, uint8_t set) {
    set_a8(g, set);
    change_blocks(g);
}

static void debris(Game *g, uint8_t kind) {
    g->y = kind;
    spawn_debris_tinted(g);
}

static uint16_t add_parent(Game *g, uint32_t offset) {
    return ram16(g, (uint16_t)(obj16(g, TANK_POINTER) + offset));
}

static void claim_enemy(Game *g, uint8_t type, uint8_t param) {
    find_enemy_slot(g);
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, type);
    set_ram8(g, g->x + OBJ_PARAM, param);
}

static void explode_step(Game *g, uint16_t rise) {
    spawn_explosion(g);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x10u));
    spawn_explosion(g);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - rise));
}

static void lose_gun(Game *g) {
    add_ram8(g, WRAM_SCENE_VARS, -1);
    remove_object(g);
}

ROUTINE(update_hunter_tank) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: hunter_tank_body(g); break;
    case 2u: hunter_tank_gun(g); break;
    case 4u: hunter_tank_near_part(g); break;
    case 6u: hunter_tank_far_part(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_tank_enter(g); break;
    case 2u: hunter_tank_fight(g); break;
    case 4u: hunter_tank_wreck(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: hunter_tank_load(g); break;
    case 2u: hunter_tank_spawn_parts(g); break;
    case 4u: hunter_tank_wait_camera(g); break;
    case 6u: hunter_tank_move_in(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_load) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x61u);
    sound_upload_long(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x26u);
        sound_play_song_long(g);
    }
    set_ram8(g, WRAM_SECTION_DATA, 1u);
    start_load_section_sprites_long(g);
}

ROUTINE(hunter_tank_spawn_parts) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~0x02u));
    set_ram8(g, WRAM_SUB_LAYERS, (uint8_t)(ram8(g, WRAM_SUB_LAYERS) & ~0x02u));
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, BACK_LAYER_SPARE, 0x0Au);
    set_ram8(g, TANK_PHASE, 0u);
    set_ram8(g, TANK_GUN_BROKE, 0u);
    for (uint32_t gun = 0u; gun < 4u; gun++) {
        set_ram8(g, TANK_GUNS_BROKEN + gun, 0u);
    }
    set_ram8(g, TANK_FINISHED, 0u);
    set_ram8(g, TANK_FIRING_GUN, 0xFFu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HUNTER_TANK_SPAWN_PARTS_HITBOX);
    set_obj16(g, OBJ_LAYER, 0x0280u);
    set_obj16(g, OBJ_ANIM_STEP, 0x0480u);
    set_obj16(g, OBJ_X, 0x0BE0u);
    set_ram16(g, TANK_PLACE, 0x0BE0u);
    set_obj16(g, OBJ_Y, 0x0160u);
    set_ram16(g, TANK_PLACE + 2u, 0x0160u);
    set_ram16(g, WRAM_SCENE_VARS, 4u);
    set_obj16(g, GUNS_SEEN, 4u);
    set_obj16(g, OBJ_X_SPEED, 0xFF80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    for (uint16_t at = 0u; at != 8u; at = (uint16_t)(at + 2u)) {
        find_item_slot(g);
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x17u);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)at);
        set_ram16(g, g->x + OBJ_X, rom16(g, HUNTER_TANK_SPAWN_PARTS_X + at));
        set_ram16(g, g->x + OBJ_Y, 0x0180u);
    }
    for (uint16_t at = 0u; at != 8u; at = (uint16_t)(at + 2u)) {
        claim_enemy(g, 0x61u, 2u);
        set_ram8(g, g->x + GUN_NUMBER, (uint8_t)at);
        set_ram16(g, g->x + TANK_POINTER, g->dp);
    }
    claim_enemy(g, 0x61u, 4u);
    set_ram16(g, g->x + TANK_POINTER, g->dp);
    claim_enemy(g, 0x61u, 6u);
    set_ram16(g, g->x + TANK_POINTER, g->dp);
    claim_enemy(g, 0x63u, 0u);
    set_obj16(g, DRIVE_TIME, 0x00F0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0A00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0A80u);
    g->x &= 0xFFu;
    g->y = 8u;
    set_obj8(g, OBJ_SUB_STATE, 4u);
    hunter_tank_wait_camera(g);
}

ROUTINE(hunter_tank_wait_camera) {
    if (ram16(g, WRAM_CAMERA_X) == 0x0A80u) {
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 0x02u));
        set_ram8(g, WRAM_SUB_LAYERS, (uint8_t)(ram8(g, WRAM_SUB_LAYERS) | 0x02u));
        set_obj8(g, OBJ_SUB_STATE, 6u);
        player_enter_door(g);
    }
    back_layer_follow_object(g);
}

ROUTINE(hunter_tank_move_in) {
    move_object(g);
    back_layer_follow_object(g);
    publish_place(g);
    add_obj16(g, DRIVE_TIME, -1);
    if (obj16(g, DRIVE_TIME) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, TANK_PHASE, 1u);
    }
}

ROUTINE(hunter_tank_fight) {
    if (obj16(g, OBJ_HITBOX) == (uint16_t)HUNTER_TANK_FIGHT_HITBOX) {
        block_player(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HUNTER_TANK_FIGHT_HITBOX);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: hunter_tank_wait_gun_loss(g); break;
    case 2u: hunter_tank_shift(g); break;
    case 4u: hunter_tank_halted(g); break;
    default: break;
    }
    if ((obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u) {
        carry_player(g);
    }
    back_layer_follow_object(g);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    publish_place(g);
    if (ram8(g, TANK_FINISHED) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj16(g, OBJ_Y, 0x0168u);
        set_ram16(g, TANK_PLACE + 2u, 0x0168u);
    }
}

ROUTINE(hunter_tank_wait_gun_loss) {
    if (obj8(g, GUNS_SEEN) == ram8(g, WRAM_SCENE_VARS)) {
        return;
    }
    if (ram8(g, WRAM_SCENE_VARS) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_ram8(g, TANK_PHASE, 3u);
        set_ram8(g, TANK_HALT_STEP, 4u);
        set_obj8(g, SHIFT_TIMER, 0x60u);
        shake(g);
        open_blocks(g, 4u);
        open_blocks(g, 5u);
        open_blocks(g, 6u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HUNTER_TANK_FIGHT_HITBOX);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, SHIFT_TIMER, 0x40u);
    add_obj8(g, GUNS_SEEN, -1);
    shake(g);
}

ROUTINE(hunter_tank_shift) {
    move_object(g);
    add_obj8(g, SHIFT_TIMER, -1);
    if (obj8(g, SHIFT_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(hunter_tank_halted) {
    (void)g;
}

ROUTINE(hunter_tank_wreck) {
    block_player(g);
    back_layer_follow_object(g);
}

ROUTINE(hunter_tank_gun) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_tank_gun_start(g); break;
    case 2u: hunter_tank_gun_run(g); break;
    case 4u: hunter_tank_gun_break(g); break;
    case 6u: hunter_tank_last_gun_wait(g); break;
    case 8u: hunter_tank_last_gun_burn(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_gun_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)(obj8(g, GUN_NUMBER) * 2u + 0xDB63u));
    set_obj8(g, OBJ_SUB_STATE, 0u);
    hunter_tank_gun_run(g);
}

ROUTINE(hunter_tank_gun_run) {
    if (ram8(g, TANK_PHASE) != 0u) {
        set_obj8(g, OBJ_WEAKNESS, 0x1Du);
    }
    uint16_t place = (uint16_t)(obj8(g, GUN_NUMBER) * 2u);
    set_obj16(g, OBJ_X, (uint16_t)(add_parent(g, 5u) + rom16(g, HUNTER_TANK_GUN_RUN_DATA + place)));
    set_obj16(g, OBJ_Y, (uint16_t)(add_parent(g, 8u) + rom16(g, HUNTER_TANK_GUN_RUN_DATA_2 + place)));
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    if ((uint8_t)(ram8(g, TANK_FIRING_GUN) * 2u) != obj8(g, GUN_NUMBER)) {
        return;
    }
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x2Bu);
        set_ram8(g, shot + OBJ_PARAM, obj8(g, GUN_NUMBER));
        set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, shot + OBJ_Y, obj16(g, OBJ_Y));
        g->x = (uint8_t)shot;
        play_sound_here(g, (uint8_t)((obj8(g, GUN_NUMBER) >> 1) + 0x70u));
    }
    set_ram8(g, TANK_FIRING_GUN, 0xFFu);
}

ROUTINE(hunter_tank_gun_break) {
    spawn_explosion(g);
    set_ram8(g, DEBRIS_SPREAD, 2u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    for (int piece = 0; piece < 6; piece++) {
        debris(g, 0x27u);
    }
    open_blocks(g, (uint8_t)(obj8(g, GUN_NUMBER) >> 1));
    set_ram8(g, TANK_GUN_BROKE, 1u);
    g->x = (uint8_t)(obj8(g, GUN_NUMBER) >> 1);
    set_ram8(g, TANK_GUNS_BROKEN + g->x, 1u);
    if (ram8(g, WRAM_SCENE_VARS) == 1u) {
        set_obj8(g, OBJ_STATE, 6u);
        set_obj8(g, SHIFT_TIMER, 0x48u);
        set_obj16(g, OBJ_Y, 0x01A0u);
        set_obj8(g, OBJ_Y_SPEED, 0x1Eu);
        return;
    }
    lose_gun(g);
}

ROUTINE(hunter_tank_last_gun_wait) {
    add_obj8(g, OBJ_Y_SPEED, -1);
    if (obj8(g, OBJ_Y_SPEED) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
    }
}

ROUTINE(hunter_tank_last_gun_burn) {
    uint16_t place = (uint16_t)(obj8(g, GUN_NUMBER) * 2u);
    set_obj16(g, OBJ_X, (uint16_t)(add_parent(g, 5u) + rom16(g, HUNTER_TANK_GUN_RUN_DATA + place)));
    add_obj8(g, SHIFT_TIMER, -1);
    if (obj8(g, SHIFT_TIMER) != 0u) {
        if ((obj8(g, SHIFT_TIMER) & 7u) == 0u) {
            set_ram8(g, DEBRIS_SPREAD, 2u);
            set_obj8(g, OBJ_ATTR, 0x39u);
            debris(g, 0x2Cu);
            debris(g, 0x2Du);
            debris(g, 0x2Eu);
            explode_step(g, 0x10u);
        }
        return;
    }
    set_obj8(g, SHIFT_TIMER, 6u);
    set_obj16(g, OBJ_Y, 0x01A8u);
    for (;;) {
        add_obj8(g, SHIFT_TIMER, -1);
        if (obj8(g, SHIFT_TIMER) == 0u) {
            break;
        }
        explode_step(g, 0x20u);
    }
    lose_gun(g);
}

ROUTINE(hunter_tank_near_part) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_tank_near_part_start(g); break;
    case 2u: hunter_tank_part_follow(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_near_part_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
    start_anim(g, 0x13u);
    hunter_tank_part_follow(g);
}

ROUTINE(hunter_tank_part_follow) {
    set_obj16(g, OBJ_X, (uint16_t)(add_parent(g, 5u) + 6u));
    set_obj16(g, OBJ_Y, (uint16_t)(add_parent(g, 8u) + 0x5Au));
    if (add_parent(g, 1u) == 0x0600u || add_parent(g, 1u) == 0x0202u) {
        step_anim(g);
    }
    if (ram8(g, TANK_FINISHED) == 0u) {
        draw_on_screen(g);
        return;
    }
    set_ram8(g, DEBRIS_SPREAD, 0u);
    debris(g, (uint8_t)(((uint8_t)(obj8(g, OBJ_PARAM) - 4u) >> 1) + 0x32u));
    remove_object(g);
}

ROUTINE(hunter_tank_far_part) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_tank_far_part_start(g); break;
    case 2u: hunter_tank_part_follow(g); break;
    default: break;
    }
}

ROUTINE(hunter_tank_far_part_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 0x14u);
}
