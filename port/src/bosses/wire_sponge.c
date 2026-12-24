#include "helpers.h"

#define TIMER 0x33u
#define HOOK_X 0x35u
#define FLASH_TIMER 0x37u
#define PALETTE 0x38u
#define COUNT 0x39u
#define CLIMB_TURNS 0x3Au
#define DEFEAT_PHASE 0x3Bu
#define CUT_PHASE 0x3Cu
#define LAST_HIT 0x3Du
#define CLIMB_DELAY 0x3Eu
#define LOADING_FLAG 0x0040u
#define MIRROR 0x40u
#define GROUP_MIRROR 0x4000u
#define LINKS (WRAM_BOSS_VARS + 64u)
#define HOOK_STATE (WRAM_BOSS_VARS + 65u)
#define SEEDS (WRAM_BOSS_VARS + 66u)
#define SLICED (WRAM_BOSS_VARS + 67u)
#define CHARGE (WRAM_BOSS_VARS + 68u)
#define CHARGE_TIME (WRAM_BOSS_VARS + 69u)
#define SHOT_TYPE 0x10u
#define EFFECT_TYPE 0x1Fu
#define CHIP_TYPE 0x2Bu
#define PARENT 0x38u
#define LIGHTNING_LINES 0x08DFu

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static void start_over(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static bool animation_ended(Game *g) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

static bool animation_cue(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u;
}

static bool touching(Game *g, uint8_t sides) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & sides);
    return (uint8_t)g->a != 0u;
}

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static uint16_t negate16(uint16_t value) {
    return (uint16_t)(0u - value);
}

static void hitbox(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)table);
}

static void short_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void stop_x(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
}

static void stop_y(Game *g) {
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void or_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, PALETTE)));
}

static void face_hit_side(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~MIRROR) | ram8(g, WRAM_HIT_SIDE)));
}

static void face_player_side(Game *g, bool turned) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    if (turned) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
    }
}

static bool left_of_player(const Game *g) {
    return negative16((uint32_t)obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
}

static uint16_t ahead_of_player(const Game *g) {
    uint16_t distance = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    return mirrored(g) ? negate16(distance) : distance;
}

static void count_link(Game *g, uint16_t link) {
    set_ram8(g, link + OBJ_SPAWN_FLAG, ram8(g, LINKS));
    add_ram8(g, LINKS, 1);
    set_a8(g, ram8(g, LINKS));
}

static void claim(Game *g, uint16_t slot, uint8_t type, uint8_t kind) {
    add_ram8(g, slot + OBJ_ACTIVE, 1);
    set_ram8(g, slot + OBJ_TYPE, type);
    set_ram8(g, slot + OBJ_PARAM, kind);
}

static void give_look(Game *g, uint16_t slot) {
    set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
}

static void place(Game *g, uint16_t slot, uint16_t across, uint16_t down) {
    set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + across));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + down);
    set_ram16(g, slot + OBJ_Y, g->a);
}

static void adopt_link(Game *g, uint16_t link) {
    set_ram16(g, link + OBJ_SUB_STATE, g->dp);
}

ROUTINE(update_wire_sponge) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: wire_sponge_intro(g); break;
    case 2u: wire_sponge_fight(g); break;
    case 4u: wire_sponge_defeated(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_intro) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: wire_sponge_lock_room(g); break;
    case 2u: wire_sponge_start(g); break;
    case 4u: wire_sponge_entrance(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_lock_room) {
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 10u) & 0x40u) != 0u) {
        set_obj8(g, DEFEAT_PHASE, 4u);
        wire_sponge_defeat_end(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_a8(g, 0x58u);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    check_stage_12(g);
    if (!g->z) {
        set_a8(g, 7u);
        set_ram8(g, WRAM_SECTION_DATA, 7u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(wire_sponge_start) {
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, LAST_HIT, 0u);
    set_obj8(g, PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 5u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_WEAKNESS, 9u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_ram8(g, SEEDS, 0u);
    set_ram8(g, SLICED, 0u);
    set_ram8(g, CHARGE, 0u);
    set_ram8(g, CHARGE_TIME, 0u);
    set_ram8(g, CHARGE_TIME + 1u, 0u);
    set_ram8(g, HOOK_STATE, 0u);
    uint16_t across = 0x00D0u;
    g->x = ram8(g, WRAM_STAGE);
    if (g->x == 0x0Cu) {
        across = 0x00C0u;
    }
    set_ram16(g, 0x0000u, across);
    set_obj16(g, OBJ_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) & 0x1F00u) + across));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) & 0x1F00u);
    stop_x(g);
    stop_y(g);
    hitbox(g, WIRE_SPONGE_START_HITBOX);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 0x0Cu);
    set_obj8(g, TIMER, 0x14u);
    wire_sponge_entrance(g);
}

