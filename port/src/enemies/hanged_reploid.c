#include "helpers.h"

#define REPLOID_PAUSE 0x33u
#define REPLOID_ATTR 0x34u
#define REPLOID_HOPS 0x35u
#define REPLOID_DEBRIS 0x35u
#define REPLOID_CORD 0x36u
#define REPLOID_HOME_X 0x38u
#define REPLOID_HOP_SPEED 0x3Au
#define REPLOID_NOTICED 0x3Cu
#define CORD_SWAY 0x1Fu
#define FACING_RIGHT 0x40u

static uint32_t cord_field(const Game *g, uint32_t field) {
    return 0x060000u + obj16(g, REPLOID_CORD) + field;
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_step(g, 0u);
}

static void stop(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void set_state_and_sub(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

static void part_hit(Game *g, uint8_t part) {
    set_a8(g, part);
    hanged_reploid_check_part_hit(g);
}

static void drop_nothing_special(Game *g) {
    set_a8(g, 0u);
    drop_random_item(g);
}

static void set_facing(Game *g, bool right) {
    uint8_t attr = obj8(g, OBJ_ATTR);
    set_obj8(g, OBJ_ATTR, (uint8_t)(right ? (attr | FACING_RIGHT) : (attr & ~FACING_RIGHT)));
}

static void cut_loose_hits(Game *g) {
    part_hit(g, 6u);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
        } else {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_HANG_HITBOX);
    hurt_player_on_touch(g);
}

ROUTINE(update_hanged_reploid) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hanged_reploid_start(g); break;
    case 2u: hanged_reploid_run(g); break;
    case 4u: hanged_reploid_destroyed(g); break;
    default: break;
    }
}

ROUTINE(hanged_reploid_start) {
    init_object(g);
    set_obj8(g, REPLOID_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, REPLOID_HOPS, 0u);
    set_obj8(g, REPLOID_NOTICED, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    start_anim(g, 1u);
    set_obj16(g, REPLOID_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_START_HITBOX);
    set_phase(g, 0u);
}

ROUTINE(hanged_reploid_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, REPLOID_ATTR)));
    hanged_reploid_set_gravity(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hanged_reploid_spawn_cord(g); break;
    case 2u: hanged_reploid_hang(g); break;
    case 4u: hanged_reploid_loose(g); break;
    case 6u: hanged_reploid_lower_half(g); break;
    case 8u: hanged_reploid_upper_half(g); break;
    default: break;
    }
    step_anim(g);
    check_far_off_screen(g);
    if (!g->c) {
        draw_on_screen(g);
        return;
    }
    hanged_reploid_remove_cord(g);
    set_state_and_sub(g);
}

ROUTINE(hanged_reploid_spawn_cord) {
    uint16_t cord;
    find_effect_slot(g);
    if (g->z) {
        cord = g->x;
        set_obj16(g, REPLOID_CORD, cord);
        set_ram8(g, cord + OBJ_ACTIVE, 1u);
        set_ram8(g, cord + OBJ_TYPE, 0x0Fu);
        set_ram8(g, cord + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, cord + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, cord + OBJ_STATE, 0u);
        set_ram8(g, cord + OBJ_SUB_STATE, 0u);
        set_ram8(g, cord + OBJ_STEP, 0u);
        set_ram8(g, cord + 0x1Eu, 0u);
        set_ram16(g, cord + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, cord + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x14u));
        start_anim(g, 1u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(hanged_reploid_hang) {
    uint16_t sway = (uint16_t)(obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu);
    uint16_t gap;
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, REPLOID_HOME_X) + rom16(g, HANGED_REPLOID_HANG_DATA + sway)));
    reg_write16(g, cord_field(g, OBJ_X), (mem16(g, cord_field(g, CORD_SWAY)) & 0xFFu) >= 5u ? obj16(g, OBJ_X) : obj16(g, REPLOID_HOME_X));
    gap = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (gap & 0x8000u) {
        gap = (uint16_t)-gap;
    }
    if (gap >= 0x10u) {
        if (gap < 0x40u && obj8(g, REPLOID_NOTICED) == 0u) {
            add_obj8(g, REPLOID_NOTICED, 1);
            start_anim(g, 2u);
        }
        set_obj8(g, OBJ_HEALTH, 1u);
        part_hit(g, 0u);
        if (g->z) {
            part_hit(g, 2u);
            if (!g->z) {
                set_phase(g, 6u);
                return;
            }
            part_hit(g, 4u);
            if (!g->z) {
                set_phase(g, 8u);
                return;
            }
            cut_loose_hits(g);
            return;
        }
    }
    start_anim(g, 2u);
    set_phase(g, 4u);
}

