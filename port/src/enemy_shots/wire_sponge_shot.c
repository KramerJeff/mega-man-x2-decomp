#include "common.h"

#define SPARK_SPEED 0x37u
#define SPONGE_OWNER 0x38u
#define SHOT_COUNT 0x3Au
#define SPIN_WEAKNESS 0x3Bu
#define OUT_TIMER 0x3Cu
#define SEED_ATTR 0x3Bu
#define SEED_ANGLE 0x37u
#define SEED_PARENT 0x38u
#define CHAIN_LENGTH (WRAM_BOSS_VARS + 64u)
#define HOOK_REPORT (WRAM_BOSS_VARS + 65u)
#define LIGHTNING_OFF (WRAM_BOSS_VARS + 67u)
#define SPONGE_PHASE (WRAM_BOSS_VARS + 68u)

static uint8_t owner8(Game *g, uint32_t field) {
    return peek8(g, (uint32_t)obj16(g, SPONGE_OWNER) + field);
}

static uint16_t owner16(Game *g, uint32_t field) {
    return peek16(g, (uint32_t)obj16(g, SPONGE_OWNER) + field);
}

static void sponge_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 69u)));
}

static void sound(Game *g, uint8_t which) {
    set_a8(g, which);
    sound_queue_at_object_long(g);
}

static void start_hook(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    sponge_attr(g);
}

static void dress_hook(Game *g, uint8_t anim) {
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    start_anim(g, anim);
    set_obj8(g, SHOT_COUNT, 0u);
}

static void pay_chain(Game *g, int step) {
    if ((obj8(g, SHOT_COUNT) & 1u) == 0u) {
        set_ram8(g, CHAIN_LENGTH, (uint8_t)(ram8(g, CHAIN_LENGTH) + step));
    }
    add_obj8(g, SHOT_COUNT, 1);
}

static void hit_with_hook(Game *g) {
    set_sponge_shot_damage(g);
    hurt_player_on_touch(g);
}

static void level_with_owner(Game *g) {
    g->x = obj16(g, SPONGE_OWNER);
    set_obj16(g, OBJ_Y, (uint16_t)(owner16(g, OBJ_Y) - 7u));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static bool hook_blocked(Game *g, uint8_t ahead, uint8_t above) {
    set_obj8(g, OBJ_PROBE_X, ahead);
    set_obj8(g, OBJ_PROBE_Y, above);
    probe_terrain_long(g);
    return (uint8_t)g->a != 0u;
}

static void strike(Game *g) {
    spawn_sponge_hook_spark(g);
    spawn_sponge_hook_spark(g);
    spawn_sponge_hook_spark(g);
    set_ram8(g, HOOK_REPORT, 1u);
    set_obj8(g, OBJ_STATE, 4u);
}

static void stop_if_told(Game *g) {
    if (ram8(g, LIGHTNING_OFF) != 0u) {
        remove_enemy(g);
    }
}

static void owner_still_in(Game *g, uint8_t phase) {
    g->x = obj16(g, SPONGE_OWNER);
    if (owner8(g, OBJ_SUB_STATE) != phase) {
        sponge_hook_remove(g);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    stop_if_told(g);
}

ROUTINE(update_wire_sponge_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: sponge_hook_side(g); break;
    case 2u: sponge_hook_spin(g); break;
    case 4u: sponge_hook_up(g); break;
    case 6u: sponge_hook_lower(g); break;
    case 8u: sponge_seed(g); break;
    case 10u: sponge_lightning(g); break;
    case 12u: sponge_chain_spark(g); break;
    case 14u: sponge_lightning_2(g); break;
    default: break;
    }
}

ROUTINE(sponge_hook_side) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_hook_side_start(g); break;
    case 2u: sponge_hook_side_fly(g); break;
    case 4u: sponge_hook_side_hold(g); break;
    default: break;
    }
    g->x = obj16(g, SPONGE_OWNER);
    if (owner8(g, OBJ_SUB_STATE) == 4u && ((uint8_t)(owner8(g, OBJ_STEP) - 0x0Cu) & 0x80u) != 0u) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        stop_if_told(g);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    sponge_hook_remove(g);
}

