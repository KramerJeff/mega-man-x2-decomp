#include "helpers.h"

#define STAG_SLOT 0x33u
#define STAG_TIMER 0x34u
#define ANTLER_ANIM 0x35u
#define HIT_FLASH 0x35u
#define STAG_PALETTE 0x36u
#define STAG_OWNER 0x37u
#define WALL_SPEED 0x37u
#define DASH_COOLDOWN 0x39u
#define PLAYER_TOUCHED 0x3Au
#define CARRY_HOLD 0x3Bu
#define SLAM_STEP 0x3Cu
#define DEFEAT_STEP 0x3Du
#define AFTER_BUBBLE 0x3Eu

#define HIDE_ANTLERS (WRAM_BOSS_VARS + 64u)
#define LOW_HEALTH (WRAM_BOSS_VARS + 65u)
#define ANTLERS_STATE (WRAM_BOSS_VARS + 66u)
#define FLAMES_ALIVE (WRAM_BOSS_VARS + 67u)
#define LOADING_FLAG 0x0040u
#define FACING_LEFT_BIT 0x40u

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static bool facing_bit(const Game *g) {
    return (obj8(g, OBJ_ATTR) & FACING_LEFT_BIT) != 0u;
}

static void clear_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~FACING_LEFT_BIT));
}

static void set_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | FACING_LEFT_BIT));
}

static void flip_facing(Game *g) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ FACING_LEFT_BIT);
}

static bool left_of_player(Game *g) {
    return ((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) != 0u;
}

static void face_from_player(Game *g) {
    clear_facing(g);
    if (left_of_player(g)) {
        set_facing(g);
    }
}

static void limit_fall(Game *g, uint16_t limit) {
    if (!((uint16_t)(limit - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, limit);
    }
}

static void set_step_and_anim(Game *g, uint8_t step, uint8_t animation) {
    set_obj8(g, OBJ_STEP, step);
    start_anim(g, animation);
}

static void end_attack(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void leave_stage(Game *g) {
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_WEAPON_ENERGY + 14u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
    } else {
        play_boss_music(g);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x08u));
    }
    remove_object(g);
}

static void shake_floor(Game *g) {
    g->x = 2u;
    g->y = 1u;
    set_a8(g, 0x20u);
    start_shake_y_with(g);
}

static void fill_shot(Game *g, uint16_t slot, uint8_t kind) {
    set_ram8(g, slot + OBJ_TYPE, 0x1Au);
    set_ram8(g, slot + OBJ_PARAM, kind);
}

static void launch_shot_at_object(Game *g, uint16_t slot, uint8_t kind) {
    add_ram8(g, slot + OBJ_ACTIVE, -1);
    fill_shot(g, slot, kind);
    set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram16(g, slot + STAG_OWNER, g->dp);
    set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
    play_sound_here(g, 0x73u);
}

ROUTINE(update_flame_stag) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    switch (g->x) {
    case 0u: flame_stag_body(g); break;
    case 2u: stag_antlers(g); break;
    case 4u: stag_flame_trail(g); break;
    default: break;
    }
}

ROUTINE(flame_stag_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_intro(g); break;
    case 2u: stag_fight(g); break;
    case 4u: stag_defeated(g); break;
    default: break;
    }
}

ROUTINE(stag_intro) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: stag_lock_room(g); break;
    case 2u: stag_start(g); break;
    case 4u: stag_entrance(g); break;
    default: break;
    }
}

ROUTINE(stag_lock_room) {
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) != 4u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
        return;
    }
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 14u) & 0x40u)) {
        leave_stage(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_a8(g, 0x59u);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_SECTION_DATA, 5u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(stag_start) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, STAG_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, HIT_FLASH, 0u);
    set_obj8(g, AFTER_BUBBLE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, DASH_COOLDOWN, 0u);
    set_ram8(g, HIDE_ANTLERS, 0u);
    set_ram8(g, LOW_HEALTH, 0u);
    set_ram8(g, ANTLERS_STATE, 0u);
    set_ram8(g, FLAMES_ALIVE, 0u);
    if (ram8(g, WRAM_STAGE) != 4u) {
        set_ram8(g, LOW_HEALTH, 4u);
    }
    set_obj16(g, OBJ_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) & 0x1F00u) + 0xD0u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) & 0x1F00u));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_START_HITBOX);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    find_enemy_slot(g);
    uint16_t antlers = g->x;
    add_ram8(g, antlers + OBJ_ACTIVE, 1);
    set_ram8(g, antlers + OBJ_TYPE, 0x38u);
    set_ram8(g, antlers + OBJ_PARAM, 2u);
    set_ram16(g, antlers + STAG_SLOT, g->dp);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    stag_entrance(g);
}

