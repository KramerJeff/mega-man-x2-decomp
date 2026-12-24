#include "helpers.h"

#define JET_TIMER 0x33u
#define JET_COUNT 0x34u
#define JET_ATTR 0x35u
#define JET_PARTS 0x36u
#define JET_REAR_PART 0x38u
#define JET_CLIMBING 0x3Au
#define JET_WAS_CLIMBING 0x3Bu
#define JET_HOVER_Y 0x3Cu
#define JET_FLAGS 0x3Eu
#define JET_FIRING 0x01u
#define JET_BLADE_OUT 0x02u
#define JET_WRECKED 0x04u
#define START_X (WRAM_SCENE_VARS + 11u)
#define START_Y (WRAM_SCENE_VARS + 13u)
#define BOOST_WALL 0x33u
#define PART_MODE 0x0Bu

static uint32_t part_field(const Game *g, uint32_t part, uint32_t field) {
    return 0x060000u + obj16(g, part) + field;
}

static void set_part(Game *g, uint32_t part, uint32_t field, uint8_t value) {
    reg_write8(g, part_field(g, part, field), value);
}

static void clear_part(Game *g, uint32_t part) {
    reg_write16(g, part_field(g, part, 0u), 0u);
    reg_write16(g, part_field(g, part, 2u), 0u);
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_step(g, 0u);
}

static void set_flags(Game *g, uint8_t set, uint8_t clear) {
    set_obj8(g, JET_FLAGS, (uint8_t)((obj8(g, JET_FLAGS) | set) & ~clear));
}

static void stop(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void stop_vertically(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static void collide_without_snap(Game *g) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    collide_terrain(g);
}

static bool anim_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static bool far_apart(uint16_t from, uint16_t to, Game *g) {
    uint16_t gap = (uint16_t)(from - to);
    if (gap & 0x8000u) {
        gap = (uint16_t)-gap;
    }
    g->a = gap;
    return gap >= 0x0300u;
}

static void turn_rear_part(Game *g) {
    if (obj8(g, JET_CLIMBING) != obj8(g, JET_WAS_CLIMBING)) {
        set_part(g, JET_REAR_PART, PART_MODE, (uint8_t)(obj8(g, JET_CLIMBING) + 0x0Cu));
    }
}

ROUTINE(update_ramming_jet) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ramming_jet_start(g); break;
    case 2u: ramming_jet_run(g); break;
    case 4u: ramming_jet_destroyed(g); break;
    default: break;
    }
}

ROUTINE(ramming_jet_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ramming_jet_place(g); break;
    case 2u: ramming_jet_spawn_parts(g); break;
    case 4u: ramming_jet_wait_player(g); break;
    default: break;
    }
}