ROUTINE(wire_sponge_entrance) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: wire_sponge_enter_on_chain(g); break;
    case 0x2u: wire_sponge_enter_descend(g); break;
    case 0x4u: wire_sponge_enter_let_go(g); break;
    case 0x6u: wire_sponge_enter_land(g); break;
    case 0x8u: wire_sponge_enter_pause(g); break;
    case 0xAu: wire_sponge_enter_show_off(g); break;
    case 0xCu: wire_sponge_enter_pose(g); break;
    case 0xEu: wire_sponge_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(wire_sponge_enter_on_chain) {
    next_step(g, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t hook = g->x;
        claim(g, hook, SHOT_TYPE, 6u);
        give_look(g, hook);
        place(g, hook, 0x0006u, (uint16_t)-0x20);
        set_ram16(g, hook + PARENT, g->dp);
        set_ram8(g, LINKS, 0u);
    }
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t link = g->x;
        claim(g, link, EFFECT_TYPE, 6u);
        give_look(g, link);
        place(g, link, 0x0007u, (uint16_t)-0x1C);
        adopt_link(g, link);
        count_link(g, link);
        if ((uint8_t)g->a == 0x0Bu) {
            break;
        }
    }
    set_obj8(g, COUNT, 0u);
}

ROUTINE(wire_sponge_enter_descend) {
    add_obj8(g, COUNT, 1);
    if (obj8(g, COUNT) == 6u) {
        set_obj8(g, COUNT, 0u);
        add_ram8(g, LINKS, -1);
    }
    move_object(g);
    collide_terrain(g);
    if (touching(g, 4u) && obj8(g, TIMER) == 0u) {
        set_ram8(g, HOOK_STATE, 1u);
        stop_y(g);
        start_anim(g, 0x0Du);
        next_step(g, 4u);
    }
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) >= 0x80u) {
        add_obj8(g, TIMER, 1);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_enter_let_go) {
    if (animation_cue(g)) {
        next_step(g, 6u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_enter_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 8u);
        start_anim(g, 0u);
        set_obj8(g, TIMER, 0x14u);
    }
}

ROUTINE(wire_sponge_enter_pause) {
    if (ran_out(g, TIMER)) {
        next_step(g, 0x0Au);
        start_anim(g, 5u);
        set_obj8(g, TIMER, 0x3Cu);
    }
}

ROUTINE(wire_sponge_enter_show_off) {
    if (ran_out(g, TIMER)) {
        next_step(g, 0x0Cu);
        start_anim(g, 0x11u);
    }
}

ROUTINE(wire_sponge_enter_pose) {
    if (animation_cue(g)) {
        next_step(g, 0x0Eu);
        set_obj8(g, TIMER, 2u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_fill_health) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        sound(g, 0x15u);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    start_over(g);
    player_leave_door(g);
    start_anim(g, 0u);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
    }
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0010u);
    set_obj16(g, HOOK_X, g->a);
}

static void die(Game *g) {
    face_hit_side(g);
    set_obj8(g, OBJ_STATE, 4u);
    start_over(g);
    set_obj8(g, DEFEAT_PHASE, 0u);
    set_obj8(g, CUT_PHASE, 0u);
    set_a8(g, 1u);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    draw_on_screen(g);
}

