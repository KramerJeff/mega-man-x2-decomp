#include "helpers.h"

#define SCRAMBLER_HOLDING 0x33u
#define SCRAMBLER_PALETTE 0x35u
#define SCRAMBLER_UNUSED 0x36u
#define SCRAMBLER_BUTTONS 0x37u
#define SCRAMBLER_STRUGGLE 0x38u
#define SCRAMBLER_PRESS_TIMER 0x39u
#define SCRAMBLER_WALLS_SEEN 0x3Au
#define STRUGGLE_LIMIT 0x14u
#define ANIM_BANK 0x2F0000u
#define PLAYER_OBJECT 0x09D8u

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void stop_speed(Game *g, uint32_t speed) {
    set_obj8(g, speed, 0u);
    set_obj8(g, speed + 1u, 0u);
}

static void remove_if_far(Game *g) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    }
}

static void limit_fall(Game *g) {
    if (!((uint16_t)(0xFB00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
}

static bool can_be_grabbed_in(uint16_t state) {
    switch (state) {
    case 0x0E02u:
    case 0x2202u:
    case 0x2402u:
    case 0x2602u:
    case 0x2802u:
    case 0x2A02u:
        return false;
    default:
        return true;
    }
}

static bool shot_apart(Game *g) {
    take_shot_hits(g);
    if (g->z) {
        return false;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    return (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
}

ROUTINE(update_scrambler) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SCRAMBLER_PALETTE)));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: scrambler_start(g); break;
    case 0x02u: scrambler_fall(g); break;
    case 0x04u: scrambler_land(g); break;
    case 0x06u: scrambler_state_6_nothing(g); break;
    case 0x08u: scrambler_face_player(g); break;
    case 0x0Au: scrambler_hop(g); break;
    case 0x0Cu: scrambler_nothing(g); break;
    case 0x0Eu: scrambler_ride_player(g); break;
    case 0x10u: scrambler_thrown(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) != 6u) {
        uint8_t player = ram8(g, WRAM_PLAYER_SUB_STATE);
        if (player == 0x58u || player == 0x42u || obj8(g, OBJ_STATE) != 0x0Eu) {
            if (shot_apart(g)) {
                spawn_explosion(g);
                set_a8(g, 2u);
                drop_random_item(g);
                remove_and_respawn(g);
                return;
            }
        }
        if (obj8(g, SCRAMBLER_HOLDING) == 0u) {
            hurt_player_on_touch(g);
        }
    }
    draw_on_screen(g);
}

ROUTINE(scrambler_start) {
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, OBJ_PARAM)));
    set_obj8(g, SCRAMBLER_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 5u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, SCRAMBLER_UNUSED, 0u);
    set_obj8(g, SCRAMBLER_WALLS_SEEN, 1u);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_START_HITBOX);
    start_anim(g, 0u);
    set_phase(g, 0u);
    scrambler_fall(g);
}

ROUTINE(scrambler_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    step_anim(g);
    scrambler_check_start_walls(g);
    if (g->z) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
            stop_speed(g, OBJ_X_SPEED);
        }
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
            start_anim(g, 2u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
    }
    limit_fall(g);
    remove_if_far(g);
    scrambler_try_grab(g);
}

ROUTINE(scrambler_land) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    step_anim(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_START_HITBOX);
        set_obj8(g, OBJ_STATE, 8u);
        start_anim(g, 0u);
    }
}

ROUTINE(scrambler_face_player) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    }
    start_anim(g, 1u);
    set_state(g, 0x0Au);
    step_anim(g);
    remove_if_far(g);
}

ROUTINE(scrambler_hop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scrambler_hop_begin(g); break;
    case 2u: scrambler_hop_crouch(g); break;
    case 4u: scrambler_hop_air(g); break;
    default: break;
    }
    step_anim(g);
    remove_if_far(g);
}

ROUTINE(scrambler_hop_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x0140u : 0xFEC0u);
    g->x = random8(g) & 2u;
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SCRAMBLER_HOP_BEGIN_Y_SPEED + g->x));
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    scrambler_hop_crouch(g);
}