ROUTINE(stag_entrance) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: stag_enter_start(g); break;
    case 0x2u: stag_enter_leap(g); break;
    case 0x4u: stag_enter_wall_kick(g); break;
    case 0x6u: stag_enter_land(g); break;
    case 0x8u: stag_enter_pose(g); break;
    case 0xAu: stag_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(stag_enter_start) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 0x80u));
    set_obj16(g, OBJ_X_SPEED, 0x0700u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_facing(g);
    set_step_and_anim(g, 2u, 0x0Cu);
}

ROUTINE(stag_enter_leap) {
    move_fall(g);
    collide_terrain(g);
    limit_fall(g, 0xFA00u);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_step_and_anim(g, 6u, 0x10u);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_step_and_anim(g, 4u, 0x0Du);
    }
    step_anim(g);
}

ROUTINE(stag_enter_wall_kick) {
    if (animation_done(g)) {
        set_step_and_anim(g, 2u, 0x0Cu);
        flip_facing(g);
        set_obj16(g, OBJ_X_SPEED, 0xFB80u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_enter_land) {
    if (animation_done(g)) {
        set_step_and_anim(g, 8u, 6u);
    }
    step_anim(g);
}

ROUTINE(stag_enter_pose) {
    if (animation_done(g)) {
        set_step_and_anim(g, 0x0Au, 7u);
        set_obj8(g, STAG_TIMER, 0x3Cu);
    }
    step_anim(g);
}

ROUTINE(stag_fill_health) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) == 0u) {
        set_obj8(g, STAG_TIMER, 2u);
        uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
        if (health != 0x20u) {
            set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
            play_sound_here(g, 0x15u);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        end_attack(g, 4u);
        set_obj8(g, DEFEAT_STEP, 0u);
        player_leave_door(g);
        start_anim(g, 0u);
        set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
        if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
            set_a8(g, 0x1Au);
            sound_play_song_long(g);
        }
    }
    step_anim(g);
}

ROUTINE(stag_fight) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, STAG_PALETTE)));
    end_if_player_dead(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: stag_choose_attack(g); break;
    case 0x2u: stag_bubble_hit(g); break;
    case 0x4u: stag_wall_jump(g); break;
    case 0x6u: stag_flame_dash(g); break;
    case 0x8u: stag_wall_climb(g); break;
    case 0xAu: stag_throw_flames(g); break;
    case 0xCu: stag_grab_dash(g); break;
    default: break;
    }
    if (obj8(g, DASH_COOLDOWN) != 0u) {
        add_obj8(g, DASH_COOLDOWN, -1);
    }
    if (ram8(g, HIDE_ANTLERS) != 0u) {
        add_ram8(g, HIDE_ANTLERS, -1);
    }
    g->x = obj8(g, HIT_FLASH);
    set_obj8(g, OBJ_WEAKNESS, g->x == 0u ? 0x0Eu : 5u);
    set_obj8(g, PLAYER_TOUCHED, 0u);
    hurt_player_on_touch(g);
    if (!g->z) {
        add_obj8(g, PLAYER_TOUCHED, 1);
    }
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    take_shot_hits(g);
    if (!g->z) {
        play_sound_here(g, 0x21u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            clear_facing(g);
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
            set_obj8(g, OBJ_STATE, 4u);
            end_attack(g, 0u);
            set_ram8(g, ANTLERS_STATE, 4u);
            set_ram8(g, WRAM_BOSS_BEATEN, 1u);
            player_release_grab(g);
            player_enter_door(g);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, HIT_FLASH, 0x3Cu);
        uint8_t shot = ram8(g, WRAM_HIT_SHOT_TYPE);
        if (shot == 8u || shot == 0x11u) {
            clear_facing(g);
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
            end_attack(g, 2u);
        }
    }
    stag_hurt_flash(g);
    draw_on_screen(g);
}