ROUTINE(ramming_jet_place) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    set_obj8(g, JET_ATTR, obj8(g, OBJ_ATTR));
    start_anim(g, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 0x30u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, JET_COUNT, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAMMING_JET_PLACE_HITBOX);
    set_obj16(g, JET_HOVER_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x0140u));
    set_ram16(g, START_X, obj16(g, OBJ_X));
    set_ram16(g, START_Y, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(ramming_jet_spawn_parts) {
    uint16_t part;
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    part = g->x;
    add_ram8(g, part, 1);
    set_ram8(g, part + OBJ_TYPE, 0x10u);
    set_ram8(g, part + PART_MODE, (uint8_t)(obj8(g, JET_COUNT) + 0x11u));
    set_ram8(g, part + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
    set_ram8(g, part + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, part + OBJ_STATE, 0u);
    set_ram8(g, part + OBJ_SUB_STATE, 0x0Cu);
    set_ram8(g, part + OBJ_STEP, 0u);
    set_obj16(g, JET_PARTS + (uint8_t)(obj8(g, JET_COUNT) << 1), part);
    set_ram16(g, part + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, part + OBJ_Y, obj16(g, OBJ_Y));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    add_obj8(g, JET_COUNT, 1);
    if (obj8(g, JET_COUNT) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(ramming_jet_wait_player) {
    if (!(ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x03u) || ram8(g, WRAM_PLAYER_CONTACT_KIND) != 0x33u) {
        return;
    }
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x20u));
    stop(g);
    set_obj8(g, OBJ_Y_ACCEL, 8u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, JET_CLIMBING, 1u);
    set_obj8(g, JET_FLAGS, 0u);
    set_part(g, JET_PARTS, 3u, 1u);
    set_part(g, JET_REAR_PART, 3u, 1u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    ramming_jet_place_parts(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(ramming_jet_run) {
    if (obj8(g, OBJ_SUB_STATE) < 6u) {
        ramming_jet_check_far_off_screen(g);
    } else {
        ramming_jet_check_far_from_start(g);
    }
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, JET_ATTR)));
    ramming_jet_push_player(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ramming_jet_line_up(g); break;
    case 2u: ramming_jet_ridden(g); break;
    case 4u: ramming_jet_ram(g); break;
    case 6u: ramming_jet_crash(g); break;
    default: break;
    }
    ramming_jet_carry_player(g);
    ramming_jet_take_hits(g);
    if (!g->z && g->n) {
        if (obj8(g, OBJ_SUB_STATE) == 4u) {
            set_part(g, JET_PARTS, PART_MODE, 0x0Bu);
            g->x &= 0xFFu;
            g->y &= 0xFFu;
        }
        set_obj8(g, JET_WAS_CLIMBING, 0u);
        if (obj8(g, OBJ_SUB_STATE) != 6u) {
            add_obj8(g, JET_WAS_CLIMBING, 1);
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(ramming_jet_line_up) {
    uint16_t gap;
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        stop_vertically(g);
        set_obj8(g, JET_CLIMBING, 0xFFu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    set_obj8(g, JET_WAS_CLIMBING, obj8(g, JET_CLIMBING));
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u)) {
        gap = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
        if (gap & 0x8000u) {
            gap = (uint16_t)-gap;
        }
        if (gap < 8u) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_phase(g, 4u);
            return;
        }
    }
    set_obj8(g, JET_CLIMBING, 0u);
    if (ram16(g, WRAM_PLAYER_Y) < obj16(g, OBJ_Y)) {
        add_obj8(g, JET_CLIMBING, 1);
    }
    ramming_jet_fly_vertical(g);
    turn_rear_part(g);
    ramming_jet_place_parts(g);
}

ROUTINE(ramming_jet_ridden) {
    set_obj8(g, JET_WAS_CLIMBING, obj8(g, JET_CLIMBING));
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ramming_jet_ridden_rise(g); break;
    case 2u: ramming_jet_ridden_hover(g); break;
    default: break;
    }
    collide_without_snap(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        stop_vertically(g);
    }
    turn_rear_part(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        ramming_jet_place_parts(g);
        return;
    }
    set_phase(g, 0u);
}

ROUTINE(ramming_jet_ridden_rise) {
    set_obj8(g, JET_CLIMBING, 1u);
    if (obj16(g, OBJ_Y) < obj16(g, JET_HOVER_Y)) {
        set_step(g, 2u);
        return;
    }
    move_speed_both(g);
    if (!(obj16(g, OBJ_Y_SPEED) & 0x8000u) && obj16(g, OBJ_Y_SPEED) > 0x0180u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0180u);
    }
}

ROUTINE(ramming_jet_ridden_hover) {
    set_obj8(g, JET_CLIMBING, 0u);
    if (obj16(g, OBJ_Y) >= obj16(g, JET_HOVER_Y)) {
        add_obj8(g, JET_CLIMBING, 1);
    }
    if (obj8(g, JET_CLIMBING) == 0u) {
        move_brake_y_speed_x(g);
    } else {
        move_speed_both(g);
    }
}

ROUTINE(ramming_jet_ram) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ramming_jet_ram_begin(g); break;
    case 2u: ramming_jet_ram_ignite(g); break;
    case 4u: ramming_jet_ram_dash(g); break;
    case 6u: ramming_jet_ram_recoil(g); break;
    case 8u: ramming_jet_ram_recover(g); break;
    default: break;
    }
    ramming_jet_place_parts(g);
}