ROUTINE(scrambler_hop_crouch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_HOP_CROUCH_HITBOX);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(scrambler_hop_air) {
    bool stopped = true;
    move_fall(g);
    scrambler_check_start_walls(g);
    if (g->z) {
        if (!(obj16(g, OBJ_Y_SPEED) & 0x8000u)) {
            collide_terrain(g);
            stopped = (obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u;
        }
        if (stopped) {
            stop_speed(g, OBJ_Y_SPEED);
            set_state(g, 2u);
        }
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        }
    }
    scrambler_try_grab(g);
}

ROUTINE(scrambler_nothing) {
    (void)g;
}

static uint16_t anchor_offset(Game *g, uint32_t table) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, table + g->y);
}

static bool still_held(Game *g) {
    if (obj8(g, SCRAMBLER_STRUGGLE) >= STRUGGLE_LIMIT) {
        return false;
    }
    if ((ram8(g, WRAM_PLAYER_PAD_LAST + 1u) & 0x0Fu) == 0u &&
        (ram8(g, WRAM_PLAYER_PAD_PRESSED_COPY + 1u) & 0x0Fu) != 0u) {
        add_obj8(g, SCRAMBLER_STRUGGLE, 2);
    }
    if (ram16(g, WRAM_PLAYER_PAD_PRESSED_COPY) & 0xC0F0u) {
        add_obj16(g, SCRAMBLER_STRUGGLE, 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (!can_be_grabbed_in(ram16(g, WRAM_PLAYER_STATE))) {
        return false;
    }
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return false;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    return (uint8_t)g->a != 0x12u;
}

ROUTINE(scrambler_ride_player) {
    uint16_t step;
    uint16_t across;
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scrambler_grab(g); break;
    case 2u: scrambler_press_buttons(g); break;
    default: break;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    step = ram16(g, WRAM_PLAYER_ANIM_STEP);
    g->y = (uint8_t)(mem8(g, ANIM_BANK + step + 2u) * 2u);
    across = anchor_offset(g, SCRAMBLER_RIDE_PLAYER_DATA);
    if (ram8(g, WRAM_PLAYER_ATTR) & 0x40u) {
        across = (uint16_t)-across;
    }
    set_ram16(g, 0x0000u, across);
    add_obj16(g, OBJ_X, across);
    add_obj16(g, OBJ_Y, anchor_offset(g, SCRAMBLER_RIDE_PLAYER_DATA_2));
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x40u) | obj8(g, OBJ_ATTR)));
    step_anim(g);
    if (!still_held(g)) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_state(g, 0x10u);
    }
}

ROUTINE(scrambler_grab) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(scrambler_press_buttons) {
    uint16_t buttons;
    g->x = obj8(g, SCRAMBLER_BUTTONS);
    buttons = rom16(g, SCRAMBLER_PRESS_BUTTONS_DATA + g->x);
    set_ram16(g, WRAM_PLAYER_SCENE_PAD_HELD,
              (uint16_t)(ram16(g, WRAM_PLAYER_SCENE_PAD_HELD) | buttons));
    set_ram16(g, WRAM_PLAYER_SCENE_PAD_PRESSED,
              (uint16_t)(ram16(g, WRAM_PLAYER_SCENE_PAD_PRESSED) | buttons));
    if (buttons == 0x4000u) {
        set_ram16(g, WRAM_PLAYER_SCENE_PAD_HELD,
                  (uint16_t)(ram16(g, WRAM_PLAYER_SCENE_PAD_HELD) & ~buttons));
        return;
    }
    if (obj16(g, SCRAMBLER_PRESS_TIMER) & 7u) {
        set_ram16(g, WRAM_PLAYER_SCENE_PAD_PRESSED,
                  (uint16_t)(ram16(g, WRAM_PLAYER_SCENE_PAD_PRESSED) & ~buttons));
    }
    add_obj8(g, SCRAMBLER_PRESS_TIMER, 1);
}

ROUTINE(scrambler_thrown) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scrambler_thrown_begin(g); break;
    case 2u: scrambler_leap_off(g); break;
    case 4u: scrambler_thrown_fall(g); break;
    case 6u: scrambler_thrown_land(g); break;
    default: break;
    }
    step_anim(g);
    remove_if_far(g);
}

