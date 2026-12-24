#include "common.h"

#define SAW_OWNER 0x37u
#define SAW_HANG_TIME 0x39u
#define SAW_LIFE 0x3Au
#define SOLDIER_TYPE 0x49u
#define OWNER_SAW_OUT 0x38u

ROUTINE(update_shield_soldier_saw) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: shield_soldier_saw_start(g); break;
    case 2u: shield_soldier_saw_run(g); break;
    default: break;
    }
}

ROUTINE(shield_soldier_saw_start) {
    bool right;
    set_power(g, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SHIELD_SOLDIER_SAW_START_HITBOX);
    g->x = obj16(g, SAW_OWNER);
    right = facing_right(g);
    set_obj16(g, OBJ_X_SPEED, right ? 0x0400u : 0xFC00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X, (uint16_t)(peek16(g, (uint32_t)g->x + OBJ_X) + (right ? 0x0024u : 0xFFDCu)));
    set_obj16(g, OBJ_Y, (uint16_t)(peek16(g, (uint32_t)g->x + OBJ_Y) - 0x0Au));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, SAW_LIFE, 0x64u);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    draw_on_screen(g);
}

static void retire(Game *g) {
    g->x = obj16(g, SAW_OWNER);
    if (peek8(g, (uint32_t)g->x + OBJ_TYPE) == SOLDIER_TYPE) {
        set_ram8(g, (uint32_t)g->x + OWNER_SAW_OUT, 0u);
    }
    g->x &= 0xFFu;
    remove_enemy(g);
}

ROUTINE(shield_soldier_saw_run) {
    if (far_off_screen(g)) {
        retire(g);
        return;
    }
    step_anim(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: shield_soldier_saw_fly(g); break;
    case 2u: shield_soldier_saw_slow(g); break;
    case 4u: shield_soldier_saw_hang(g); break;
    case 6u: shield_soldier_saw_chase(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    add_obj8(g, SAW_LIFE, -1);
    if (obj8(g, SAW_LIFE) == 0u) {
        retire(g);
        return;
    }
    if (obj8(g, SAW_LIFE) < 0x1Eu) {
        g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
        if (!g->c) {
            return;
        }
    }
    draw_on_screen(g);
}

ROUTINE(shield_soldier_saw_fly) {
    bool passed;
    move_object(g);
    passed = obj16(g, OBJ_X) >= ram16(g, WRAM_PLAYER_X);
    if (passed == facing_right(g)) {
        set_obj8(g, OBJ_X_ACCEL, 0x18u);
        set_obj8(g, OBJ_Y_ACCEL, 0x08u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(shield_soldier_saw_slow) {
    uint8_t high;
    bool turned;
    add_obj16(g, OBJ_X_SPEED, facing_right(g) ? -(int)obj8(g, OBJ_X_ACCEL) : (int)obj8(g, OBJ_X_ACCEL));
    add_obj16(g, OBJ_Y_SPEED, obj8(g, OBJ_Y_ACCEL));
    move_object(g);
    high = obj8(g, OBJ_X_SPEED + 1u);
    turned = facing_right(g) ? (high & 0x80u) != 0u : (high & 0x80u) == 0u;
    if (turned) {
        set_obj8(g, SAW_HANG_TIME, 0x1Eu);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(shield_soldier_saw_hang) {
    move_fall(g);
    add_obj8(g, SAW_HANG_TIME, -1);
    if (obj8(g, SAW_HANG_TIME) == 0u) {
        direction_to_player(g);
        g->x = (uint8_t)(g->a * 4u);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + g->x) * 2u));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + g->x) * 2u));
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(shield_soldier_saw_chase) {
    move_object(g);
}
