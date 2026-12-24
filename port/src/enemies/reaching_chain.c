#include "helpers.h"

#define CHAIN_PARENT_LINK 0x33u
#define CHAIN_LINK_ANGLE 0x34u
#define CHAIN_ANCHOR_X 0x35u
#define CHAIN_ANCHOR_Y 0x37u
#define CHAIN_ATTR_BITS 0x39u
#define CHAIN_PARENT 0x3Au
#define CHAIN_TIMER 0x3Cu
#define CHAIN_FALLEN 0x3Du
#define CHAIN_TURN_SPEED 0x3Eu
#define LINK_COUNT WRAM_BOSS_VARS
#define CHAIN_DEAD (WRAM_BOSS_VARS + 1u)
#define CHAIN_HITS (WRAM_BOSS_VARS + 2u)
#define CHAIN_AIM (WRAM_BOSS_VARS + 3u)
#define CHAIN_ANGLES (WRAM_BOSS_VARS + 5u)
#define NEWEST_ANGLE (WRAM_BOSS_VARS + 36u)
#define LINK_TOTAL 7u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static uint16_t sign_extend(uint8_t value) {
    return (uint16_t)(int16_t)(int8_t)value;
}

ROUTINE(update_reaching_chain) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, CHAIN_ATTR_BITS)));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: reaching_chain_start(g); break;
    case 2u: reaching_chain_run(g); break;
    case 4u: reaching_chain_die(g); break;
    default: break;
    }
}

ROUTINE(reaching_chain_start) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_ram8(g, LINK_COUNT, 0u);
        set_ram8(g, CHAIN_DEAD, 0u);
        set_ram8(g, CHAIN_HITS, 0u);
        set_obj16(g, CHAIN_PARENT, 0u);
        set_obj16(g, CHAIN_TURN_SPEED, 0u);
        reaching_chain_reset_angles(g);
        set_obj16(g, CHAIN_ANCHOR_X, obj16(g, OBJ_X));
        set_obj16(g, CHAIN_ANCHOR_Y, obj16(g, OBJ_Y));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)REACHING_CHAIN_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    init_object(g);
    set_obj8(g, OBJ_SPRITE_SET, 7u);
    start_anim(g, 1u);
    set_obj8(g, OBJ_X_ACCEL, 0x10u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    reaching_chain_place(g);
    set_obj8(g, OBJ_ATTR, 0x24u);
    set_obj8(g, CHAIN_ATTR_BITS, 0x24u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, CHAIN_PARENT_LINK, 0u);
    set_obj8(g, CHAIN_FALLEN, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

static void start_dying(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(reaching_chain_run) {
    if (ram8(g, CHAIN_DEAD) != 0u) {
        start_dying(g);
        return;
    }
    if (obj8(g, OBJ_PARAM) == 0u) {
        if (ram8(g, CHAIN_HITS) >= 0x20u) {
            set_ram8(g, CHAIN_DEAD, 1u);
            start_dying(g);
            return;
        }
        check_far_off_screen(g);
        if (g->c) {
            set_obj8(g, CHAIN_TIMER, 0u);
            set_ram8(g, CHAIN_DEAD, 0xFFu);
            start_dying(g);
            return;
        }
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: reaching_chain_appear(g); break;
    case 2u: reaching_chain_add_link(g); break;
    case 4u: reaching_chain_bend(g); break;
    default: break;
    }
    step_anim(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        take_shot_hits(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            add_ram8(g, CHAIN_HITS, 1);
        }
    }
    hurt_player_on_touch(g);
}

ROUTINE(reaching_chain_appear) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_phase(g, 2u);
        return;
    }
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: reaching_chain_appear_begin(g); break;
    case 2u: reaching_chain_appear_move(g); break;
    default: break;
    }
}