ROUTINE(wire_sponge_fight) {
    end_if_player_dead(g);
    or_palette(g);
    if (ram8(g, CHARGE) == 2u) {
        if (ram16(g, CHARGE_TIME) != 0u) {
            add_ram16(g, CHARGE_TIME, -1);
        } else {
            set_ram8(g, CHARGE, 3u);
            set_obj8(g, OBJ_DAMAGE, 5u);
        }
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: wire_sponge_choose_attack(g); break;
    case 0x2u: wire_sponge_jump(g); break;
    case 0x4u: wire_sponge_chain_dash(g); break;
    case 0x6u: wire_sponge_spin_chain(g); break;
    case 0x8u: wire_sponge_climb(g); break;
    case 0xAu: wire_sponge_lightning(g); break;
    case 0xCu: wire_sponge_sliced_hit(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        g->x = obj8(g, FLASH_TIMER);
        set_obj8(g, OBJ_WEAKNESS, g->x != 0u ? 5u : 9u);
    }
    set_ram8(g, SLICED, 0u);
    set_a8(g, 0u);
    take_shot_hits(g);
    if (!g->z) {
        sound(g, 0x21u);
        set_obj8(g, LAST_HIT, ram8(g, WRAM_HIT_SHOT_TYPE));
        if (ram8(g, CHARGE) == 0u && (uint8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Au) >= 0x80u) {
            set_ram8(g, CHARGE, 3u);
        }
        set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
        if ((uint8_t)g->a == 0u) {
            die(g);
            return;
        }
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, ram8(g, WRAM_HIT_SHOT_TYPE));
        if ((uint8_t)g->a == 0x0Bu || (uint8_t)g->a == 0x14u) {
            face_hit_side(g);
            set_ram8(g, SLICED, 1u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
    wire_sponge_hurt_flash(g);
    draw_on_screen(g);
}

ROUTINE(wire_sponge_choose_attack) {
    if (ram8(g, CHARGE) != 0u && ram16(g, CHARGE_TIME) == 0u) {
        set_a8(g, 1u);
        set_ram8(g, CHARGE, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        return;
    }
    for (;;) {
        hitbox(g, WIRE_SPONGE_START_HITBOX);
        set_ram8(g, 0x0000u, 0u);
        uint16_t distance = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        if (negative16(distance)) {
            distance = negate16(distance);
        }
        if (!negative16((uint32_t)distance - 0x0060u)) {
            set_ram8(g, 0x0000u, 0x10u);
        }
        random(g);
        g->x = (uint8_t)((g->a & 0x0Fu) + ram8(g, 0x0000u) + (distance >= 0x0060u ? 1u : 0u));
        set_a8(g, rom8(g, WIRE_SPONGE_CHOOSE_ATTACK_SUB_STATE + g->x));
        set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
        set_obj8(g, OBJ_STEP, 0u);
        if ((uint8_t)g->a == 8u && ram8(g, SEEDS) == 4u) {
            continue;
        }
        set_a8(g, obj8(g, OBJ_SUB_STATE));
        if (obj8(g, OBJ_SUB_STATE) != obj8(g, LAST_HIT)) {
            set_obj8(g, LAST_HIT, (uint8_t)g->a);
            set_obj8(g, LAST_HIT, 0u);
            return;
        }
        set_a8(g, obj8(g, LAST_HIT));
        if (obj8(g, LAST_HIT) != 3u) {
            add_obj8(g, LAST_HIT, 1);
            return;
        }
    }
}

ROUTINE(wire_sponge_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wire_sponge_jump_start(g); break;
    case 2u: wire_sponge_jump_crouch(g); break;
    case 4u: wire_sponge_jump_rise(g); break;
    case 6u: wire_sponge_jump_fall(g); break;
    case 8u: wire_sponge_jump_land(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_jump_start) {
    next_step(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj16(g, OBJ_Y_SPEED, 0x055Eu);
    bool left = left_of_player(g);
    face_player_side(g, left);
    set_obj16(g, OBJ_X_SPEED, left ? 0x0199u : 0xFE67u);
    short_index(g);
    start_anim(g, 1u);
    wire_sponge_jump_crouch(g);
}

ROUTINE(wire_sponge_jump_crouch) {
    if (animation_ended(g)) {
        start_anim(g, 2u);
        next_step(g, 4u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_jump_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    bool stopped = negative16(g->a);
    if (!stopped) {
        collide_terrain(g);
        stopped = touching(g, 8u);
    }
    bool turn = true;
    if (stopped) {
        stop_y(g);
    } else if (touching(g, 3u)) {
        stop_x(g);
    } else {
        turn = false;
    }
    if (turn) {
        start_anim(g, 3u);
        next_step(g, 6u);
    }
    step_anim(g);
}

static void fall_to_floor(Game *g, uint8_t anim_number, uint8_t step) {
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        stop_y(g);
        start_anim(g, anim_number);
        next_step(g, step);
    }
}

static void stop_at_wall(Game *g) {
    if (touching(g, 3u)) {
        stop_x(g);
    }
}

ROUTINE(wire_sponge_jump_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    fall_to_floor(g, 4u, 8u);
    stop_at_wall(g);
    step_anim(g);
}

static void rest_on_end(Game *g) {
    if (animation_ended(g)) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_over(g);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_jump_land) {
    rest_on_end(g);
}

ROUTINE(wire_sponge_chain_dash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: wire_sponge_chain_dash_start(g); break;
    case 0x02u: wire_sponge_chain_dash_crouch(g); break;
    case 0x04u: wire_sponge_chain_dash_rise(g); break;
    case 0x06u: wire_sponge_chain_dash_throw(g); break;
    case 0x08u: wire_sponge_chain_dash_wait_hook(g); break;
    case 0x0Au: wire_sponge_chain_dash_pull(g); break;
    case 0x0Cu: wire_sponge_chain_dash_hit_wall(g); break;
    case 0x0Eu: wire_sponge_chain_dash_bounce(g); break;
    case 0x10u: wire_sponge_chain_dash_drop(g); break;
    case 0x12u: wire_sponge_chain_dash_fall(g); break;
    case 0x14u: wire_sponge_chain_dash_land(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_chain_dash_start) {
    next_step(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_ram8(g, HOOK_STATE, 0u);
    face_player_side(g, left_of_player(g));
    stop_x(g);
    uint16_t reach = mirrored(g) ? 0x00A0u : 0xFF60u;
    uint16_t on_screen = (uint16_t)(reach + obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) - 0x0010u);
    g->a = on_screen;
    if (on_screen < 0x00E0u) {
        short_index(g);
        start_over(g);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        return;
    }
    random(g);
    g->x = (uint16_t)((g->a & 3u) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, WIRE_SPONGE_CHAIN_DASH_START_Y_SPEED + g->x));
    short_index(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 1u);
    if (obj16(g, OBJ_Y_SPEED) != 0u) {
        wire_sponge_chain_dash_crouch(g);
        return;
    }
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 6u);
    next_step(g, 6u);
    wire_sponge_chain_dash_throw(g);
}

ROUTINE(wire_sponge_chain_dash_crouch) {
    if (animation_ended(g)) {
        start_anim(g, 0x0Au);
        next_step(g, 4u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16((uint32_t)g->a - 0x0200u)) {
        next_step(g, 6u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_throw) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        stop_y(g);
    }
    if (!animation_cue(g)) {
        step_anim(g);
        return;
    }
    next_step(g, 8u);
    stop_y(g);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t hook = g->x;
        claim(g, hook, SHOT_TYPE, 0u);
        give_look(g, hook);
        g->a = (uint16_t)((mirrored(g) ? 0x001Eu : 0xFFE2u) + obj16(g, OBJ_X));
        set_ram16(g, hook + OBJ_X, g->a);
        set_ram16(g, hook + PARENT, g->dp);
        set_ram8(g, LINKS, 0u);
        for (;;) {
            find_effect_slot(g);
            if (!g->z) {
                break;
            }
            uint16_t link = g->x;
            claim(g, link, EFFECT_TYPE, 0u);
            give_look(g, link);
            set_ram16(g, link + OBJ_X, (uint16_t)((mirrored(g) ? 0x001Au : 0xFFE6u) + obj16(g, OBJ_X)));
            adopt_link(g, link);
            count_link(g, link);
            if ((uint8_t)g->a == 0x0Bu) {
                break;
            }
        }
    }
    short_index(g);
}

ROUTINE(wire_sponge_chain_dash_wait_hook) {
    set_a8(g, ram8(g, HOOK_STATE));
    if (ram8(g, HOOK_STATE) != 0u) {
        next_step(g, 0x0Au);
        set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0x0200u : 0xFE00u);
        stop_y(g);
        g->x = 8u;
        set_obj8(g, OBJ_X_ACCEL, 8u);
        hitbox(g, WIRE_SPONGE_CHAIN_DASH_WAIT_HOOK_HITBOX);
        start_anim(g, 7u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_pull) {
    if ((obj8(g, OBJ_ATTR) & MIRROR) == 0u) {
        move_brake_both(g);
        if (negative16((uint32_t)obj16(g, OBJ_X_SPEED) - 0xFA00u)) {
            set_obj16(g, OBJ_X_SPEED, 0xFA00u);
        }
    } else {
        move_brake_y_speed_x(g);
        if (!negative16((uint32_t)obj16(g, OBJ_X_SPEED) - 0x0600u)) {
            set_obj16(g, OBJ_X_SPEED, 0x0600u);
        }
    }
    collide_terrain(g);
    if (touching(g, 3u)) {
        next_step(g, 0x0Cu);
    }
    if (!animation_cue(g)) {
        step_anim(g);
    }
}

ROUTINE(wire_sponge_chain_dash_hit_wall) {
    if (animation_ended(g)) {
        next_step(g, 0x0Eu);
        start_anim(g, 8u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_bounce) {
    if (animation_ended(g)) {
        next_step(g, 0x10u);
        start_anim(g, 9u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        hitbox(g, WIRE_SPONGE_START_HITBOX);
        uint16_t speed = obj16(g, OBJ_X_SPEED);
        if (negative16(speed)) {
            speed = negate16(speed);
        }
        if (negative16((uint32_t)speed - 0x0200u)) {
            stop_x(g);
        } else {
            set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
        }
    }
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_drop) {
    if (animation_ended(g)) {
        next_step(g, 0x12u);
        start_anim(g, 3u);
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    fall_to_floor(g, 4u, 0x14u);
    stop_at_wall(g);
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    fall_to_floor(g, 4u, 0x14u);
    stop_at_wall(g);
    step_anim(g);
}

ROUTINE(wire_sponge_chain_dash_land) {
    rest_on_end(g);
}

ROUTINE(wire_sponge_spin_chain) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wire_sponge_spin_chain_start(g); break;
    case 2u: wire_sponge_spin_chain_hold(g); break;
    case 4u: wire_sponge_spin_chain_throw(g); break;
    case 6u: wire_sponge_spin_chain_return(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_spin_chain_start) {
    next_step(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_ram8(g, HOOK_STATE, 0u);
    face_player_side(g, left_of_player(g));
    find_enemy_shot_slot(g);
    if (!g->z) {
        short_index(g);
        start_over(g);
        return;
    }
    uint16_t hook = g->x;
    claim(g, hook, SHOT_TYPE, 2u);
    give_look(g, hook);
    place(g, hook, 0u, 0u);
    set_ram16(g, hook + PARENT, g->dp);
    set_obj16(g, TIMER, 0u);
    short_index(g);
    start_anim(g, 5u);
    wire_sponge_spin_chain_hold(g);
}

ROUTINE(wire_sponge_spin_chain_hold) {
    set_a8(g, ram8(g, HOOK_STATE));
    if (ram8(g, HOOK_STATE) == 0xFFu) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    g->a = ahead_of_player(g);
    if (negative16(g->a)) {
        start_over(g);
        return;
    }
    set_obj16(g, TIMER, (uint16_t)(obj16(g, TIMER) + 1u));
    g->a = obj16(g, TIMER);
    if (!negative16((uint32_t)g->a - 0x0078u)) {
        next_step(g, 4u);
        start_anim(g, 6u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_spin_chain_throw) {
    if (animation_cue(g)) {
        next_step(g, 6u);
        set_ram8(g, LINKS, 0u);
        for (;;) {
            find_effect_slot(g);
            if (!g->z) {
                break;
            }
            uint16_t link = g->x;
            claim(g, link, EFFECT_TYPE, 2u);
            give_look(g, link);
            set_ram16(g, link + OBJ_X, (uint16_t)((mirrored(g) ? 0x001Au : 0xFFE6u) + obj16(g, OBJ_X)));
            adopt_link(g, link);
            count_link(g, link);
            if ((uint8_t)g->a == 0x0Au) {
                break;
            }
        }
        short_index(g);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_spin_chain_return) {
    set_a8(g, ram8(g, HOOK_STATE));
    if (ram8(g, HOOK_STATE) == 2u) {
        start_over(g);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_climb) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: wire_sponge_climb_start(g); break;
    case 0x02u: wire_sponge_climb_throw_chain(g); break;
    case 0x04u: wire_sponge_climb_wait_hook(g); break;
    case 0x06u: wire_sponge_climb_up(g); break;
    case 0x08u: wire_sponge_climb_turn_down(g); break;
    case 0x0Au: wire_sponge_climb_down(g); break;
    case 0x0Cu: wire_sponge_climb_turn_up(g); break;
    case 0x0Eu: wire_sponge_climb_drop_seed(g); break;
    case 0x10u: wire_sponge_climb_let_go(g); break;
    case 0x12u: wire_sponge_climb_fall(g); break;
    case 0x14u: wire_sponge_climb_land(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_climb_start) {
    next_step(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_ram8(g, HOOK_STATE, 0u);
    set_obj8(g, CLIMB_TURNS, 0u);
    set_obj8(g, CLIMB_DELAY, 0x14u);
    set_obj8(g, CUT_PHASE, 0u);
    face_player_side(g, left_of_player(g));
    stop_x(g);
    stop_y(g);
    short_index(g);
    start_anim(g, 0x0Bu);
    wire_sponge_climb_throw_chain(g);
}

ROUTINE(wire_sponge_climb_throw_chain) {
    if (!animation_cue(g)) {
        step_anim(g);
        return;
    }
    next_step(g, 4u);
    find_enemy_shot_slot(g);
    if (!g->z) {
        short_index(g);
        start_over(g);
        return;
    }
    uint16_t hook = g->x;
    claim(g, hook, SHOT_TYPE, 4u);
    give_look(g, hook);
    place(g, hook, mirrored(g) ? 0xFFFAu : 0x0006u, (uint16_t)-0x2A);
    set_ram16(g, hook + PARENT, g->dp);
    set_ram8(g, LINKS, 0u);
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t link = g->x;
        claim(g, link, EFFECT_TYPE, 4u);
        give_look(g, link);
        place(g, link, mirrored(g) ? 0xFFF9u : 0x0007u, (uint16_t)-0x26);
        adopt_link(g, link);
        count_link(g, link);
        if ((uint8_t)g->a == 0x0Bu) {
            break;
        }
    }
    hitbox(g, WIRE_SPONGE_CLIMB_THROW_CHAIN_HITBOX);
    short_index(g);
    start_anim(g, 0x0Cu);
    set_obj8(g, COUNT, 3u);
    set_obj8(g, TIMER, 0u);
    step_anim(g);
}

ROUTINE(wire_sponge_climb_wait_hook) {
    set_a8(g, ram8(g, HOOK_STATE));
    if (ram8(g, HOOK_STATE) != 0u) {
        start_anim(g, 0x0Cu);
        set_obj8(g, COUNT, 3u);
        set_obj8(g, TIMER, 0u);
        set_ram8(g, LINKS, 0u);
        next_step(g, 6u);
    }
    step_anim(g);
}

static void check_or_turn(Game *g) {
    wire_sponge_climb_check_attack(g);
    if (!g->c) {
        wire_sponge_random_climb_turn(g);
    }
}

ROUTINE(wire_sponge_climb_up) {
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    move_object(g);
    collide_terrain(g);
    if (touching(g, 8u)) {
        start_anim(g, 0x0Eu);
        next_step(g, 8u);
    }
    if (obj8(g, COUNT) == 0u) {
        set_obj8(g, COUNT, 3u);
        add_ram8(g, LINKS, 1);
    }
    add_obj8(g, COUNT, -1);
    set_a8(g, obj8(g, CLIMB_DELAY));
    if (obj8(g, CLIMB_DELAY) == 0u) {
        check_or_turn(g);
    } else {
        add_obj8(g, CLIMB_DELAY, -1);
    }
    step_anim(g);
}

static void turn_at_end(Game *g, uint8_t step) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        start_anim(g, 0x0Cu);
        set_obj8(g, TIMER, 0u);
        next_step(g, step);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_climb_turn_down) {
    turn_at_end(g, 0x0Au);
}

ROUTINE(wire_sponge_climb_down) {
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    move_object(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        start_anim(g, 0x0Du);
        next_step(g, 0x0Cu);
    }
    if (obj8(g, COUNT) == 3u) {
        set_obj8(g, COUNT, 0u);
        add_ram8(g, LINKS, -1);
    }
    add_obj8(g, COUNT, 1);
    check_or_turn(g);
    step_anim(g);
}

ROUTINE(wire_sponge_climb_turn_up) {
    turn_at_end(g, 6u);
}

ROUTINE(wire_sponge_climb_drop_seed) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        start_anim(g, 0x0Cu);
        set_a8(g, obj8(g, DEFEAT_PHASE));
        set_obj8(g, OBJ_STEP, obj8(g, DEFEAT_PHASE));
        set_obj8(g, CLIMB_TURNS, 0u);
        add_obj8(g, CUT_PHASE, 1);
        return;
    }
    if (animation_cue(g)) {
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t seed = g->x;
            claim(g, seed, SHOT_TYPE, 8u);
            give_look(g, seed);
            place(g, seed, 0u, (uint16_t)-0x20);
            set_ram16(g, seed + PARENT, g->dp);
            add_ram8(g, SEEDS, 1);
        }
    }
    short_index(g);
    step_anim(g);
}

ROUTINE(wire_sponge_climb_let_go) {
    stop_x(g);
    stop_y(g);
    hitbox(g, WIRE_SPONGE_START_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    next_step(g, 0x12u);
    wire_sponge_climb_fall(g);
}

ROUTINE(wire_sponge_climb_fall) {
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        start_anim(g, 0x0Du);
        next_step(g, 0x14u);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_climb_land) {
    set_a8(g, ram8(g, HOOK_STATE));
    if (ram8(g, HOOK_STATE) == 2u) {
        start_over(g);
    }
    if (!animation_cue(g)) {
        step_anim(g);
    }
}

ROUTINE(wire_sponge_lightning) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: wire_sponge_lightning_start(g); break;
    case 0x2u: wire_sponge_lightning_darken(g); break;
    case 0x4u: wire_sponge_lightning_flash(g); break;
    case 0x6u: wire_sponge_lightning_first(g); break;
    case 0x8u: wire_sponge_lightning_repeat(g); break;
    case 0xAu: wire_sponge_lightning_end(g); break;
    default: break;
    }
}

static void dim_screen(Game *g) {
    set_a8(g, 0x0Cu);
    set_ram8(g, WRAM_FIXED_RED, 0x0Cu);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
}

ROUTINE(wire_sponge_lightning_start) {
    next_step(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    start_anim(g, 0x10u);
    dim_screen(g);
    for (uint32_t offset = 0u; offset < 7u; offset++) {
        set_ram8(g, LIGHTNING_LINES + offset, rom8(g, WIRE_SPONGE_LIGHTNING_START_DATA + offset));
    }
    g->x = (uint8_t)(WIRE_SPONGE_LIGHTNING_START_DATA + 7u);
    g->y = (uint8_t)(LIGHTNING_LINES + 7u);
    set_obj8(g, TIMER, 0x48u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    sound(g, 0x74u);
    wire_sponge_lightning_darken(g);
}

ROUTINE(wire_sponge_lightning_darken) {
    dim_screen(g);
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) == 0x0Cu) {
        set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x10u);
        next_step(g, 4u);
        start_anim(g, 0x11u);
        return;
    }
    wire_sponge_set_dark_lines(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
        add_obj8(g, TIMER, -1);
    }
    step_anim(g);
}

static void place_bolt(Game *g, uint16_t slot, uint8_t type, uint8_t kind, uint16_t down) {
    claim(g, slot, type, kind);
    set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    place(g, slot, 0u, down);
}

ROUTINE(wire_sponge_lightning_flash) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 6u);
        start_anim(g, 0x34u);
        return;
    }
    if (animation_cue(g)) {
        sound(g, 0x29u);
        find_effect_slot(g);
        if (g->z) {
            place_bolt(g, g->x, EFFECT_TYPE, 0x0Au, 0u);
            set_ram8(g, WRAM_COLOUR_MATH, 0u);
        }
    }
    short_index(g);
    step_anim(g);
}

ROUTINE(wire_sponge_lightning_first) {
    if (animation_ended(g)) {
        next_step(g, 8u);
        sound(g, 0x2Bu);
        find_enemy_shot_slot(g);
        if (g->z) {
            place_bolt(g, g->x, SHOT_TYPE, 0x0Au, (uint16_t)-0x52);
            set_obj8(g, COUNT, 0u);
            set_obj8(g, TIMER, 0x14u);
        }
    }
    short_index(g);
    step_anim(g);
}

ROUTINE(wire_sponge_lightning_repeat) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, TIMER, 0x14u);
        sound(g, 0x2Bu);
        wire_sponge_spawn_lightning(g);
        set_a8(g, obj8(g, COUNT));
        if ((uint8_t)(obj8(g, COUNT) - 3u) < 0x80u) {
            next_step(g, 0x0Au);
            set_ram16(g, CHARGE_TIME, 0x0258u);
            set_ram8(g, CHARGE, 2u);
            set_obj8(g, OBJ_DAMAGE, 7u);
            find_effect_slot(g);
            if (g->z) {
                uint16_t glow = g->x;
                place_bolt(g, glow, EFFECT_TYPE, 0x0Cu, 0u);
                adopt_link(g, glow);
                start_anim(g, 0x1Fu);
            }
        }
    }
    short_index(g);
}

static void finish_on_end(Game *g) {
    if (animation_ended(g)) {
        start_over(g);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_lightning_end) {
    finish_on_end(g);
}

ROUTINE(wire_sponge_sliced_hit) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wire_sponge_sliced_hit_start(g); break;
    case 2u: wire_sponge_sliced_hit_fall(g); break;
    case 4u: wire_sponge_sliced_hit_end(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_sliced_hit_start) {
    next_step(g, 2u);
    face_player_side(g, left_of_player(g));
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0xFF00u : 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0221u);
    hitbox(g, WIRE_SPONGE_START_HITBOX);
    start_anim(g, 0x12u);
    wire_sponge_sliced_hit_fall(g);
}

ROUTINE(wire_sponge_sliced_hit_fall) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        stop_y(g);
        next_step(g, 4u);
    } else {
        stop_at_wall(g);
    }
    step_anim(g);
}

ROUTINE(wire_sponge_sliced_hit_end) {
    finish_on_end(g);
}

ROUTINE(wire_sponge_defeated) {
    g->x = obj8(g, DEFEAT_PHASE);
    switch (g->x) {
    case 0u: wire_sponge_defeat_choose(g); break;
    case 2u: wire_sponge_defeat_explode(g); break;
    case 4u: wire_sponge_defeat_end(g); break;
    case 6u: wire_sponge_cut_in_half(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_defeat_choose) {
    set_obj8(g, TIMER, 0u);
    set_obj8(g, CUT_PHASE, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, CHARGE, 1u);
    set_ram8(g, SLICED, 1u);
    set_a8(g, obj8(g, LAST_HIT));
    if (obj8(g, LAST_HIT) == 0x0Bu) {
        set_a8(g, 6u);
        set_obj8(g, DEFEAT_PHASE, 6u);
        return;
    }
    set_obj8(g, DEFEAT_PHASE, 2u);
    start_anim(g, 0x12u);
}

ROUTINE(wire_sponge_defeat_explode) {
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) < 0x80u) {
        boss_explode(g);
        step_anim(g);
        set_a8(g, obj8(g, OBJ_VISIBLE));
        set_ram8(g, CHARGE, obj8(g, OBJ_VISIBLE));
        return;
    }
    set_obj8(g, DEFEAT_PHASE, 4u);
    wire_sponge_defeat_end(g);
}

ROUTINE(wire_sponge_defeat_end) {
    check_stage_12(g);
    if (!g->z) {
        set_a8(g, 0xFFu);
        set_ram8(g, WRAM_WEAPON_ENERGY + 10u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
    } else {
        play_boss_music(g);
        set_a8(g, 2u);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 2u));
    }
    remove_object(g);
}

ROUTINE(wire_sponge_cut_in_half) {
    g->x = obj8(g, CUT_PHASE);
    switch (g->x) {
    case 0x0u: wire_sponge_cut_start(g); break;
    case 0x2u: wire_sponge_cut_wait(g); break;
    case 0x4u: wire_sponge_cut_fall(g); break;
    case 0x6u: wire_sponge_cut_stand(g); break;
    case 0x8u: wire_sponge_cut_split(g); break;
    case 0xAu: wire_sponge_cut_slide(g); break;
    case 0xCu: wire_sponge_cut_explode(g); break;
    default: break;
    }
}

ROUTINE(wire_sponge_cut_start) {
    set_obj8(g, CUT_PHASE, 2u);
    start_anim(g, 0x12u);
    set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    stop_y(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    wire_sponge_cut_wait(g);
}

ROUTINE(wire_sponge_cut_wait) {
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        boss_explode(g);
        return;
    }
    set_obj8(g, CUT_PHASE, 4u);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    wire_sponge_cut_fall(g);
}

ROUTINE(wire_sponge_cut_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        stop_y(g);
        set_obj8(g, CUT_PHASE, 6u);
        start_anim(g, 0u);
        set_obj8(g, COUNT, 0x1Eu);
    }
    stop_at_wall(g);
    step_anim(g);
    draw_on_screen(g);
}