ROUTINE(hanged_reploid_loose) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hanged_reploid_cut_down(g); break;
    case 2u: hanged_reploid_fall(g); break;
    case 4u: hanged_reploid_land(g); break;
    case 6u: hanged_reploid_aim_hop(g); break;
    case 8u: hanged_reploid_crouch(g); break;
    case 10u: hanged_reploid_hop(g); break;
    case 12u: hanged_reploid_hop_pause(g); break;
    default: break;
    }
    cut_loose_hits(g);
}

ROUTINE(hanged_reploid_cut_down) {
    stop(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_HANG_HITBOX);
    hanged_reploid_remove_cord(g);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_step(g, 2u);
}

ROUTINE(hanged_reploid_fall) {
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        move_fall(g);
        return;
    }
    stop(g);
    start_anim(g, 3u);
    set_step(g, 4u);
}

ROUTINE(hanged_reploid_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_step(g, 6u);
    }
}

ROUTINE(hanged_reploid_aim_hop) {
    set_facing(g, false);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj16(g, OBJ_X_SPEED, rom16(g, HANGED_REPLOID_AIM_HOP_X_SPEED));
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
        set_facing(g, true);
    }
    set_obj16(g, REPLOID_HOP_SPEED, obj16(g, OBJ_X_SPEED));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, REPLOID_HOPS, 0u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, HANGED_REPLOID_AIM_HOP_Y_SPEED));
    start_anim(g, 4u);
    set_step(g, 8u);
}

ROUTINE(hanged_reploid_crouch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        play_sound_here(g, 8u);
        set_step(g, 0x0Au);
    }
}

ROUTINE(hanged_reploid_hop) {
    move_fall(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_HANG_HITBOX);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Bu) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        return;
    }
    play_sound_here(g, 9u);
    start_anim(g, 5u);
    set_obj8(g, REPLOID_PAUSE, rom8(g, HANGED_REPLOID_HOP_DATA + obj8(g, REPLOID_HOPS)));
    set_step(g, 0x0Cu);
}

ROUTINE(hanged_reploid_hop_pause) {
    uint8_t hop;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    if (obj8(g, REPLOID_PAUSE) != 0u) {
        add_obj8(g, REPLOID_PAUSE, -1);
        return;
    }
    hop = obj8(g, REPLOID_HOPS);
    if (hop == 0x0Au) {
        set_step(g, 6u);
        return;
    }
    hop = (uint8_t)(hop + 5u);
    set_obj8(g, REPLOID_HOPS, hop);
    g->x = hop;
    set_obj16(g, OBJ_X_SPEED, rom16(g, HANGED_REPLOID_AIM_HOP_X_SPEED + hop));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, HANGED_REPLOID_AIM_HOP_Y_SPEED + hop));
    if (obj8(g, OBJ_ATTR) & FACING_RIGHT) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
    }
    start_anim(g, 4u);
    set_step(g, 8u);
}

ROUTINE(hanged_reploid_lower_half) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hanged_reploid_lower_half_begin(g); break;
    case 2u: hanged_reploid_lower_half_fall(g); break;
    default: break;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_START_HITBOX);
    hurt_player_on_touch(g);
}

ROUTINE(hanged_reploid_lower_half_begin) {
    hanged_reploid_remove_cord(g);
    spawn_explosion(g);
    start_anim(g, 0x13u);
    stop(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_START_HITBOX);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_step(g, 2u);
}

ROUTINE(hanged_reploid_lower_half_fall) {
    take_shot_hits(g);
    if (g->z) {
        move_fall(g);
        collide_terrain(g);
        if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
            return;
        }
    }
    spawn_explosion(g);
    set_obj8(g, REPLOID_DEBRIS, 6u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(hanged_reploid_upper_half) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hanged_reploid_upper_half_begin(g); break;
    case 2u: hanged_reploid_upper_half_debris(g); break;
    case 4u: hanged_reploid_upper_half_wake(g); break;
    case 6u: hanged_reploid_upper_half_watch(g); break;
    case 8u: hanged_reploid_upper_half_shoot(g); break;
    case 10u: hanged_reploid_upper_half_fall(g); break;
    case 12u: hanged_reploid_upper_half_explode(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STEP) < 0x0Au) {
        part_hit(g, 0u);
        if (!g->z) {
            stop(g);
            hanged_reploid_remove_cord(g);
            set_obj8(g, OBJ_X_ACCEL, 0u);
            set_step(g, 0x0Au);
            return;
        }
    }
    part_hit(g, 2u);
    if (!g->z) {
        hanged_reploid_remove_cord(g);
        set_step(g, 0x0Cu);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_UPPER_HALF_HITBOX);
    hurt_player_on_touch(g);
}

ROUTINE(hanged_reploid_upper_half_begin) {
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x0Cu));
    spawn_explosion(g);
    set_obj16(g, OBJ_Y, obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, REPLOID_DEBRIS, 6u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_step(g, 2u);
}