ROUTINE(sponge_hook_side_start) {
    bool right;
    start_hook(g);
    right = facing_right(g);
    set_obj16(g, OBJ_X_SPEED, right ? 0x0700u : 0xF900u);
    set_obj8(g, SPARK_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_HOOK_SIDE_START_HITBOX);
    g->x = 0u;
    dress_hook(g, 0x17u);
    sound(g, 0x72u);
    sponge_hook_side_fly(g);
}

ROUTINE(sponge_hook_side_fly) {
    hit_with_hook(g);
    pay_chain(g, -1);
    level_with_owner(g);
    if (hook_blocked(g, obj8(g, SPARK_SPEED), 0u)) {
        strike(g);
    } else {
        move_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_hook_side_hold) {
    draw_on_screen(g);
}

ROUTINE(sponge_hook_side_remove) {
    remove_enemy(g);
}

ROUTINE(sponge_hook_spin) {
    set_obj8(g, OBJ_WEAKNESS, obj8(g, SPIN_WEAKNESS));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_hook_spin_start(g); break;
    case 2u: sponge_hook_spin_run(g); break;
    case 4u: sponge_hook_remove(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
    stop_if_told(g);
}

ROUTINE(sponge_hook_spin_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, SPIN_WEAKNESS, 0x0Au);
    set_obj8(g, OBJ_WEAKNESS, 0x0Au);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    sponge_attr(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_HOOK_SPIN_START_HITBOX);
    dress_hook(g, 0x23u);
    sponge_hook_spin_run(g);
}

ROUTINE(sponge_hook_spin_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sponge_hook_spin_guard(g); break;
    case 2u: sponge_hook_spin_throw(g); break;
    case 4u: sponge_hook_spin_out(g); break;
    case 6u: sponge_hook_spin_back(g); break;
    default: break;
    }
    g->x = obj16(g, SPONGE_OWNER);
    if (owner8(g, OBJ_SUB_STATE) != 6u) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        sponge_hook_remove(g);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sponge_hook_spin_guard) {
    if (owner8(g, OBJ_STEP) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    g->x = obj16(g, SPONGE_OWNER) & 0xFFu;
    hit_with_hook(g);
    take_shot_hits(g);
    if (!g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) != 0x7Fu) {
        set_ram8(g, HOOK_REPORT, 0xFFu);
        remove_enemy(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sponge_hook_spin_throw) {
    g->x = obj16(g, SPONGE_OWNER);
    if (owner8(g, OBJ_STEP) == 6u) {
        bool right = facing_right(g);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, SPIN_WEAKNESS, 0u);
        set_obj16(g, OBJ_X, (uint16_t)((right ? 0x0022u : 0xFFDEu) + owner16(g, OBJ_X)));
        set_obj16(g, OBJ_Y, (uint16_t)(owner16(g, OBJ_Y) - 7u));
        set_obj16(g, OBJ_X_SPEED, right ? 0x0700u : 0xF900u);
        set_obj8(g, SPARK_SPEED, right ? 0x10u : 0xF0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_HOOK_SIDE_START_HITBOX);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_X_ACCEL, 8u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, SHOT_COUNT, 0u);
        set_obj8(g, OUT_TIMER, 0x14u);
        g->x = right ? 0x10u : 0xF0u;
        g->y &= 0xFFu;
        start_anim(g, 0x17u);
        draw_on_screen(g);
        sound(g, 0x72u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sponge_hook_spin_out) {
    bool turn;
    hit_with_hook(g);
    pay_chain(g, -1);
    level_with_owner(g);
    add_obj8(g, OUT_TIMER, -1);
    turn = obj8(g, OUT_TIMER) == 0u || hook_blocked(g, obj8(g, SPARK_SPEED), 0u);
    if (turn) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_ram8(g, HOOK_REPORT, 1u);
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    } else {
        move_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_hook_spin_back) {
    uint16_t apart;
    hit_with_hook(g);
    pay_chain(g, 1);
    g->x = obj16(g, SPONGE_OWNER);
    set_obj16(g, OBJ_Y, (uint16_t)(owner16(g, OBJ_Y) - 7u));
    apart = (uint16_t)(owner16(g, OBJ_X) - obj16(g, OBJ_X));
    if (apart & 0x8000u) {
        apart = negate16(apart);
    }
    g->a = apart;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (apart == 0x22u || ((uint16_t)(apart - 0x22u) & 0x8000u) != 0u) {
        set_ram8(g, HOOK_REPORT, 2u);
    } else {
        move_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_hook_remove) {
    remove_enemy(g);
}

ROUTINE(sponge_hook_up) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_hook_up_start(g); break;
    case 2u: sponge_hook_up_fly(g); break;
    case 4u: sponge_hook_up_hold(g); break;
    case 6u: sponge_hook_up_fall(g); break;
    case 8u: sponge_hook_up_remove(g); break;
    default: break;
    }
    owner_still_in(g, 8u);
}

ROUTINE(sponge_hook_up_start) {
    start_hook(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_HOOK_UP_START_HITBOX);
    dress_hook(g, 0x16u);
    sound(g, 0x72u);
    sponge_hook_up_fly(g);
}

ROUTINE(sponge_hook_up_fly) {
    bool stop;
    hit_with_hook(g);
    pay_chain(g, -1);
    stop = far_off_screen(g) || hook_blocked(g, 0u, 0x10u);
    if (stop) {
        strike(g);
    } else {
        move_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_hook_up_hold) {
    uint8_t step = owner8(g, OBJ_STEP);
    g->x = obj16(g, SPONGE_OWNER) & 0xFFu;
    g->y &= 0xFFu;
    if ((uint8_t)(step - 0x10u) & 0x80u) {
        draw_on_screen(g);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STATE, 6u);
    sponge_hook_up_fall(g);
}

ROUTINE(sponge_hook_up_fall) {
    uint16_t stop;
    move_fall(g);
    g->x = obj16(g, SPONGE_OWNER);
    stop = (uint16_t)(owner16(g, OBJ_Y) - 0x28u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if ((uint16_t)(stop - obj16(g, OBJ_Y)) & 0x8000u) {
        set_ram8(g, HOOK_REPORT, 2u);
        set_obj8(g, OBJ_STATE, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_hook_up_remove) {
    remove_enemy(g);
}

ROUTINE(sponge_hook_lower) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_hook_lower_start(g); break;
    case 2u: sponge_hook_lower_wait(g); break;
    case 4u: sponge_hook_lower_fall(g); break;
    case 6u: sponge_hook_lower_pause(g); break;
    case 8u: sponge_hook_lower_end(g); break;
    default: break;
    }
    stop_if_told(g);
}

ROUTINE(sponge_hook_lower_start) {
    start_hook(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    dress_hook(g, 0x16u);
    sponge_hook_lower_wait(g);
}

ROUTINE(sponge_hook_lower_wait) {
    if (ram8(g, CHAIN_LENGTH) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sponge_hook_lower_fall) {
    uint16_t stop;
    g->x = obj16(g, SPONGE_OWNER);
    stop = (uint16_t)(owner16(g, OBJ_Y) - 0x29u);
    if ((uint16_t)(stop - obj16(g, OBJ_Y)) & 0x8000u) {
        set_obj16(g, OBJ_X, owner16(g, OBJ_X));
        set_obj16(g, OBJ_Y, owner16(g, OBJ_Y));
        set_ram8(g, (uint32_t)g->x + 0x0Fu, 0x80u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_obj8(g, OBJ_STATE, 6u);
        set_obj8(g, SHOT_COUNT, 0x14u);
        set_obj8(g, OBJ_LAYER, 2u);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (ram8(g, HOOK_REPORT) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
    move_fall(g);
    draw_on_screen(g);
}

ROUTINE(sponge_hook_lower_pause) {
    add_obj8(g, SHOT_COUNT, -1);
    if (obj8(g, SHOT_COUNT) == 0u) {
        set_obj8(g, SHOT_COUNT, 0x3Cu);
        set_obj8(g, OBJ_STATE, 8u);
        start_anim(g, 0x23u);
    }
}

ROUTINE(sponge_hook_lower_end) {
    add_obj8(g, SHOT_COUNT, -1);
    if (obj8(g, SHOT_COUNT) == 0u) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sponge_seed) {
    set_obj8(g, OBJ_WEAKNESS, 3u);
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_seed_start(g); break;
    case 2u: sponge_seed_fly(g); break;
    case 4u: sponge_seed_sprout(g); break;
    case 6u: sponge_seed_head(g); break;
    default: break;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(sponge_seed_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    start_anim(g, 0x26u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    sponge_attr(g);
    set_obj8(g, SEED_ATTR, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_ram16(g, 0x0000u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 0x0002u, ram16(g, WRAM_PLAYER_Y));
    set_ram16(g, 0x0004u, obj16(g, OBJ_X));
    set_ram16(g, 0x0006u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0008u, 0x0600u);
    aim_lob(g);
    set_obj16(g, OBJ_X_SPEED, ram16(g, 0x0000u));
    set_obj16(g, OBJ_Y_SPEED, ram16(g, 0x0002u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_SEED_START_HITBOX);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 5u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    sound(g, 0x73u);
    sponge_seed_fly(g);
}

static void take_root(Game *g, uint8_t angle) {
    set_obj8(g, SEED_ANGLE, angle);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(sponge_seed_fly) {
    uint8_t touch;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SEED_ATTR)));
    move_fall(g);
    if ((uint16_t)(obj16(g, OBJ_Y_SPEED) - 0xF800u) & 0x8000u) {
        set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    }
    collide_terrain(g);
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 0x08u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    } else if (touch & 0x04u) {
        take_root(g, 0u);
    } else if (touch & 0x02u) {
        take_root(g, 0x20u);
    } else if (touch & 0x01u) {
        take_root(g, 0x60u);
    }
    if (ram8(g, SPONGE_PHASE) == 1u) {
        spawn_explosion(g);
        remove_enemy(g);
        return;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(sponge_seed_sprout) {
    set_obj8(g, OBJ_STATE, 6u);
    find_effect_slot(g);
    if (g->z) {
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x1Fu);
        set_ram8(g, g->x + OBJ_PARAM, 8u);
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_ram8(g, g->x + OBJ_Y_ACCEL, obj8(g, SEED_ANGLE));
        set_ram8(g, g->x + OBJ_SPAWN_FLAG, 0u);
        set_obj16(g, SEED_PARENT, g->x);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static uint16_t signed_entry(Game *g, uint32_t table, uint32_t sign_table, uint16_t index) {
    uint16_t value = rom8(g, table + index);
    if (rom16(g, sign_table + index) & 0x4000u) {
        value |= 0xFF00u;
    }
    return negate16(value);
}

static void turn_to_player(Game *g) {
    uint8_t wanted;
    uint8_t turned;
    uint8_t apart;
    direction_to_player(g);
    wanted = (uint8_t)((g->a & 0xFEu) << 2);
    set_ram8(g, 0x0000u, wanted);
    g->y = obj16(g, SEED_PARENT);
    turned = peek8(g, (uint32_t)g->y + OBJ_Y_ACCEL);
    apart = (uint8_t)(turned - wanted);
    if (apart != 0u) {
        set_obj8(g, SEED_ANGLE, (uint8_t)(((apart & 0x7Fu) < 0x40u ? turned - 8 : turned + 8) & 0x7F));
    }
    g->y &= 0xFFu;
}

static void place_head(Game *g) {
    uint16_t parent = obj16(g, SEED_PARENT);
    uint16_t index = obj8(g, SEED_ANGLE);
    set_obj16(g, OBJ_X, (uint16_t)(signed_entry(g, SPONGE_SEED_HEAD_DATA_3, SPONGE_SEED_HEAD_DATA_2, index)
                                   + peek16(g, (uint32_t)parent + OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(signed_entry(g, SPONGE_SEED_HEAD_DATA_4, SPONGE_SEED_HEAD_DATA_3, index)
                                   + peek16(g, (uint32_t)parent + OBJ_Y)));
    index = peek8(g, (uint32_t)parent + OBJ_Y_ACCEL);
    add_obj16(g, OBJ_X, signed_entry(g, SPONGE_SEED_HEAD_DATA_5, SPONGE_SEED_HEAD_DATA_4, index));
    add_obj16(g, OBJ_Y, signed_entry(g, SPONGE_SEED_HEAD_DATA_6, SPONGE_SEED_HEAD_DATA_5, index));
    g->x = index & 0xFFu;
    g->y = parent & 0xFFu;
}

ROUTINE(sponge_seed_head) {
    bool destroyed;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SEED_ATTR)));
    turn_to_player(g);
    g->x = obj8(g, SEED_ANGLE);
    start_anim(g, rom8(g, SPONGE_SEED_HEAD_DATA + g->x));
    g->x = obj8(g, SEED_ANGLE);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | rom8(g, SPONGE_SEED_HEAD_DATA_2 + g->x)));
    place_head(g);
    destroyed = ram8(g, SPONGE_PHASE) == 1u;
    if (!destroyed) {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            destroyed = (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
        }
    }
    if (destroyed) {
        g->x = obj16(g, SEED_PARENT);
        set_ram8(g, (uint32_t)g->x + OBJ_STATE, 6u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        spawn_explosion(g);
        remove_enemy(g);
        return;
    }
    draw_on_screen(g);
}

static void lightning(Game *g) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_ATTR, (uint8_t)((((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 70u)) & 0xF1u)
                                        + 0x0Au + (g->c ? 1u : 0u)));
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, OBJ_HEALTH, 1u);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
        start_anim(g, 0x24u);
        set_obj8(g, OBJ_LAYER, 2u);
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x06u);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_enemy(g);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)(obj8(g, OBJ_FRAME_FLAGS) + 0xDF4Cu));
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sponge_lightning) {
    lightning(g);
}

ROUTINE(sponge_chain_spark) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_chain_spark_start(g); break;
    case 2u: sponge_chain_spark_run(g); break;
    default: break;
    }
}

ROUTINE(sponge_chain_spark_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 70u)) + 4u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPONGE_CHAIN_SPARK_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    start_anim(g, 0x29u);
    sponge_chain_spark_run(g);
}

