#include "helpers.h"

#define CLAW_ARM 0x33u
#define CLAW_ANGLE 0x35u
#define CLAW_TIMER 0x39u
#define CLAW_ATTR 0x3Au
#define CLAW_FATE 0x3Bu
#define ARM_ANGLE_WANTED (WRAM_BOSS_VARS + 11u)
#define ARM_PHASE (WRAM_BOSS_VARS + 19u)
#define CLAW_READY (WRAM_BOSS_VARS + 20u)
#define ARM_HOME_X (WRAM_BOSS_VARS + 21u)
#define CLAW_LAST_X (WRAM_BOSS_VARS + 23u)
#define ARM_WAIT (WRAM_BOSS_VARS + 25u)
#define CLAW_TARGET (WRAM_BOSS_VARS + 26u)
#define CLAW_HOLDING (WRAM_BOSS_VARS + 28u)
#define PLAYER_SLOT 0x09D8u
#define REST_ANGLE 0x20u
#define CATCH_REACH 0x30u
#define ARM_DROPPED_BY_CLAW 0x1Du

static uint32_t slot_field(uint16_t slot, uint32_t field) {
    return 0x060000u + slot + field;
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t gap = (uint16_t)(from - to);
    return (gap & 0x8000u) ? (uint16_t)-gap : gap;
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static uint16_t signed8(uint8_t value) {
    return (uint16_t)(int16_t)(int8_t)value;
}

ROUTINE(update_mecha_arm_claw) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mecha_arm_claw_start(g); break;
    case 2u: mecha_arm_claw_run(g); break;
    case 4u: mecha_arm_claw_destroyed(g); break;
    default: break;
    }
}

ROUTINE(mecha_arm_claw_start) {
    uint16_t arm;
    init_object(g);
    set_obj8(g, CLAW_ATTR, obj8(g, OBJ_ATTR));
    start_anim(g, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_HEALTH, 0xFFu);
        set_obj8(g, OBJ_WEAKNESS, 0u);
    }
    set_obj8(g, CLAW_ANGLE, REST_ANGLE);
    set_ram8(g, CLAW_READY, 0u);
    set_obj8(g, CLAW_TIMER, 3u);
    arm = obj16(g, CLAW_ARM);
    set_obj16(g, OBJ_X, mem16(g, slot_field(arm, OBJ_X)));
    set_obj16(g, OBJ_Y, mem16(g, slot_field(arm, OBJ_Y)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)MECHA_ARM_CLAW_START_HITBOX);
    set_ram16(g, CLAW_TARGET, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, CLAW_HOLDING, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(mecha_arm_claw_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, CLAW_ATTR)));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mecha_arm_claw_search(g); break;
    case 2u: mecha_arm_claw_grab(g); break;
    case 4u: mecha_arm_claw_carry(g); break;
    case 6u: mecha_arm_claw_let_go(g); break;
    default: break;
    }
    check_far_off_screen(g);
    if (g->c) {
        set_phase(g, 4u);
        set_obj8(g, CLAW_FATE, 0xFFu);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    mecha_arm_claw_place(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        step_anim(g);
    }
    mecha_arm_claw_check_catch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, CLAW_FATE, 1u);
            set_phase(g, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        if (obj8(g, OBJ_PARAM) == 0u) {
            play_sound_here(g, 0x2Au);
        }
    }
    set_ram16(g, CLAW_LAST_X, obj16(g, OBJ_X));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    draw_on_screen(g);
}

ROUTINE(mecha_arm_claw_search) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 0u);
    }
    if (ram8(g, CLAW_READY) != 0u && obj8(g, CLAW_ANGLE) == REST_ANGLE) {
        mecha_arm_claw_find_target(g);
        if (g->z) {
            start_anim(g, 1u);
            set_ram8(g, ARM_PHASE, 4u);
            set_phase(g, 2u);
            return;
        }
    }
    add_obj8(g, CLAW_TIMER, -1);
    if (obj8(g, CLAW_TIMER) != 0u) {
        return;
    }
    set_obj8(g, CLAW_TIMER, 3u);
    if (obj8(g, CLAW_ANGLE) != REST_ANGLE) {
        mecha_arm_claw_swing(g);
        return;
    }
    set_ram8(g, CLAW_READY, 1u);
}

ROUTINE(mecha_arm_claw_grab) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    mecha_arm_claw_find_target(g);
    if (!g->z) {
        start_anim(g, 0u);
        set_phase(g, 0u);
        set_ram8(g, ARM_PHASE, 2u);
        return;
    }
    mecha_arm_claw_check_catch(g);
    if (ram8(g, CLAW_HOLDING) == 0u) {
        mecha_arm_claw_swing(g);
        return;
    }
    play_sound_here(g, 0x73u);
    start_anim(g, 2u);
    set_ram8(g, ARM_WAIT, 0x32u);
    set_ram8(g, ARM_PHASE, 6u);
    set_phase(g, 4u);
}

ROUTINE(mecha_arm_claw_carry) {
    if (ram8(g, ARM_WAIT) != 0u) {
        mecha_arm_claw_hold_target(g);
        return;
    }
    if (distance(obj16(g, OBJ_X), ram16(g, ARM_HOME_X)) >= 0x18u) {
        mecha_arm_claw_hold_target(g);
        mecha_arm_claw_swing(g);
        return;
    }
    set_ram8(g, CLAW_HOLDING, 0u);
    set_phase(g, 6u);
}

