#include "common.h"
#include "cx4.h"

#define TAIL_TIMER 0x37u
#define TAIL_ANGLE 0x38u
#define TAIL_HOMING_TIME OBJ_GROUP

ROUTINE(update_centipede_tail_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_tail_shot_start(g); break;
    case 2u: centipede_tail_shot_run(g); break;
    default: break;
    }
}

ROUTINE(centipede_tail_shot_start) {
    uint16_t offset;
    uint8_t flip;
    uint8_t facing = 0u;
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Fu);
    flip = (uint8_t)((obj8(g, OBJ_ATTR) & ~0x0Eu) | ram8(g, WRAM_SPRITE_SET_ATTR + 72u));
    set_obj8(g, OBJ_ATTR, flip);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    offset = sign8(rom8(g, CENTIPEDE_TAIL_SHOT_START_DATA + g->x));
    add_obj16(g, OBJ_X, (flip & 0x40u) != 0u ? negate16(offset) : offset);
    offset = sign8(rom8(g, CENTIPEDE_TAIL_SHOT_START_DATA_2 + g->x));
    add_obj16(g, OBJ_Y, (flip & 0x80u) != 0u ? negate16(offset) : offset);
    if (flip & 0x40u) {
        facing = 6u;
    }
    if (flip & 0x80u) {
        facing = (uint8_t)(facing + 0x0Cu);
    }
    set_ram16(g, 0x0000u, facing);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u + facing);
    set_obj16(g, TAIL_ANGLE, rom16(g, CENTIPEDE_TAIL_SHOT_START_DATA_3 + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CENTIPEDE_TAIL_SHOT_START_HITBOX);
    start_anim(g, 0x17u);
    draw_on_screen(g);
}

ROUTINE(centipede_tail_shot_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: centipede_tail_shot_home(g); break;
    case 2u: centipede_tail_shot_straight(g); break;
    default: break;
    }
    if ((obj8(g, OBJ_ATTR) & 1u) == 0u) {
        for (;;) {
            wait_a_little(g);
        }
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(centipede_tail_shot_home) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, TAIL_TIMER, 0x0Au);
        set_obj8(g, TAIL_HOMING_TIME, 0x5Au);
        centipede_tail_shot_set_speed(g);
        return;
    }
    add_obj8(g, TAIL_TIMER, -1);
    if (obj8(g, TAIL_TIMER) == 0u) {
        uint16_t wanted;
        uint16_t angle;
        set_obj8(g, TAIL_TIMER, 1u);
        centipede_tail_shot_aim(g);
        wanted = reg_read16(g, CX4_SPEED);
        angle = obj16(g, TAIL_ANGLE);
        if (wanted == angle) {
            centipede_tail_shot_set_speed(g);
        } else if ((uint16_t)(wanted - angle + 5u) >= 0x0Au) {
            uint16_t attr = obj16(g, OBJ_ATTR);
            uint16_t turn = ((((attr & 0x40u) << 1) ^ attr) & 0x80u) != 0u ? 4u : 0xFFFCu;
            set_obj16(g, TAIL_ANGLE, (uint16_t)((angle + turn) & 0x01FFu));
            centipede_tail_shot_set_speed(g);
        }
    }
    add_obj8(g, TAIL_HOMING_TIME, -1);
    if (obj8(g, TAIL_HOMING_TIME) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    centipede_tail_shot_straight(g);
}

ROUTINE(centipede_tail_shot_straight) {
    move_object(g);
    step_anim(g);
}

ROUTINE(centipede_tail_shot_remove) {
    remove_enemy(g);
}

ROUTINE(centipede_tail_shot_set_speed) {
    reg_write16(g, CX4_X, obj16(g, TAIL_ANGLE));
    reg_write16(g, CX4_Y, 0x0400u);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x10u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    g->a = negate16(reg_read16(g, CX4_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(centipede_tail_shot_aim) {
    g->x = obj8(g, OBJ_PARAM);
    reg_write16(g, CX4_X, (uint16_t)(sign8(rom8(g, CENTIPEDE_TAIL_SHOT_AIM_DATA + g->x))
        + ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)));
    g->a = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
    reg_write16(g, CX4_Y, g->a);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x1Fu);
}