ROUTINE(stag_choose_attack) {
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    if ((uint8_t)(health - 0x10u) & 0x80u) {
        set_ram8(g, LOW_HEALTH, health);
    }
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_ram8(g, 0x0000u, 0u);
    uint16_t height = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, 0x09E0u) - 0x38u);
    if (!(height & 0x8000u)) {
        set_ram8(g, 0x0000u, 0x10u);
    } else if (ram8(g, LOW_HEALTH) != 0u) {
        set_ram8(g, 0x0000u, 0x20u);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_ram8(g, 0x0000u, 0x30u);
    }
    if (ram8(g, HIDE_ANTLERS) != 0u) {
        set_ram8(g, 0x0000u, 0x40u);
    }
    g->x = (uint8_t)((random8(g) & 0x0Fu) + ram8(g, 0x0000u));
    end_attack(g, rom8(g, STAG_CHOOSE_ATTACK_SUB_STATE + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_CHOOSE_ATTACK_HITBOX);
    start_anim(g, 0u);
}

ROUTINE(stag_bubble_hit) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: stag_bubble_hit_start(g); break;
    case 2u: stag_bubble_hit_fall(g); break;
    case 4u: stag_bubble_hit_end(g); break;
    default: break;
    }
}

static void knock_back(Game *g) {
    face_from_player(g);
    set_obj16(g, OBJ_X_SPEED, facing_bit(g) ? 0xFF00u : 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0221u);
    start_anim(g, 0x14u);
}

ROUTINE(stag_bubble_hit_start) {
    player_release_grab(g);
    set_ram8(g, ANTLERS_STATE, 1u);
    add_obj8(g, AFTER_BUBBLE, 1);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, DASH_COOLDOWN, 0x40u);
    knock_back(g);
    set_ram8(g, HIDE_ANTLERS, 0x3Cu);
    stag_bubble_hit_fall(g);
}

ROUTINE(stag_bubble_hit_fall) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    move_fall(g);
    limit_fall(g, 0xF800u);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_step_and_anim(g, 4u, 0u);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_bubble_hit_end) {
    if (animation_done(g)) {
        end_attack(g, 0x0Au);
        set_obj8(g, DASH_COOLDOWN, 0u);
        set_obj8(g, HIT_FLASH, 0x3Cu);
        set_ram8(g, ANTLERS_STATE, 0u);
        set_ram8(g, HIDE_ANTLERS, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_defeated) {
    g->x = obj8(g, DEFEAT_STEP);
    switch (g->x) {
    case 0u: stag_defeat_start(g); break;
    case 2u: stag_defeat_fall(g); break;
    default: break;
    }
}

ROUTINE(stag_defeat_start) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, STAG_PALETTE)));
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    set_obj8(g, STAG_SLOT, 0u);
    set_obj8(g, DEFEAT_STEP, 2u);
    knock_back(g);
    stag_defeat_fall(g);
}

ROUTINE(stag_defeat_fall) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        move_fall(g);
        collide_terrain(g);
        limit_fall(g, 0xF800u);
        if (!((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) | ram8(g, WRAM_PLAYER_CONTACT)) & 4u)
            || !(obj8(g, OBJ_TERRAIN_TOUCH) & 4u)) {
            draw_on_screen(g);
            return;
        }
        if (obj8(g, STAG_SLOT) & 0x80u) {
            leave_stage(g);
            return;
        }
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    step_anim(g);
    boss_explode(g);
}

ROUTINE(stag_wall_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: stag_wall_jump_start(g); break;
    case 0x2u: stag_wall_jump_crouch(g); break;
    case 0x4u: stag_wall_jump_leap(g); break;
    case 0x6u: stag_wall_jump_kick(g); break;
    case 0x8u: stag_drop(g); break;
    case 0xAu: stag_drop_wall_kick(g); break;
    case 0xCu: stag_drop_land(g); break;
    default: break;
    }
}