ROUTINE(scrambler_thrown_begin) {
    set_ram16(g, WRAM_PLAYER_SCENE_PAD_HELD, 0u);
    set_ram16(g, WRAM_PLAYER_SCENE_PAD_PRESSED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_HOP_CROUCH_HITBOX);
    set_obj8(g, SCRAMBLER_WALLS_SEEN, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    set_phase(g, 2u);
    scrambler_leap_off(g);
}

ROUTINE(scrambler_leap_off) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scrambler_leap_begin(g); break;
    case 2u: scrambler_leap_crouch(g); break;
    case 4u: scrambler_leap_wait(g); break;
    case 6u: scrambler_leap_air(g); break;
    default: break;
    }
}

ROUTINE(scrambler_leap_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) ? 0x0140u : 0xFEC0u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SCRAMBLER_LEAP_BEGIN_Y_SPEED));
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 1u);
    scrambler_leap_crouch(g);
}

ROUTINE(scrambler_leap_crouch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_HOP_CROUCH_HITBOX);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(scrambler_leap_wait) {
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(scrambler_leap_air) {
    move_fall(g);
    scrambler_check_start_walls(g);
    if (g->z) {
        collide_terrain(g);
        if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 8u)) {
            if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
                stop_speed(g, OBJ_Y_SPEED);
                set_state(g, 2u);
                return;
            }
            if (!(obj16(g, OBJ_Y_SPEED) & 0x8000u)) {
                return;
            }
        }
    }
    stop_speed(g, OBJ_Y_SPEED);
    set_phase(g, 4u);
}

ROUTINE(scrambler_thrown_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    scrambler_check_start_walls(g);
    if (g->z) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
            start_anim(g, 2u);
            set_phase(g, 6u);
        }
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        stop_speed(g, OBJ_Y_SPEED);
        set_state(g, 2u);
        return;
    }
    limit_fall(g);
}

ROUTINE(scrambler_thrown_land) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAMBLER_START_HITBOX);
        set_obj8(g, SCRAMBLER_HOLDING, 0u);
        set_phase(g, 2u);
        start_anim(g, 0u);
    }
}

ROUTINE(scrambler_state_6_nothing) {
    (void)g;
}

ROUTINE(scrambler_check_start_walls) {
    if (obj8(g, SCRAMBLER_WALLS_SEEN) == 1u) {
        g->z = true;
        return;
    }
    collide_terrain_walls(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) {
        g->z = false;
        return;
    }
    add_obj8(g, SCRAMBLER_WALLS_SEEN, 1);
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(scrambler_try_grab_random) {
    set_obj8(g, SCRAMBLER_HOLDING, (uint8_t)g->a);
    if (random8(g) & obj8(g, SCRAMBLER_HOLDING)) {
        scrambler_try_grab(g);
    } else {
        set_obj8(g, SCRAMBLER_HOLDING, 0u);
    }
}

static bool grab(Game *g) {
    uint8_t health;
    if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        return false;
    }
    g->x = PLAYER_OBJECT;
    health = ram8(g, PLAYER_OBJECT + OBJ_HEALTH);
    set_ram8(g, 0x0000u, health);
    if ((health & 0x7Fu) == 0u || !can_be_grabbed_in(ram16(g, PLAYER_OBJECT + OBJ_STATE))) {
        return false;
    }
    check_overlap(g);
    g->x &= 0xFFu;
    if (!g->c) {
        return false;
    }
    set_obj8(g, SCRAMBLER_BUTTONS, random8(g) & 6u);
    set_obj8(g, OBJ_LAYER, 0xFFu);
    set_obj8(g, SCRAMBLER_STRUGGLE, 0u);
    start_anim(g, 7u);
    set_state(g, 0x0Eu);
    set_obj8(g, SCRAMBLER_HOLDING, 1u);
    return true;
}

ROUTINE(scrambler_try_grab) {
    if (!grab(g)) {
        set_obj8(g, SCRAMBLER_HOLDING, 0u);
    }
}

ROUTINE(check_x_speed_small) {
    uint8_t high = obj8(g, OBJ_X_SPEED + 1u);
    set_a8(g, high);
    g->z = high == 0u || high == 1u || high == 0xFEu;
}