ROUTINE(ramming_jet_ram_begin) {
    start_anim(g, 3u);
    set_flags(g, JET_BLADE_OUT, 0u);
    set_part(g, JET_PARTS, PART_MODE, 9u);
    set_part(g, JET_REAR_PART, PART_MODE, 0x0Fu);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_step(g, 2u);
}

ROUTINE(ramming_jet_ram_ignite) {
    if (!anim_done(g)) {
        return;
    }
    set_flags(g, JET_FIRING, 0u);
    start_anim(g, 5u);
    set_part(g, JET_REAR_PART, PART_MODE, 0x0Eu);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    stop(g);
    set_obj8(g, JET_TIMER, 0x78u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x18u);
    set_step(g, 4u);
}

static void throw_wall_chips(Game *g) {
    uint16_t chip;
    set_obj8(g, JET_COUNT, 3u);
    do {
        find_effect_slot(g);
        if (g->z) {
            chip = g->x;
            add_ram8(g, chip + OBJ_ACTIVE, 1);
            set_ram8(g, chip + OBJ_TYPE, 0x2Bu);
            set_ram8(g, chip + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
            set_ram8(g, chip + OBJ_PARAM, 0xCCu);
            set_ram16(g, chip + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x34u));
            set_ram16(g, chip + OBJ_Y, obj16(g, OBJ_Y));
        }
        add_obj8(g, JET_COUNT, -1);
    } while (obj8(g, JET_COUNT) != 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_step(g, 6u);
}

ROUTINE(ramming_jet_ram_dash) {
    add_obj8(g, JET_TIMER, -1);
    if (obj8(g, JET_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_phase(g, 0u);
        return;
    }
    move_speed_both(g);
    collide_without_snap(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x01u)) {
        if (obj16(g, OBJ_X_SPEED) > 0x0400u) {
            set_obj16(g, OBJ_X_SPEED, 0x0400u);
        }
        return;
    }
    play_sound_here(g, 0x22u);
    set_a8(g, 0x3Cu);
    start_shake_x(g);
    start_anim(g, 6u);
    if (obj8(g, OBJ_WALL_TILE) != BOOST_WALL) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
        throw_wall_chips(g);
        return;
    }
    clear_part(g, JET_PARTS);
    clear_part(g, JET_REAR_PART);
    set_obj16(g, JET_PARTS, 0u);
    set_obj16(g, JET_REAR_PART, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    set_phase(g, 6u);
}

ROUTINE(ramming_jet_ram_recoil) {
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_y_speed_x(g);
        return;
    }
    if (!anim_done(g)) {
        return;
    }
    set_flags(g, 0u, JET_FIRING);
    start_anim(g, 4u);
    set_part(g, JET_REAR_PART, PART_MODE, 0x10u);
    set_part(g, JET_PARTS, PART_MODE, 0x0Bu);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_step(g, 8u);
}

ROUTINE(ramming_jet_ram_recover) {
    if (!anim_done(g)) {
        return;
    }
    set_flags(g, 0u, JET_BLADE_OUT);
    start_anim(g, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 8u);
    stop(g);
    set_obj8(g, JET_CLIMBING, 0xFFu);
    set_phase(g, 0u);
}