ROUTINE(sponge_chain_spark_run) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_enemy(g);
        return;
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sponge_lightning_2) {
    lightning(g);
}

ROUTINE(spawn_sponge_hook_spark) {
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    find_effect_slot(g);
    if (g->z) {
        uint16_t speed;
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x2Bu);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_SPAWN_FLAG, 0u);
        set_ram8(g, g->x + OBJ_PARAM, 0x51u);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        random(g);
        speed = g->a & 0x01FFu;
        g->y = obj16(g, OBJ_PARAM);
        if (g->y == 4u) {
            speed = (uint16_t)(speed - 0x0100u);
        }
        if (facing_right(g)) {
            speed = negate16(speed);
        }
        g->a = speed;
        set_ram16(g, g->x + 0x1Au, speed);
        set_ram16(g, g->x + 0x1Cu, 0u);
        set_ram8(g, g->x + 0x1Fu, 0u);
        set_ram8(g, g->x + 0x1Eu, 0x40u);
        set_a8(g, 0x40u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = carry;
    g->z = zero;
    g->n = negative;
}

ROUTINE(set_sponge_shot_damage) {
    g->x = ram8(g, SPONGE_PHASE) == 2u ? 4u : 2u;
    set_obj8(g, OBJ_DAMAGE, (uint8_t)g->x);
}