static void drop_chip(Game *g, uint8_t kind) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t chip = g->x;
    claim(g, chip, CHIP_TYPE, kind);
    place(g, chip, 0u, 0u);
    set_ram16(g, chip + OBJ_X_SPEED, 0u);
    set_ram16(g, chip + OBJ_Y_SPEED, 0u);
    set_ram8(g, chip + OBJ_X_ACCEL, 0u);
    set_ram8(g, chip + OBJ_Y_ACCEL, 0x40u);
    set_ram8(g, chip + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, chip + OBJ_SPAWN_FLAG, 0u);
}

ROUTINE(wire_sponge_cut_stand) {
    if (ran_out(g, COUNT)) {
        set_obj8(g, CUT_PHASE, 8u);
        start_anim(g, 0x18u);
        drop_chip(g, 0x52u);
        drop_chip(g, 0x53u);
    }
    short_index(g);
    draw_on_screen(g);
}

ROUTINE(wire_sponge_cut_split) {
    if (animation_ended(g)) {
        set_obj8(g, CUT_PHASE, 0x0Au);
        start_anim(g, 0x1Au);
        stop_y(g);
        set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0xFFF0u : 0x0010u);
        find_effect_slot(g);
        if (g->z) {
            uint16_t half = g->x;
            claim(g, half, EFFECT_TYPE, 0x0Eu);
            place(g, half, 0u, 0u);
            set_ram8(g, half + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_obj8(g, COUNT, 0x3Cu);
        }
        short_index(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(wire_sponge_cut_slide) {
    if (ran_out(g, COUNT)) {
        start_anim(g, 0x1Bu);
        set_ram8(g, CHARGE, 0u);
        set_obj8(g, CUT_PHASE, 0x0Cu);
    }
    move_object(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(wire_sponge_cut_explode) {
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) >= 0x80u) {
        wire_sponge_defeat_end(g);
        return;
    }
    boss_explode(g);
    set_a8(g, obj8(g, TIMER));
    set_ram8(g, CHARGE, obj8(g, TIMER));
    move_object(g);
    step_anim(g);
}

ROUTINE(wire_sponge_hurt_flash) {
    set_a8(g, obj8(g, FLASH_TIMER));
    if (obj8(g, FLASH_TIMER) == 0u) {
        return;
    }
    or_palette(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    add_obj8(g, FLASH_TIMER, -1);
    if (obj8(g, FLASH_TIMER) == 0u) {
        or_palette(g);
    }
}

ROUTINE(wire_sponge_random_climb_turn) {
    add_obj8(g, COUNT, 1);
    set_a8(g, obj8(g, COUNT));
    if (obj8(g, COUNT) != 0x0Au) {
        return;
    }
    set_obj8(g, COUNT, 0u);
    random(g);
    if ((uint8_t)(g->a - 0xC0u) < 0x80u) {
        return;
    }
    next_step(g, obj8(g, OBJ_STEP) == 6u ? 0x0Au : 6u);
}

ROUTINE(wire_sponge_climb_check_attack) {
    g->a = ahead_of_player(g);
    bool behind = negative16(g->a);
    if (behind || obj8(g, CUT_PHASE) == 6u || (uint8_t)(ram8(g, SEEDS) - 4u) < 0x80u) {
        next_step(g, 0x10u);
        g->c = false;
        return;
    }
    set_a8(g, obj8(g, CLIMB_TURNS));
    if (obj8(g, CLIMB_TURNS) == 5u) {
        start_anim(g, 0x35u);
        set_obj8(g, DEFEAT_PHASE, obj8(g, OBJ_STEP));
        next_step(g, 0x0Eu);
        g->c = true;
        return;
    }
    add_obj8(g, CLIMB_TURNS, 1);
    g->c = false;
}

ROUTINE(wire_sponge_spawn_lightning) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t bolt = g->x;
        claim(g, bolt, SHOT_TYPE, 0x0Eu);
        set_ram8(g, bolt + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t across;
        do {
            g->y = (uint16_t)(obj8(g, COUNT) << 1);
            set_obj16(g, COUNT, (uint16_t)(obj16(g, COUNT) + 1u));
            across = (uint16_t)(obj16(g, OBJ_X) + rom16(g, WIRE_SPONGE_SPAWN_LIGHTNING_DATA + g->y));
            set_ram16(g, bolt + OBJ_X, across);
        } while ((uint16_t)(across - ram16(g, WRAM_CAMERA_X) - 0x0008u) >= 0x00F0u);
        g->a = (uint16_t)(obj16(g, OBJ_Y) - 0x0022u);
        set_ram16(g, bolt + OBJ_Y, g->a);
    }
    short_index(g);
}

ROUTINE(wire_sponge_set_dark_lines) {
    set_ram8(g, 0x0962u, 0x7Eu);
    set_ram8(g, 0x0963u, 0u);
    set_ram8(g, 0x0964u, obj8(g, TIMER));
    set_ram8(g, 0x0965u, 0u);
    set_ram8(g, 0x0966u, 1u);
    set_a8(g, 0x10u);
    set_ram8(g, 0x0967u, 0x10u);
    set_ram8(g, 0x0968u, 0u);
}