static void scatter_wreckage(Game *g) {
    uint16_t piece;
    set_obj8(g, JET_COUNT, 0x10u);
    do {
        find_effect_slot(g);
        if (g->z) {
            piece = g->x;
            add_ram8(g, piece + OBJ_ACTIVE, 1);
            set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
            set_ram8(g, piece + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
            set_ram8(g, piece + OBJ_PARAM, 0xCCu);
            random(g);
            set_ram16(g, piece + OBJ_X, (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0x000Fu) - 8u + ram16(g, 0x0000u)));
            set_ram16(g, piece + OBJ_Y, ram16(g, 0x0002u));
            set_ram16(g, 0x0002u, (uint16_t)(ram16(g, 0x0002u) + 4u));
            set_ram16(g, piece + 0x0Cu, 0u);
            set_ram16(g, piece + OBJ_SUB_STATE, 0u);
            set_ram8(g, piece + OBJ_STATE, 0u);
        }
        add_obj8(g, JET_COUNT, -1);
    } while (obj8(g, JET_COUNT) != 0u);
}

ROUTINE(ramming_jet_crash) {
    uint16_t y;
    uint8_t floor;
    uint16_t entry;
    start_anim(g, 7u);
    set_flags(g, JET_WRECKED, 0u);
    set_flags(g, 0u, JET_BLADE_OUT);
    ramming_jet_spawn_debris(g);
    y = obj16(g, OBJ_Y);
    floor = y < 0x0580u ? 0u : y < 0x0680u ? 1u : 2u;
    set_obj8(g, JET_CLIMBING, floor);
    set_a8(g, floor);
    change_blocks(g);
    entry = (uint16_t)((obj16(g, JET_CLIMBING) << 2) & 0x007Fu);
    set_ram16(g, 0x0000u, rom16(g, RAMMING_JET_CRASH_DATA + entry));
    set_ram16(g, 0x0002u, rom16(g, RAMMING_JET_CRASH_DATA_2 + entry));
    scatter_wreckage(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    spawn_explosion(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_phase(g, 4u);
}

ROUTINE(ramming_jet_destroyed) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ramming_jet_destroyed_begin(g); break;
    case 2u: ramming_jet_destroyed_fall(g); break;
    case 4u: ramming_jet_leave(g); break;
    default: break;
    }
}

ROUTINE(ramming_jet_destroyed_begin) {
    set_obj8(g, JET_TIMER, 0xB4u);
    if (obj16(g, JET_REAR_PART) != 0u) {
        clear_part(g, JET_REAR_PART);
        set_obj16(g, JET_REAR_PART, 0u);
        set_obj16(g, JET_REAR_PART + 1u, 0u);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAMMING_JET_DESTROYED_BEGIN_HITBOX);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(ramming_jet_destroyed_fall) {
    uint16_t speed;
    uint8_t touch;
    move_brake_both(g);
    collide_without_snap(g);
    ramming_jet_place_parts(g);
    speed = obj16(g, OBJ_Y_SPEED);
    if ((speed & 0x8000u) && speed < 0xFA00u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 0x04u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    if (touch & 0x03u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    set_ram16(g, 0x0000u, 0xFFF8u);
    set_ram16(g, 0x0002u, 0xFFFEu);
    set_ram16(g, 0x0004u, 0x001Cu);
    set_ram16(g, 0x0006u, 0x000Cu);
    set_ram16(g, 0x0008u, 0x0007u);
    spawn_random_explosions(g);
    add_obj8(g, JET_TIMER, -1);
    if (obj8(g, JET_TIMER) != 0u) {
        set_part(g, JET_PARTS, 3u, 0u);
        if (ram8(g, WRAM_FRAME_COUNTER) & 0x01u) {
            set_part(g, JET_PARTS, 3u, 1u);
            draw_on_screen(g);
        }
        return;
    }
    ramming_jet_remove_parts(g);
    if (obj8(g, JET_WAS_CLIMBING) != 0u) {
        ramming_jet_spawn_debris(g);
    }
    set_a8(g, 0u);
    drop_random_item(g);
    remove_object(g);
}

ROUTINE(ramming_jet_leave) {
    ramming_jet_remove_parts(g);
    remove_and_respawn(g);
}

ROUTINE(ramming_jet_place_parts) {
    for (uint32_t offset = 2u;; offset -= 2u) {
        if (obj16(g, JET_PARTS + offset) != 0u) {
            reg_write16(g, part_field(g, JET_PARTS + offset, OBJ_X), obj16(g, OBJ_X));
            reg_write16(g, part_field(g, JET_PARTS + offset, OBJ_Y), obj16(g, OBJ_Y));
        }
        if (offset == 0u) {
            break;
        }
    }
}

ROUTINE(ramming_jet_push_player) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAMMING_JET_PUSH_PLAYER_HITBOX);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    ramming_jet_set_body_hitbox(g);
}

ROUTINE(ramming_jet_carry_player) {
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
        if (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x08u) {
            damage_player_knockback(g);
        }
    }
}