static void aim_at_wall(Game *g) {
    set_step_and_anim(g, 2u, 0x0Bu);
    clear_facing(g);
    g->x = 0xF900u;
    if (left_of_player(g)) {
        g->x = 0x0700u;
        set_facing(g);
    }
    set_obj16(g, OBJ_X_SPEED, g->x);
    set_obj16(g, WALL_SPEED, g->x);
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
}

ROUTINE(stag_wall_jump_start) {
    aim_at_wall(g);
    if (obj16(g, AFTER_BUBBLE) != 0u) {
        uint16_t speed = (uint16_t)(0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_X_SPEED, speed);
        set_obj16(g, WALL_SPEED, speed);
        flip_facing(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, AFTER_BUBBLE, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    stag_wall_jump_crouch(g);
}

static void crouch(Game *g) {
    if (animation_done(g)) {
        set_step_and_anim(g, 4u, 0x0Cu);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_START_HITBOX);
    }
    step_anim(g);
}

ROUTINE(stag_wall_jump_crouch) {
    crouch(g);
}

ROUTINE(stag_wall_jump_leap) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_step_and_anim(g, 6u, 0x0Du);
        uint16_t above = (uint16_t)(obj16(g, OBJ_Y) - 0x40u - ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
        bool drop = (above & 0x8000u) != 0u;
        if (!drop) {
            uint16_t below = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y) - 0x80u);
            drop = !(below & 0x8000u);
        }
        if (drop) {
            set_step_and_anim(g, 0x0Au, 0x0Du);
        }
    }
    step_anim(g);
}

static void kick_off_wall(Game *g, uint8_t step, uint16_t rise) {
    set_step_and_anim(g, step, 0x0Cu);
    flip_facing(g);
    uint16_t speed = (uint16_t)(0u - obj16(g, WALL_SPEED));
    set_obj16(g, WALL_SPEED, speed);
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, rise);
}

ROUTINE(stag_wall_jump_kick) {
    if (animation_done(g)) {
        kick_off_wall(g, 4u, 0x0600u);
    }
    step_anim(g);
}

ROUTINE(stag_drop) {
    move_fall(g);
    collide_terrain(g);
    limit_fall(g, 0xFA00u);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_step_and_anim(g, 0x0Cu, 0x10u);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_step_and_anim(g, 0x0Au, 0x0Du);
    }
    step_anim(g);
}

ROUTINE(stag_drop_wall_kick) {
    if (animation_done(g)) {
        kick_off_wall(g, 8u, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_drop_land) {
    if (animation_done(g)) {
        end_attack(g, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_flame_dash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: stag_flame_dash_start(g); break;
    case 2u: stag_flame_dash_charge(g); break;
    case 4u: stag_flame_dash_run(g); break;
    default: break;
    }
}

static bool start_charge(Game *g, uint8_t kind, uint8_t wait) {
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return false;
    }
    uint16_t slot = g->x;
    add_ram8(g, slot + OBJ_ACTIVE, -1);
    fill_shot(g, slot, kind);
    set_ram16(g, slot + STAG_OWNER, g->dp);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_step_and_anim(g, 2u, 2u);
    set_obj8(g, STAG_TIMER, wait);
    return true;
}

ROUTINE(stag_flame_dash_start) {
    if (start_charge(g, 0u, 0x14u)) {
        stag_flame_dash_charge(g);
    }
}

static void dash_at_player(Game *g, uint16_t leftward, uint16_t rightward) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_FLAME_DASH_CHARGE_HITBOX);
    clear_facing(g);
    g->x = leftward;
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u)) {
        set_facing(g);
        g->x = rightward;
    }
    set_obj16(g, OBJ_X_SPEED, g->x);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(stag_flame_dash_charge) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) == 0u) {
        set_step_and_anim(g, 4u, 4u);
        play_sound_here(g, 0x74u);
        g->x = random8(g) & 3u;
        set_obj8(g, STAG_TIMER, rom8(g, STAG_FLAME_DASH_CHARGE_DATA + g->x));
        dash_at_player(g, 0xFC00u, 0x0400u);
    }
    step_anim(g);
}