ROUTINE(hanged_reploid_upper_half_debris) {
    hanged_reploid_spawn_debris(g);
    start_anim(g, 7u);
    set_obj8(g, REPLOID_PAUSE, 0x28u);
    set_step(g, 4u);
}

ROUTINE(hanged_reploid_upper_half_wake) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 6u);
        set_step(g, 6u);
    }
}

static bool shot_apart(Game *g) {
    part_hit(g, 2u);
    if (g->z) {
        return false;
    }
    hanged_reploid_remove_cord(g);
    hanged_reploid_upper_half_explode(g);
    return true;
}

ROUTINE(hanged_reploid_upper_half_watch) {
    uint16_t gap;
    if (shot_apart(g)) {
        return;
    }
    set_facing(g, false);
    if (obj16(g, OBJ_X) < ram16(g, WRAM_PLAYER_X)) {
        set_facing(g, true);
    }
    gap = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    if (gap & 0x8000u) {
        gap = (uint16_t)-gap;
    }
    if (gap < 0x30u) {
        start_anim(g, 8u);
        set_step(g, 8u);
    }
}

ROUTINE(hanged_reploid_upper_half_shoot) {
    uint16_t shot;
    if (shot_apart(g)) {
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 6u);
        set_step(g, 6u);
        return;
    }
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x40u)) {
        return;
    }
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    shot = g->x;
    set_ram8(g, shot + OBJ_ACTIVE, 1u);
    set_ram8(g, shot + OBJ_TYPE, 3u);
    set_ram8(g, shot + OBJ_X_ACCEL, 0u);
    set_ram16(g, shot + OBJ_Y, obj16(g, OBJ_Y));
    set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
    if (obj8(g, OBJ_ATTR) & FACING_RIGHT) {
        set_ram8(g, shot + OBJ_X_ACCEL, 1u);
    }
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, shot + OBJ_STATE, 0u);
}

ROUTINE(hanged_reploid_upper_half_fall) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGED_REPLOID_UPPER_HALF_HITBOX);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        move_fall(g);
        return;
    }
    set_step(g, 0x0Cu);
}

ROUTINE(hanged_reploid_upper_half_explode) {
    spawn_explosion(g);
    drop_nothing_special(g);
    set_state_and_sub(g);
}

ROUTINE(hanged_reploid_destroyed) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hanged_reploid_explode(g); break;
    case 2u: hanged_reploid_scatter(g); break;
    case 4u: hanged_reploid_remove(g); break;
    default: break;
    }
}

ROUTINE(hanged_reploid_explode) {
    hanged_reploid_remove_cord(g);
    spawn_explosion(g);
    drop_nothing_special(g);
    set_obj8(g, REPLOID_DEBRIS, 7u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(hanged_reploid_scatter) {
    hanged_reploid_spawn_debris(g);
    hanged_reploid_remove(g);
}

ROUTINE(hanged_reploid_remove) {
    remove_and_respawn(g);
}

ROUTINE(hanged_reploid_check_part_hit) {
    uint16_t part = g->a & 0xFFu;
    set_obj16(g, OBJ_HITBOX, rom16(g, HANGED_REPLOID_CHECK_PART_HIT_HITBOX + part));
    g->x = part;
    take_shot_hits(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(hanged_reploid_remove_cord) {
    if (obj16(g, REPLOID_CORD) == 0u) {
        return;
    }
    reg_write16(g, cord_field(g, 0u), 0u);
    reg_write16(g, cord_field(g, 2u), 0u);
    set_obj16(g, REPLOID_CORD, 0u);
}

ROUTINE(hanged_reploid_spawn_debris) {
    uint16_t piece;
    for (;;) {
        add_obj8(g, REPLOID_DEBRIS, -1);
        if (obj8(g, REPLOID_DEBRIS) == 0u) {
            break;
        }
        find_effect_slot(g);
        if (!g->z) {
            continue;
        }
        piece = g->x;
        set_ram8(g, piece + OBJ_ACTIVE, 1u);
        set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(obj8(g, REPLOID_DEBRIS) + 0x93u));
        set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
        set_ram8(g, piece + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(hanged_reploid_set_gravity) {
    uint8_t area;
    uint16_t x = obj16(g, OBJ_X);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    area = ram8(g, WRAM_SCENE_VARS + 1u);
    g->x = area;
    g->y &= 0xFFu;
    if (x >= rom16(g, HANGED_REPLOID_SET_GRAVITY_DATA + area) && x < rom16(g, HANGED_REPLOID_SET_GRAVITY_DATA_2 + area)) {
        g->x = ram8(g, WRAM_SCENE_VARS);
        set_obj8(g, OBJ_Y_ACCEL, rom8(g, HANGED_REPLOID_SET_GRAVITY_Y_ACCEL + g->x));
    }
}
