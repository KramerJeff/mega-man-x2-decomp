#include "common.h"

#define LIMB_MOVE_TIME OBJ_GROUP
#define LIMB_ATTR_KEPT OBJ_Y_ACCEL
#define LIMB_SIGNAL (WRAM_SCENE_VARS + 7u)

static uint8_t data8(Game *g, uint32_t table, uint8_t at) {
    return mem8(g, 0x060000u | ((table + at) & 0xFFFFu));
}

static void blink(Game *g) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        draw_on_screen(g);
    }
}

static void drop_debris(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 5u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 5u));
    set_obj8(g, OBJ_SPRITE_SET, 0x2Au);
    g->x = data8(g, CF0_LIMB_DEBRIS_WAIT_DATA, ram8(g, WRAM_SCENE_VARS));
    set_obj_bits(g, OBJ_ATTR, data8(g, CF0_LIMB_DEBRIS_WAIT_DATA_2, (uint8_t)g->x));
    set_obj_bits(g, OBJ_ATTR, random8(g) & 0xC0u);
    g->x = ram8(g, WRAM_SCENE_VARS);
    start_anim(g, data8(g, CF0_LIMB_DEBRIS_WAIT_DATA, (uint8_t)g->x));
    add_ram8(g, WRAM_SCENE_VARS, 1);
    set_obj16(g, OBJ_X_SPEED, 0u);
    random(g);
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(((g->a & 0x0Fu) << 8) + 0x0800u));
    set_obj16(g, OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(cf0_limb_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 9u);
    g->x = obj8(g, OBJ_PARAM);
    start_anim(g, data8(g, CF0_LIMB_START_DATA, (uint8_t)g->x));
}

ROUTINE(cf0_limb_run) {
    if (ram8(g, LIMB_SIGNAL) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, LIMB_ATTR_KEPT, obj8(g, OBJ_ATTR));
        return;
    }
    if (obj8(g, LIMB_MOVE_TIME) != 0u) {
        add_obj8(g, LIMB_MOVE_TIME, -1);
        move_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(cf0_limb_debris_wait) {
    if (ram8(g, LIMB_SIGNAL) & 0x40u) {
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0xFFu) + ram16(g, WRAM_CAMERA_X)));
        set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x20u));
        if (ram8(g, 0x0040u) == 0u) {
            drop_debris(g);
            return;
        }
    }
    set_obj8(g, OBJ_ATTR, obj8(g, LIMB_ATTR_KEPT));
    if (ram8(g, LIMB_SIGNAL) & 0x80u) {
        clear_obj_bits(g, OBJ_ATTR, 0x0Eu);
    }
    draw_on_screen(g);
}

ROUTINE(cf0_limb_debris_fall) {
    if (ram8(g, WRAM_FIXED_RED) == 0u) {
        move_brake_both(g);
        if (!((uint8_t)(0xF8u - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u)) {
            set_obj8(g, OBJ_Y_SPEED + 1u, 0xF8u);
        }
        if (obj16(g, OBJ_Y) > 0x05B0u) {
            set_obj16(g, OBJ_Y, 0x05B0u);
            random(g);
            set_obj16(g, OBJ_X_SPEED, (uint16_t)(((g->a & 3u) << 8) + 0xFE00u));
            set_obj16(g, OBJ_Y_SPEED, 0x0500u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_a8(g, 0x10u);
            start_shake_y(g);
            play_sound_here(g, 0x34u);
        }
    }
    blink(g);
}

ROUTINE(cf0_limb_debris_bounce) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
        return;
    }
    move_brake_both(g);
    blink(g);
}

ROUTINE(cf0_limb_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_limb_debris_wait(g); break;
    case 2u: cf0_limb_debris_fall(g); break;
    case 4u: cf0_limb_debris_bounce(g); break;
    default: break;
    }
}

ROUTINE(update_cf0_limb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_limb_start(g); break;
    case 2u: cf0_limb_run(g); break;
    case 4u: cf0_limb_destroyed(g); break;
    default: break;
    }
}