static void drop_flames(Game *g) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    set_ram8(g, 0x0000u, 4u);
    set_ram16(g, 0x0002u, facing_bit(g) ? 0xFFEAu : 0x0016u);
    set_ram16(g, 0x0004u, 0x0009u);
    spawn_stag_flame_trail(g);
}

ROUTINE(stag_flame_dash_run) {
    drop_flames(g);
    add_obj8(g, STAG_TIMER, -1);
    bool stop = obj8(g, STAG_TIMER) == 0u;
    if (!stop) {
        move_object(g);
        collide_terrain(g);
        stop = (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u;
    }
    if (stop) {
        set_obj8(g, DASH_COOLDOWN, 0x40u);
        end_attack(g, 4u);
    }
    step_anim(g);
}

ROUTINE(stag_wall_climb) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: stag_wall_climb_start(g); break;
    case 0x2u: stag_wall_climb_crouch(g); break;
    case 0x4u: stag_wall_climb_leap(g); break;
    case 0x6u: stag_wall_climb_rise(g); break;
    case 0x8u: stag_drop(g); break;
    case 0xAu: stag_drop_wall_kick(g); break;
    case 0xCu: stag_drop_land(g); break;
    default: break;
    }
}

ROUTINE(stag_wall_climb_start) {
    aim_at_wall(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    stag_wall_climb_crouch(g);
}

ROUTINE(stag_wall_climb_crouch) {
    crouch(g);
}

ROUTINE(stag_wall_climb_leap) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_step_and_anim(g, 6u, 0x0Eu);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0700u);
        set_obj8(g, STAG_TIMER, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_wall_climb_rise) {
    if (animation_done(g)) {
        if (obj8(g, STAG_TIMER) == 0u) {
            add_obj8(g, STAG_TIMER, 1);
            start_anim(g, 0x0Fu);
            find_enemy_shot_slot(g);
            if (!g->z) {
                step_anim(g);
                return;
            }
            uint16_t slot = g->x;
            add_ram8(g, slot + OBJ_ACTIVE, 1);
            fill_shot(g, slot, 2u);
            set_ram16(g, slot + STAG_OWNER, g->dp);
            g->x &= 0xFFu;
            g->y &= 0xFFu;
        }
        move_object(g);
        uint16_t above = (uint16_t)(obj16(g, OBJ_Y) + 0x60u - ram16(g, WRAM_PLAYER_Y));
        if (above & 0x8000u) {
            set_step_and_anim(g, 0x0Au, 0x0Du);
            play_sound_here(g, 0x74u);
        }
    }
    step_anim(g);
}

ROUTINE(stag_throw_flames) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: stag_throw_first_flame(g); break;
    case 2u: stag_throw_first_wait(g); break;
    case 4u: stag_throw_second_flame(g); break;
    case 6u: stag_throw_second_wait(g); break;
    case 8u: stag_throw_flames_end(g); break;
    default: break;
    }
}

ROUTINE(stag_throw_first_flame) {
    set_a8(g, ram8(g, FLAMES_ALIVE));
    if (ram8(g, FLAMES_ALIVE) != 0u) {
        return;
    }
    set_step_and_anim(g, 2u, 6u);
    face_from_player(g);
    find_enemy_shot_slot(g);
    if (g->z) {
        launch_shot_at_object(g, g->x, 4u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    stag_throw_first_wait(g);
}

ROUTINE(stag_throw_first_wait) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, STAG_TIMER, 0x1Eu);
        set_obj8(g, HIT_FLASH, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_throw_second_flame) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) != 0u) {
        return;
    }
    set_a8(g, ram8(g, FLAMES_ALIVE));
    if (ram8(g, FLAMES_ALIVE) != 0u) {
        add_obj8(g, STAG_TIMER, 1);
        return;
    }
    set_step_and_anim(g, 6u, 7u);
    find_enemy_shot_slot(g);
    if (g->z) {
        launch_shot_at_object(g, g->x, 6u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
}

ROUTINE(stag_throw_second_wait) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, STAG_TIMER, 0x28u);
    }
    step_anim(g);
}