ROUTINE(ramming_jet_fly_vertical) {
    uint16_t speed;
    if (obj8(g, JET_CLIMBING) != 0u) {
        move_speed_both(g);
        speed = obj16(g, OBJ_Y_SPEED);
        if (!(speed & 0x8000u) && speed > 0x0300u) {
            set_obj16(g, OBJ_Y_SPEED, 0x0300u);
        }
    } else {
        move_brake_y_speed_x(g);
        speed = obj16(g, OBJ_Y_SPEED);
        if ((speed & 0x8000u) && speed <= 0xFD00u) {
            set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
        }
    }
    collide_without_snap(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        stop_vertically(g);
    }
}

ROUTINE(ramming_jet_check_far_from_start) {
    g->c = far_apart(ram16(g, START_X), obj16(g, OBJ_X), g) || far_apart(ram16(g, START_Y), obj16(g, OBJ_Y), g);
}

ROUTINE(ramming_jet_check_far_off_screen) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x40u);
    g->c = g->a >= 0x0180u;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x0200u);
        g->c = g->a >= 0x0500u;
    }
}

ROUTINE(ramming_jet_take_hits) {
    if (obj8(g, JET_FLAGS) & JET_BLADE_OUT) {
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)RAMMING_JET_TAKE_HITS_HITBOX_2);
        take_shot_hits(g);
        set_obj8(g, OBJ_WEAKNESS, 3u);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAMMING_JET_TAKE_HITS_HITBOX);
    take_shot_hits(g);
    if (g->z) {
        ramming_jet_set_body_hitbox(g);
        take_shot_hits(g);
    }
}

ROUTINE(ramming_jet_set_body_hitbox) {
    set_obj16(g, OBJ_HITBOX, (obj16(g, JET_FLAGS) & JET_WRECKED) ? (uint16_t)RAMMING_JET_DESTROYED_BEGIN_HITBOX : (uint16_t)RAMMING_JET_PLACE_HITBOX);
}

ROUTINE(ramming_jet_remove_parts) {
    if (obj16(g, JET_PARTS) != 0u) {
        clear_part(g, JET_PARTS);
    }
    if (obj16(g, JET_REAR_PART) != 0u) {
        clear_part(g, JET_REAR_PART);
    }
}

ROUTINE(ramming_jet_spawn_debris) {
    uint16_t x = g->x;
    uint16_t piece;
    uint16_t at = 0u;
    set_obj8(g, JET_COUNT, 6u);
    do {
        find_effect_slot(g);
        if (g->z) {
            piece = g->x;
            add_ram8(g, piece + OBJ_ACTIVE, 1);
            set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
            set_ram8(g, piece + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
            set_ram8(g, piece + OBJ_PARAM, rom8(g, RAMMING_JET_SPAWN_DEBRIS_PARAM + at));
            set_ram16(g, piece + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + rom16(g, RAMMING_JET_SPAWN_DEBRIS_DATA + at)));
            set_ram16(g, piece + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + rom16(g, RAMMING_JET_SPAWN_DEBRIS_DATA_2 + at)));
            set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
        }
        at = (uint16_t)(at + 5u);
        add_obj8(g, JET_COUNT, -1);
    } while (!(obj8(g, JET_COUNT) & 0x80u));
    g->x = x;
}