ROUTINE(mecha_arm_claw_let_go) {
    mecha_arm_claw_hold_target(g);
    mecha_arm_claw_swing(g);
    if (ram16(g, CLAW_TARGET) == PLAYER_SLOT) {
        if (obj8(g, OBJ_PARAM) == 0u) {
            set_ram16(g, WRAM_PLAYER_X_SPEED, 0u);
            set_ram16(g, WRAM_PLAYER_Y_SPEED, 0u);
            player_release_grab(g);
        } else {
            set_ram8(g, WRAM_PLAYER_DAMAGE, 4u);
            damage_player_knockback(g);
        }
    }
    set_ram16(g, CLAW_TARGET, 0u);
    start_anim(g, 1u);
    set_obj8(g, CLAW_TIMER, 3u);
    set_ram8(g, ARM_PHASE, 2u);
    set_phase(g, 0u);
}

ROUTINE(mecha_arm_claw_destroyed) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mecha_arm_claw_explode(g); break;
    case 2u: mecha_arm_claw_explode_wait(g); break;
    case 4u: mecha_arm_claw_remove(g); break;
    default: break;
    }
}

ROUTINE(mecha_arm_claw_explode) {
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    set_obj8(g, CLAW_TIMER, 0x0Au);
    set_phase(g, 2u);
    mecha_arm_claw_explode_wait(g);
}

ROUTINE(mecha_arm_claw_explode_wait) {
    add_obj8(g, CLAW_TIMER, -1);
    if (obj8(g, CLAW_TIMER) == 0u) {
        mecha_arm_claw_remove(g);
    }
}

ROUTINE(mecha_arm_claw_remove) {
    reg_write8(g, slot_field(obj16(g, CLAW_ARM), ARM_DROPPED_BY_CLAW), obj8(g, CLAW_FATE));
    g->x = obj16(g, CLAW_ARM) & 0xFFu;
    g->y &= 0xFFu;
    remove_object(g);
}

ROUTINE(mecha_arm_claw_swing) {
    uint8_t angle = obj8(g, CLAW_ANGLE);
    uint8_t wanted = ram8(g, ARM_ANGLE_WANTED);
    if (angle != wanted) {
        angle = (uint8_t)(angle + (((uint8_t)(angle - wanted) & 0x80u) ? 1 : -1));
    }
    set_obj8(g, CLAW_ANGLE, angle);
}

ROUTINE(mecha_arm_claw_find_target) {
    uint8_t count;
    uint16_t at;
    g->x = PLAYER_SLOT;
    mecha_arm_claw_check_target(g);
    if (g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_TYPE, 0x13u);
    list_same_enemies(g);
    set_obj8(g, OBJ_TYPE, 7u);
    count = (uint8_t)g->y;
    if (count == 0u) {
        g->z = false;
        return;
    }
    for (at = (uint16_t)(count - 2u);; at = (uint16_t)(at - 2u)) {
        g->y = at;
        g->x = mem16(g, 0x060000u + at);
        mecha_arm_claw_check_target(g);
        if (g->z) {
            return;
        }
        if ((uint16_t)(at - 2u) & 0x8000u) {
            break;
        }
    }
    g->y = (uint16_t)(at - 2u);
    g->z = false;
}

ROUTINE(mecha_arm_claw_check_target) {
    uint16_t target = g->x;
    if (distance(obj16(g, OBJ_X), mem16(g, slot_field(target, OBJ_X))) < CATCH_REACH
        && distance(obj16(g, OBJ_Y), mem16(g, slot_field(target, OBJ_Y))) < CATCH_REACH) {
        set_ram16(g, CLAW_TARGET, target);
        g->z = true;
        return;
    }
    set_ram8(g, CLAW_TARGET, 0u);
    set_ram8(g, CLAW_TARGET + 1u, 0u);
    g->z = false;
}

ROUTINE(mecha_arm_claw_place) {
    uint16_t arm = obj16(g, CLAW_ARM);
    uint8_t entry = (uint8_t)(obj8(g, CLAW_ANGLE) << 1) & 0x7Eu;
    uint16_t offset = signed8(rom8(g, MECHA_ARM_CLAW_PLACE_DATA + entry));
    set_obj16(g, OBJ_X, (uint16_t)(offset + mem16(g, slot_field(arm, OBJ_X))));
    offset = signed8(rom8(g, MECHA_ARM_CLAW_PLACE_DATA_2 + entry));
    set_obj16(g, OBJ_Y, (uint16_t)(offset + mem16(g, slot_field(arm, OBJ_Y)) + 0x0Cu));
}

static void catch_target(Game *g) {
    uint16_t target;
    if (ram8(g, CLAW_READY) == 0u || ram8(g, CLAW_HOLDING) != 0u) {
        return;
    }
    target = ram16(g, CLAW_TARGET);
    if (target == 0u) {
        return;
    }
    g->x = target;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    if (ram16(g, CLAW_TARGET) == PLAYER_SLOT && ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        return;
    }
    set_ram8(g, CLAW_READY, 0u);
    set_ram8(g, CLAW_HOLDING, 1u);
    if (ram16(g, CLAW_TARGET) == PLAYER_SLOT) {
        player_freeze_hurt(g);
    }
}

ROUTINE(mecha_arm_claw_check_catch) {
    uint16_t x = g->x;
    uint16_t y = g->y;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    catch_target(g);
    g->x = x;
    g->y = y;
}

ROUTINE(mecha_arm_claw_hold_target) {
    uint16_t target = ram16(g, CLAW_TARGET);
    if (target == 0u) {
        return;
    }
    reg_write16(g, slot_field(target, OBJ_X_SPEED), 0u);
    reg_write16(g, slot_field(target, OBJ_Y_SPEED), 0u);
    reg_write16(g, slot_field(target, OBJ_X), obj16(g, OBJ_X));
    reg_write16(g, slot_field(target, OBJ_Y), (uint16_t)(obj16(g, OBJ_Y) + 8u));
}