ROUTINE(reaching_chain_appear_begin) {
    set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_X, obj16(g, CHAIN_ANCHOR_X));
    set_obj16(g, OBJ_Y, obj16(g, CHAIN_ANCHOR_Y));
    set_obj8(g, CHAIN_TIMER, 0x16u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(reaching_chain_appear_move) {
    if (obj8(g, CHAIN_TIMER) != 0u) {
        add_obj8(g, CHAIN_TIMER, -1);
        move_object_y(g);
        return;
    }
    set_ram8(g, CHAIN_AIM, 0x10u);
    set_obj8(g, OBJ_X_ACCEL, 0x10u);
    set_phase(g, 2u);
}

ROUTINE(reaching_chain_add_link) {
    uint16_t link;
    uint8_t count;
    if (obj8(g, CHAIN_PARENT_LINK) == 0u && ram8(g, LINK_COUNT) < LINK_TOTAL) {
        find_enemy_slot(g);
        if (g->z) {
            link = g->x;
            set_obj8(g, CHAIN_PARENT_LINK, 1u);
            set_ram8(g, link + OBJ_TYPE, 1u);
            set_ram8(g, link + OBJ_ACTIVE, 1u);
            set_ram8(g, link + OBJ_X_ACCEL, 0x10u);
            set_ram16(g, link + CHAIN_PARENT, g->dp);
            set_ram16(g, link + CHAIN_ANCHOR_X, obj16(g, OBJ_X));
            set_ram16(g, link + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, link + CHAIN_ANCHOR_Y, obj16(g, OBJ_Y));
            set_ram16(g, link + OBJ_Y, obj16(g, OBJ_Y));
            set_ram8(g, link + OBJ_PARAM, 1u);
            add_ram8(g, LINK_COUNT, 1);
            count = ram8(g, LINK_COUNT);
            if (count == LINK_TOTAL) {
                set_ram8(g, link + OBJ_PARAM, 0xFFu);
            }
            set_ram8(g, link + CHAIN_LINK_ANGLE, (uint8_t)(count * 4u));
            set_ram8(g, link + OBJ_STATE, 0u);
            return;
        }
    }
    set_phase(g, 4u);
}

static void steer_tip(Game *g) {
    uint16_t speed;
    uint8_t turn;
    direction_to_player(g);
    set_ram8(g, CHAIN_AIM, (uint8_t)g->a);
    turn = (uint8_t)(((uint8_t)g->a - obj8(g, OBJ_X_ACCEL)) & 0x1Fu);
    speed = (uint16_t)(obj16(g, CHAIN_TURN_SPEED) + (turn < 0x10u ? 0x0040 : -0x0040));
    if (speed & 0x8000u) {
        if (speed < 0xFF00u) {
            speed = 0xFF00u;
        }
    } else if (speed >= 0x0100u) {
        speed = 0x0100u;
    }
    set_obj16(g, CHAIN_TURN_SPEED, speed);
    add_obj16(g, OBJ_Y_ACCEL, speed);
}

ROUTINE(reaching_chain_bend) {
    uint8_t kind = obj8(g, OBJ_PARAM);
    uint32_t parent;
    if (kind == 0u) {
        return;
    }
    if (kind & 0x80u) {
        set_ram8(g, NEWEST_ANGLE, obj8(g, OBJ_X_ACCEL));
        reaching_chain_shift_angles(g);
        if ((ram8(g, WRAM_MISSED_FRAMES) & 3u) == 0u) {
            steer_tip(g);
        }
    } else {
        set_obj8(g, OBJ_X_ACCEL, ram8(g, CHAIN_ANGLES + obj8(g, CHAIN_LINK_ANGLE)));
    }
    parent = ((uint32_t)g->db << 16) + obj16(g, CHAIN_PARENT);
    set_obj16(g, CHAIN_ANCHOR_X, mem16(g, parent + OBJ_X));
    set_obj16(g, CHAIN_ANCHOR_Y, mem16(g, parent + OBJ_Y));
    reaching_chain_place(g);
}

ROUTINE(reaching_chain_die) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: reaching_chain_die_begin(g); break;
    case 2u: reaching_chain_die_wait(g); break;
    case 4u: reaching_chain_die_end(g); break;
    default: break;
    }
}

ROUTINE(reaching_chain_die_begin) {
    if (ram8(g, CHAIN_DEAD) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if (obj8(g, OBJ_PARAM) != 0u) {
        uint16_t parent = obj16(g, CHAIN_PARENT);
        if (mem8(g, ((uint32_t)g->db << 16) + parent + CHAIN_FALLEN) == 0u) {
            g->x = (uint8_t)parent;
            draw_on_screen(g);
            return;
        }
    }
    spawn_explosion(g);
    set_obj8(g, CHAIN_TIMER, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(reaching_chain_die_wait) {
    add_obj8(g, CHAIN_TIMER, -1);
    if (obj8(g, CHAIN_TIMER) == 0u) {
        set_obj8(g, CHAIN_FALLEN, 1u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(reaching_chain_die_end) {
    remove_and_respawn(g);
}

ROUTINE(reaching_chain_place) {
    uint8_t angle = (uint8_t)((obj8(g, OBJ_X_ACCEL) * 2u) & 0x3Eu);
    uint16_t across = sign_extend(rom8(g, REACHING_CHAIN_PLACE_DATA + angle));
    uint16_t down;
    set_obj16(g, OBJ_X, (uint16_t)(across + obj16(g, CHAIN_ANCHOR_X)));
    down = sign_extend(rom8(g, REACHING_CHAIN_PLACE_DATA_2 + angle));
    set_obj16(g, OBJ_Y, (uint16_t)(down + obj16(g, CHAIN_ANCHOR_Y)));
}

ROUTINE(reaching_chain_shift_angles) {
    for (uint32_t i = 0u; i < 0x1Fu; i++) {
        set_ram8(g, CHAIN_ANGLES + i, ram8(g, CHAIN_ANGLES + 1u + i));
    }
}

ROUTINE(reaching_chain_reset_angles) {
    for (int i = 0x1F; i >= 0; i--) {
        set_ram8(g, CHAIN_ANGLES + (uint32_t)i, 0x10u);
    }
}
