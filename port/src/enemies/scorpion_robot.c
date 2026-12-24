#include "helpers.h"

#define SCORPION_TIMER 0x33u
#define SCORPION_PALETTE 0x34u
#define SCORPION_LINK 0x35u
#define SHOT_OWNER 0x38u
#define MIRRORED_BIT 0x4000u
#define BODY_TYPE 0x5Bu
#define BODY_WAIT 0x1Eu

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool frame_marked(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & MIRRORED_BIT) != 0u;
}

static void restore_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SCORPION_PALETTE)));
}

static void take_hits(Game *g) {
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
        }
    }
}

static void set_up(Game *g, uint8_t health, uint8_t damage, uint8_t weakness) {
    set_obj8(g, OBJ_HEALTH, health);
    set_obj8(g, OBJ_DAMAGE, damage);
    set_obj8(g, OBJ_WEAKNESS, weakness);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
}

ROUTINE(update_scorpion_robot) {
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    switch (g->x) {
    case 0u: scorpion_body(g); break;
    case 2u: scorpion_tail(g); break;
    default: break;
    }
}

ROUTINE(scorpion_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scorpion_body_start(g); break;
    case 2u: scorpion_body_run(g); break;
    case 4u: scorpion_body_explode(g); break;
    default: break;
    }
}

ROUTINE(scorpion_body_start) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_PARAM) & 0xF0u) | obj8(g, OBJ_ATTR)));
    set_obj8(g, SCORPION_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_up(g, 0x30u, 4u, 3u);
    set_obj8(g, SCORPION_LINK, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCORPION_BODY_START_HITBOX);
    start_anim(g, 0u);
    set_obj8(g, SCORPION_TIMER, BODY_WAIT);
    set_step(g, 0u);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t tail = g->x;
        add_ram8(g, tail + OBJ_ACTIVE, 1);
        set_ram8(g, tail + OBJ_TYPE, BODY_TYPE);
        set_ram8(g, tail + OBJ_PARAM, 2u);
        set_ram8(g, tail + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, tail + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, tail + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, tail + SCORPION_LINK, g->dp);
    }
    scorpion_body_run(g);
}

ROUTINE(scorpion_body_run) {
    restore_palette(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scorpion_choose(g); break;
    case 2u: scorpion_shoot(g); break;
    case 4u: scorpion_big_shoot(g); break;
    case 6u: scorpion_wait_for_tail(g); break;
    default: break;
    }
    take_hits(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(scorpion_choose) {
    uint8_t phase;
    add_obj8(g, SCORPION_TIMER, -1);
    if (obj8(g, SCORPION_TIMER) != 0u) {
        return;
    }
    set_obj8(g, SCORPION_TIMER, BODY_WAIT);
    is_facing_player(g);
    if (!g->c) {
        return;
    }
    if (obj8(g, SCORPION_LINK) != 0u) {
        phase = 4u;
    } else {
        uint16_t gap;
        set_ram16(g, 0x0000u, 0u);
        gap = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        if (gap & 0x8000u) {
            gap = (uint16_t)-gap;
        }
        if ((uint16_t)(gap - 0x0096u) & 0x8000u) {
            set_ram8(g, 0x0000u, 0x10u);
        }
        g->x = (uint8_t)((random8(g) & 0x0Fu) + ram8(g, 0x0000u));
        phase = rom8(g, SCORPION_CHOOSE_SUB_STATE + g->x);
    }
    set_phase(g, phase);
}

static void fire_from_body(Game *g, uint16_t ahead, uint8_t kind) {
    uint16_t shot;
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x29u);
    set_ram8(g, shot + OBJ_PARAM, kind);
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    if (mirrored(g)) {
        ahead = (uint16_t)-ahead;
    }
    set_ram16(g, shot + OBJ_X, (uint16_t)(ahead + obj16(g, OBJ_X)));
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFF4u));
    set_ram16(g, shot + SHOT_OWNER, g->dp);
}

ROUTINE(scorpion_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scorpion_shoot_start(g); break;
    case 2u: scorpion_shoot_first(g); break;
    case 4u: scorpion_shoot_second(g); break;
    default: break;
    }
}

ROUTINE(scorpion_shoot_start) {
    set_step(g, 2u);
    start_anim(g, 1u);
    scorpion_shoot_first(g);
}

ROUTINE(scorpion_shoot_first) {
    if (frame_marked(g)) {
        set_step(g, 4u);
        start_anim(g, 0u);
        set_obj8(g, SCORPION_TIMER, 0x3Cu);
        fire_from_body(g, 0xFFEAu, 0u);
    }
    step_anim(g);
}