ROUTINE(stag_throw_flames_end) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) == 0u) {
        end_attack(g, 0u);
    }
}

ROUTINE(stag_grab_dash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: stag_grab_dash_start(g); break;
    case 0x02u: stag_grab_dash_charge(g); break;
    case 0x04u: stag_grab_dash_run(g); break;
    case 0x06u: stag_grab_catch(g); break;
    case 0x08u: stag_grab_leap(g); break;
    case 0x0Au: stag_grab_rise(g); break;
    case 0x0Cu: stag_grab_turn_over(g); break;
    case 0x0Eu: stag_grab_slam(g); break;
    case 0x10u: stag_grab_slam_wait(g); break;
    case 0x12u: stag_grab_hop_off(g); break;
    case 0x14u: stag_grab_land(g); break;
    default: break;
    }
}

ROUTINE(stag_grab_dash_start) {
    set_obj8(g, CARRY_HOLD, 0x31u);
    set_obj8(g, SLAM_STEP, 0u);
    if (start_charge(g, 8u, 0x28u)) {
        stag_grab_dash_charge(g);
    }
}

ROUTINE(stag_grab_dash_charge) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) == 0u) {
        set_step_and_anim(g, 4u, 4u);
        dash_at_player(g, 0xFBC0u, 0x0440u);
        play_sound_here(g, 0x74u);
    }
    step_anim(g);
}

ROUTINE(stag_grab_dash_run) {
    drop_flames(g);
    move_object(g);
    if (obj8(g, PLAYER_TOUCHED) != 0u) {
        is_facing_player(g);
        if (g->c) {
            set_step_and_anim(g, 6u, 7u);
            set_obj8(g, OBJ_DAMAGE, 0xFFu);
            step_anim(g);
            return;
        }
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        end_attack(g, 4u);
        return;
    }
    step_anim(g);
}

ROUTINE(stag_grab_catch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, STAG_TIMER, 0x0Fu);
        player_freeze_hurt(g);
    }
    step_anim(g);
}

ROUTINE(stag_grab_leap) {
    add_obj8(g, STAG_TIMER, -1);
    if (obj8(g, STAG_TIMER) & 0x80u) {
        set_step_and_anim(g, 0x0Au, 0x0Fu);
        set_obj16(g, OBJ_Y_SPEED, 0x0C80u);
        set_obj16(g, OBJ_X_SPEED, facing_bit(g) ? 0x0090u : 0xFF70u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_GRAB_LEAP_HITBOX);
        play_sound_here(g, 0x75u);
    }
    stag_carry_player(g);
    step_anim(g);
}

ROUTINE(stag_grab_rise) {
    move_object(g);
    collide_terrain(g);
    if ((uint16_t)(obj16(g, OBJ_Y) - 0x18u - ram16(g, WRAM_CAMERA_TARGET_MIN_Y)) & 0x8000u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_Y_ACCEL, 0x68u);
        set_step_and_anim(g, 0x0Cu, 0x11u);
    }
    stag_carry_player(g);
    step_anim(g);
}

ROUTINE(stag_grab_turn_over) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 0x0Eu);
    }
    stag_carry_player(g);
    step_anim(g);
}

static void hit_ceiling(Game *g) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0x28u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    shake_floor(g);
    set_obj8(g, SLAM_STEP, 0xFFu);
    player_release_grab(g);
    set_ram8(g, WRAM_PLAYER_DAMAGE, 5u);
    damage_player_knockback(g);
    play_sound_here(g, 0x22u);
}

ROUTINE(stag_grab_slam) {
    move_fall(g);
    uint8_t slam = obj8(g, SLAM_STEP);
    if (slam != 0u && !(slam & 0x80u)) {
        hit_ceiling(g);
    }
    limit_fall(g, 0xF400u);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_step_and_anim(g, 0x10u, 0x12u);
        shake_floor(g);
    }
    stag_carry_player(g);
    stag_grab_in_fall(g);
    step_anim(g);
}