ROUTINE(scorpion_shoot_second) {
    add_obj8(g, SCORPION_TIMER, -1);
    if (obj8(g, SCORPION_TIMER) == 0u) {
        set_phase(g, 0u);
        start_anim(g, 0u);
        set_obj8(g, SCORPION_TIMER, BODY_WAIT);
        fire_from_body(g, 0xFFF6u, 0u);
    }
    step_anim(g);
}

ROUTINE(scorpion_big_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scorpion_big_shoot_start(g); break;
    case 2u: scorpion_big_shoot_open(g); break;
    case 4u: scorpion_big_shoot_first(g); break;
    case 6u: scorpion_big_shoot_second(g); break;
    case 8u: scorpion_big_shoot_end(g); break;
    default: break;
    }
}

ROUTINE(scorpion_big_shoot_start) {
    set_step(g, 2u);
    start_anim(g, 1u);
    scorpion_big_shoot_open(g);
}

ROUTINE(scorpion_big_shoot_open) {
    if (frame_marked(g)) {
        set_step(g, 4u);
        start_anim(g, 5u);
    }
    step_anim(g);
}

ROUTINE(scorpion_big_shoot_first) {
    if (frame_marked(g)) {
        set_step(g, 6u);
        start_anim(g, 6u);
        set_obj8(g, SCORPION_TIMER, 0x3Cu);
        fire_from_body(g, 0xFFEAu, 2u);
    }
    step_anim(g);
}

ROUTINE(scorpion_big_shoot_second) {
    add_obj8(g, SCORPION_TIMER, -1);
    if (obj8(g, SCORPION_TIMER) == 0u) {
        set_step(g, 8u);
        set_obj8(g, SCORPION_TIMER, BODY_WAIT);
        fire_from_body(g, 0xFFF6u, 2u);
    }
    step_anim(g);
}

ROUTINE(scorpion_big_shoot_end) {
    add_obj8(g, SCORPION_TIMER, -1);
    if (obj8(g, SCORPION_TIMER) == 0u) {
        set_phase(g, 0u);
        set_obj8(g, SCORPION_TIMER, BODY_WAIT);
    }
    step_anim(g);
}

ROUTINE(scorpion_wait_for_tail) {
    if (obj8(g, SCORPION_LINK) != 0u) {
        set_phase(g, 0u);
        set_obj8(g, SCORPION_TIMER, BODY_WAIT);
    }
}

ROUTINE(scorpion_body_explode) {
    spawn_explosion(g);
    for (uint32_t i = 0u; i < 10u; i++) {
        g->y = (uint8_t)(0x18u + i / 2u);
        scorpion_spawn_body_debris(g);
    }
    set_a8(g, 4u);
    drop_random_item(g);
    remove_object(g);
}

ROUTINE(scorpion_tail) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scorpion_tail_start(g); break;
    case 2u: scorpion_tail_run(g); break;
    case 4u: scorpion_tail_explode(g); break;
    default: break;
    }
}

ROUTINE(scorpion_tail_start) {
    set_obj8(g, SCORPION_TIMER, obj8(g, OBJ_ATTR));
    init_object(g);
    set_obj8(g, OBJ_ATTR, obj8(g, SCORPION_TIMER));
    set_obj8(g, SCORPION_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_up(g, 0x18u, 2u, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCORPION_TAIL_START_HITBOX);
    start_anim(g, 0x0Bu);
    set_step(g, 0u);
    scorpion_tail_run(g);
}

static uint8_t body8(Game *g, uint32_t field) {
    return mem8(g, ((uint32_t)g->db << 16) + obj16(g, SCORPION_LINK) + field);
}

ROUTINE(scorpion_tail_run) {
    restore_palette(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scorpion_tail_wait(g); break;
    case 2u: scorpion_tail_attack(g); break;
    default: break;
    }
    if (body8(g, OBJ_ACTIVE) == 0u) {
        remove_object(g);
        return;
    }
    if (body8(g, OBJ_TYPE) != BODY_TYPE || (body8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    take_hits(g);
    draw_on_screen(g);
}

ROUTINE(scorpion_tail_wait) {
    if (body8(g, OBJ_SUB_STATE) == 6u) {
        set_phase(g, 2u);
    }
    step_anim(g);
}

ROUTINE(scorpion_tail_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scorpion_tail_raise(g); break;
    case 2u: scorpion_tail_aim(g); break;
    case 4u: scorpion_tail_shoot_level(g); break;
    case 6u: scorpion_tail_shoot_at_player(g); break;
    case 8u: scorpion_tail_attack_end(g); break;
    default: break;
    }
}

ROUTINE(scorpion_tail_raise) {
    set_step(g, 2u);
    start_anim(g, 0x0Du);
    scorpion_tail_aim(g);
}

ROUTINE(scorpion_tail_aim) {
    if (frame_marked(g)) {
        uint16_t gap;
        set_step(g, 4u);
        gap = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        if (gap & 0x8000u) {
            gap = (uint16_t)-gap;
        }
        if ((uint16_t)(gap - 0x0040u) & 0x8000u) {
            set_step(g, 4u);
            start_anim(g, 0x0Eu);
        } else {
            set_step(g, 6u);
            start_anim(g, 0x0Fu);
        }
    }
    step_anim(g);
}

static void set_up_tail_shot(Game *g, uint16_t shot) {
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x29u);
    set_ram8(g, shot + OBJ_PARAM, 4u);
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
}

ROUTINE(scorpion_tail_shoot_level) {
    if (frame_marked(g)) {
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t shot = g->x;
            bool back;
            set_up_tail_shot(g, shot);
            back = mirrored(g);
            set_ram16(g, shot + OBJ_X_SPEED, back ? 0x0400u : 0xFC00u);
            set_ram16(g, shot + OBJ_Y_SPEED, 0u);
            g->y = back ? 0xFFF9u : 0x0007u;
            set_ram16(g, shot + OBJ_X, (uint16_t)(g->y + obj16(g, OBJ_X)));
            set_ram16(g, shot + OBJ_Y, (uint16_t)(0xFFD4u + obj16(g, OBJ_Y)));
        }
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_step(g, 8u);
        start_anim(g, 0x0Bu);
    }
    step_anim(g);
}