ROUTINE(stag_grab_slam_wait) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj16(g, OBJ_Y_SPEED, 0x0300u);
        set_obj16(g, OBJ_X_SPEED, facing_bit(g) ? 0xFE00u : 0x0200u);
        start_anim(g, 0x16u);
        set_obj8(g, OBJ_STEP, 0x12u);
    }
    step_anim(g);
}

ROUTINE(stag_grab_hop_off) {
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) || (obj16(g, OBJ_Y_SPEED) & 0x8000u)) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        start_anim(g, 0x10u);
        set_obj8(g, OBJ_STEP, 0x14u);
    }
    step_anim(g);
}

ROUTINE(stag_grab_land) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        end_attack(g, 0u);
    }
    step_anim(g);
}

ROUTINE(stag_antlers) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_antlers_start(g); break;
    case 2u: stag_antlers_follow(g); break;
    default: break;
    }
}

static void take_set_art(Game *g, uint32_t number) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + number));
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + number)) + 2u));
}

ROUTINE(stag_antlers_start) {
    set_obj8(g, OBJ_STATE, 2u);
    take_set_art(g, 93u);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_GROUP, 0x5Du);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, ANTLER_ANIM, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)STAG_ANTLERS_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x58u);
    stag_antlers_follow(g);
}

static uint16_t signed_offset(Game *g, uint16_t value) {
    value &= 0x00FFu;
    set_ram16(g, 0x0000u, value);
    if (mem16(g, STAG_ANTLERS_FOLLOW_DATA_4) & 0x8000u) {
        value |= 0xFF00u;
    }
    return value;
}

ROUTINE(stag_antlers_follow) {
    if (ram8(g, LOW_HEALTH) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Cu));
    }
    uint16_t stag = obj16(g, STAG_SLOT);
    uint32_t parent = 0x060000u + stag;
    uint8_t state = mem8(g, parent + OBJ_STATE);
    g->x = stag;
    if (state == 4u || (state != 0u && (mem8(g, parent + OBJ_HEALTH) & 0x7Fu) == 0u)) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        remove_object(g);
        return;
    }
    uint16_t at = (uint16_t)((mem16(g, parent + OBJ_FRAME_FLAGS) & 0x003Fu) * 4u);
    uint16_t offset = mem16(g, STAG_ANTLERS_FOLLOW_DATA + at);
    if (mem16(g, parent + OBJ_GROUP) & 0x4000u) {
        offset = (uint16_t)((offset ^ 0x00FFu) + 1u);
    }
    uint32_t sum = (uint32_t)signed_offset(g, offset) + mem16(g, parent + OBJ_X);
    set_obj16(g, OBJ_X, (uint16_t)sum);
    sum = (uint32_t)signed_offset(g, mem16(g, STAG_ANTLERS_FOLLOW_DATA_2 + at)) + mem16(g, parent + OBJ_Y) + (sum >> 16);
    set_obj16(g, OBJ_Y, (uint16_t)sum);
    uint8_t attr = rom8(g, STAG_ANTLERS_FOLLOW_DATA_3 + at);
    clear_facing(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ((mem8(g, parent + OBJ_ATTR) & 0x40u) ^ attr)));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x7Fu) | (attr & 0x80u)));
    uint8_t animation = rom8(g, STAG_ANTLERS_START_HITBOX + at);
    g->y = at;
    if (animation != obj8(g, ANTLER_ANIM)) {
        set_obj8(g, ANTLER_ANIM, animation);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        start_anim(g, animation);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    step_anim(g);
    if (ram8(g, HIDE_ANTLERS) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(stag_flame_trail) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stag_flame_trail_start(g); break;
    case 2u: stag_flame_trail_burn(g); break;
    default: break;
    }
}

ROUTINE(stag_flame_trail_start) {
    set_obj8(g, OBJ_STATE, 2u);
    add_ram8(g, FLAMES_ALIVE, 1);
    take_set_art(g, 94u);
    if (ram8(g, LOW_HEALTH) != 0u) {
        add_obj8(g, OBJ_ATTR, 2);
    }
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_GROUP, 0x5Eu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)STAG_FLAME_TRAIL_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x59u);
    start_anim(g, 6u);
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x26u);
        set_ram8(g, slot + OBJ_PARAM, 0u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    stag_flame_trail_burn(g);
}

ROUTINE(stag_flame_trail_burn) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)((obj16(g, OBJ_FRAME_FLAGS) & 0x000Fu) + (uint16_t)STAG_FLAME_TRAIL_BURN_DATA));
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (animation_done(g)) {
        add_ram8(g, FLAMES_ALIVE, -1);
        remove_object(g);
        return;
    }
    hurt_player_on_touch(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(stag_hurt_flash) {
    if (obj8(g, HIT_FLASH) == 0u) {
        return;
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    add_obj8(g, HIT_FLASH, -1);
}

ROUTINE(spawn_effect_1c_at) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x1Cu);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram8(g, slot + OBJ_SUB_STATE, 0u);
        uint32_t sum = (uint32_t)obj16(g, OBJ_X) + ram16(g, 0x0002u);
        set_ram16(g, slot + OBJ_X, (uint16_t)sum);
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u)));
        set_ram8(g, slot + OBJ_STEP, ram8(g, 0x0006u));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_stag_flame_trail) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x38u);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram8(g, slot + OBJ_SUB_STATE, 0u);
        set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0002u)));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(stag_carry_player) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    uint8_t hold = obj8(g, CARRY_HOLD);
    if (hold & 0x80u) {
        return;
    }
    add_obj8(g, CARRY_HOLD, -1);
    if (hold != 0u) {
        set_ram16(g, WRAM_PLAYER_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 7u));
        return;
    }
    player_release_grab(g);
}

ROUTINE(stag_grab_in_fall) {
    uint8_t slam = obj8(g, SLAM_STEP);
    if (slam & 0x80u) {
        return;
    }
    if (slam == 0u) {
        if (obj8(g, PLAYER_TOUCHED) == 0u) {
            return;
        }
        add_obj8(g, SLAM_STEP, 1);
        player_freeze_hurt(g);
    }
    set_ram16(g, WRAM_PLAYER_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x2Cu));
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)((facing_bit(g) ? 0xFFFAu : 0x0006u) + obj16(g, OBJ_X)));
}

ROUTINE(queue_two_big_sprites) {
    static const uint8_t fields[] = {0x34u, 0x36u, 0x38u, 0x3Au, 0x3Bu};
    for (uint32_t i = 0u; i < 5u; i++) {
        set_ram8(g, 0x1E29u + i, obj8(g, fields[i]));
        set_ram8(g, 0x1E31u + i, obj8(g, fields[i]));
    }
    set_ram8(g, 0x1E2Eu, 0x10u);
    set_ram8(g, 0x1E36u, 0x10u);
    set_ram8(g, 0x1E28u, 0x10u);
    set_ram8(g, 0x1E2Fu, rom8(g, QUEUE_TWO_BIG_SPRITES_DATA_2));
    set_ram8(g, 0x1E30u, 0x0Cu);
    set_ram8(g, 0x1E37u, rom8(g, QUEUE_TWO_BIG_SPRITES_DATA));
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM + 1u, 0x10u);
    add_ram8(g, 0x1F69u, 0x10);
    set_a8(g, ram8(g, 0x1F69u));
}

ROUTINE(scroll_big_sprite_to_object) {
    uint16_t across = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x80u - obj16(g, OBJ_X) + 0xE0u);
    g->a = across;
    if (across < 0x01C0u) {
        uint16_t down = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x80u - obj16(g, OBJ_Y) + 0xE0u);
        g->a = down;
        if (down < 0x01C0u) {
            set_ram16(g, 0x0992u, (uint16_t)(ram16(g, WRAM_CAMERA_X) - obj16(g, OBJ_X) + 0x30u));
            g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y) + 0x30u);
            set_ram16(g, 0x0994u, g->a);
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