ROUTINE(scorpion_tail_shoot_at_player) {
    if (frame_marked(g)) {
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t shot = g->x;
            set_up_tail_shot(g, shot);
            set_ram16(g, 0x0000u, ram16(g, WRAM_PLAYER_X));
            set_ram16(g, 0x0002u, ram16(g, WRAM_PLAYER_Y));
            g->y = mirrored(g) ? 0xFFF6u : 0x000Au;
            set_ram16(g, shot + OBJ_X, (uint16_t)(g->y + obj16(g, OBJ_X)));
            set_ram16(g, 0x0004u, (uint16_t)(g->y + obj16(g, OBJ_X)));
            set_ram16(g, shot + OBJ_Y, (uint16_t)(0xFFCDu + obj16(g, OBJ_Y)));
            set_ram16(g, 0x0006u, (uint16_t)(0xFFCDu + obj16(g, OBJ_Y)));
            set_ram16(g, 0x0008u, 0x0580u);
            aim_lob(g);
            g->x = shot;
            set_ram16(g, shot + OBJ_X_SPEED, ram16(g, 0x0000u));
            set_ram16(g, shot + OBJ_Y_SPEED, ram16(g, 0x0002u));
            play_sound_here(g, 0x13u);
        }
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_step(g, 8u);
        start_anim(g, 0x0Cu);
    }
    step_anim(g);
}

ROUTINE(scorpion_tail_attack_end) {
    uint16_t body = obj16(g, SCORPION_LINK);
    set_ram8(g, (uint16_t)(body + SCORPION_TIMER), BODY_WAIT);
    set_ram8(g, (uint16_t)(body + OBJ_SUB_STATE), 0u);
    set_ram8(g, (uint16_t)(body + OBJ_STEP), 0u);
    g->x = (uint8_t)body;
    set_phase(g, 0u);
}

ROUTINE(scorpion_tail_explode) {
    uint16_t body = obj16(g, SCORPION_LINK);
    add_ram8(g, (uint16_t)(body + SCORPION_LINK), 1);
    g->x = (uint8_t)body;
    play_sound_centred(g, 0x23u);
    for (uint32_t i = 0u; i < 5u; i++) {
        g->y = i < 4u ? 0x16u : 0x17u;
        scorpion_spawn_tail_debris(g);
    }
    remove_object(g);
}

static void set_up_debris(Game *g, uint16_t piece) {
    add_ram8(g, piece + OBJ_ACTIVE, 1);
    set_ram8(g, piece + OBJ_TYPE, 0x37u);
    set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, piece + OBJ_PARAM, (uint8_t)(g->y | 0x80u));
    set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
}

ROUTINE(scorpion_spawn_body_debris) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t piece = g->x;
        set_up_debris(g, piece);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(scorpion_spawn_tail_debris) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t piece = g->x;
        set_up_debris(g, piece);
        set_ram16(g, piece + OBJ_X, (uint16_t)((mirrored(g) ? 0xFFF0u : 0x0010u) + obj16(g, OBJ_X)));
        set_ram16(g, piece + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFFE3u));
    }
    g->x &= 0xFFu;
}
