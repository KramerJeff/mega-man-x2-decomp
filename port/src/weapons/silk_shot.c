#include "common.h"

#define OBJ_TIMER 0x37u
#define OBJ_MATERIAL 0x38u
#define SHIELD_ENERGY (WRAM_WEAPON_ENERGY + 3u)
#define SCRATCH_AMOUNT 0x0000u
#define ENERGY_CHANGED 0xC000u
#define LEAF 0x03u
#define GLIDE_STAGE 0x0Eu
#define TOUCH_WALL 0x03u
#define TOUCH_FLOOR 0x04u
#define TOUCH_CEILING 0x08u
#define SPLIT_PIECE_TYPE 0x09u
#define FALLEN_LEAF_TYPE 0x04u
#define CEILING_HEIGHT 0x00A8u

ROUTINE(negate_x_speed) {
    negate_obj16(g, OBJ_X_SPEED);
}

ROUTINE(negate_y_speed) {
    negate_obj16(g, OBJ_Y_SPEED);
}

ROUTINE(silk_shot_shed_leaf) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    find_shot_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, FALLEN_LEAF_TYPE);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, (uint16_t)((random8(g) & 0x07u) + obj16(g, OBJ_X)));
        set_ram16(g, g->x + OBJ_Y, (uint16_t)((random8(g) & 0x07u) + obj16(g, OBJ_Y)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void refund_and_remove(Game *g) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    set_ram16(g, SCRATCH_AMOUNT, rom16(g, SILK_SHOT_START_DATA));
    armour_halve_damage(g);
    set_ram16(g, SHIELD_ENERGY, (uint16_t)((ram16(g, SHIELD_ENERGY) + ram16(g, SCRATCH_AMOUNT)) | ENERGY_CHANGED));
    remove_enemy(g);
}

ROUTINE(silk_shot_start) {
    if (ram8(g, WRAM_PLAYER_SHIELD_COUNT) != 0u) {
        refund_and_remove(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    play_sound_centred(g, 0x48u);
    uint8_t material = ram8(g, WRAM_SECTION_DATA + 3u);
    set_obj8(g, OBJ_MATERIAL, material);
    if (material == 0x05u || material == 0x06u) {
        refund_and_remove(g);
        return;
    }
    g->x = material;
    set_obj8(g, OBJ_TIMER, rom8(g, SILK_SHOT_START_DATA_4 + g->x));
    g->x = obj8(g, OBJ_MATERIAL);
    set_obj8(g, OBJ_TYPE, rom8(g, SILK_SHOT_START_TYPE + g->x));
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_speed_by_facing(g, 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    set_hitbox(g, SILK_SHOT_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SILK_SHOT_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x48u);
    set_ram8(g, SCRATCH_AMOUNT, random8(g) & 0x01u);
    if (ram8(g, WRAM_SECTION_DATA + 3u) == LEAF) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    g->x = (uint8_t)(ram8(g, WRAM_SECTION_DATA + 3u) * 2u + ram8(g, SCRATCH_AMOUNT));
    start_anim(g, rom8(g, SILK_SHOT_START_DATA_2 + g->x));
    g->x = ram8(g, WRAM_SECTION_DATA + 3u);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, SILK_SHOT_START_Y_ACCEL + g->x));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    if (ram8(g, WRAM_STAGE) == GLIDE_STAGE) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    g->y = rom8(g, SILK_SHOT_START_DATA_3 + g->x);
    g->x = 0x30u;
    load_palette_set_at(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

static void start_split(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void bounce_up(Game *g) {
    g->x = (uint8_t)(obj8(g, OBJ_MATERIAL) * 2u);
    uint16_t speed = (uint16_t)(0u - obj16(g, OBJ_Y_SPEED) - rom16(g, SILK_SHOT_BOUNCE_DATA + g->x));
    if (speed == 0u || speed >= 0x8000u) {
        speed = 0x0100u;
    }
    set_obj16(g, OBJ_Y_SPEED, speed);
    set_a8(g, (uint8_t)speed);
}

ROUTINE(silk_shot_bounce) {
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & TOUCH_CEILING) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    set_a8(g, touch);
    if ((touch & TOUCH_FLOOR) != 0u) {
        add_obj8(g, OBJ_TIMER, -1);
        if (obj8(g, OBJ_TIMER) == 0u) {
            start_split(g);
            return;
        }
        bounce_up(g);
    }
    if (((uint8_t)g->a & TOUCH_WALL) != 0u) {
        start_split(g);
        return;
    }
    move_brake_both(g);
    if ((uint8_t)(0xF8u - obj8(g, OBJ_Y_SPEED + 1u)) < 0x80u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xF8u);
    }
}

ROUTINE(silk_shot_split) {
    for (g->y = 4u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, SPLIT_PIECE_TYPE);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_MATERIAL, obj8(g, OBJ_MATERIAL));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    if (obj8(g, OBJ_MATERIAL) != LEAF) {
        spawn_explosion(g);
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(silk_shot_glide_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_TIMER, 0x14u);
    set_speed_by_facing(g, 0x0500u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x4020u);
}

ROUTINE(silk_shot_glide_dash) {
    bool done = obj8(g, OBJ_TERRAIN_TOUCH) != 0u;
    if (!done) {
        add_obj8(g, OBJ_TIMER, -1);
        done = obj8(g, OBJ_TIMER) == 0u;
    }
    if (done) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        return;
    }
    if (faces_right(g)) {
        move_speed_y_brake_x(g);
    } else {
        move_speed_both(g);
    }
    if ((uint8_t)(0x03u - obj8(g, OBJ_Y_SPEED + 1u)) >= 0x80u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0x03u);
    }
    silk_shot_shed_leaf(g);
}

ROUTINE(silk_shot_glide_drop) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        move_brake_both(g);
        if (obj8(g, OBJ_Y_SPEED + 1u) < 0x80u) {
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(silk_shot_leaf_glide) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: silk_shot_glide_begin(g); break;
    case 2u: silk_shot_glide_dash(g); break;
    case 4u: silk_shot_glide_drop(g); break;
    default: break;
    }
}

ROUTINE(silk_shot_float) {
    if (CEILING_HEIGHT < obj16(g, OBJ_Y)) {
        add_obj8(g, OBJ_TIMER, -1);
        if (obj8(g, OBJ_TIMER) == 0u) {
            start_split(g);
            return;
        }
        bounce_up(g);
    }
    move_brake_both(g);
}

ROUTINE(silk_shot_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: silk_shot_bounce(g); break;
    case 2u: silk_shot_split(g); break;
    case 4u: silk_shot_leaf_glide(g); break;
    case 6u: silk_shot_float(g); break;
    default: break;
    }
    collide_terrain(g);
    draw_on_screen(g);
}

ROUTINE(silk_shot_hit) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    spawn_hit_spark(g);
}

ROUTINE(silk_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(silk_piece_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    g->x = ram8(g, WRAM_SECTION_DATA + 3u);
    set_obj8(g, OBJ_TYPE, rom8(g, SILK_SHOT_START_TYPE + g->x));
    set_hitbox(g, SILK_PIECE_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x48u);
    set_ram8(g, SCRATCH_AMOUNT, obj8(g, OBJ_PARAM) & 0x01u);
    uint8_t path = (uint8_t)(obj8(g, OBJ_MATERIAL) * 2u);
    set_obj8(g, OBJ_SUB_STATE, path);
    set_obj8(g, OBJ_STEP, 0u);
    g->x = (uint8_t)(path + ram8(g, SCRATCH_AMOUNT));
    start_anim(g, rom8(g, SILK_PIECE_START_DATA + g->x));
    draw_on_screen(g);
}

ROUTINE(silk_piece_aim_as_is) {
    (void)g;
}

ROUTINE(silk_piece_aim_flip_x) {
    negate_x_speed(g);
}

ROUTINE(silk_piece_aim_flip_y) {
    negate_y_speed(g);
}

ROUTINE(silk_piece_aim_flip_both) {
    negate_x_speed(g);
    negate_y_speed(g);
}

ROUTINE(silk_piece_fly) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        move_object(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->x = (uint8_t)(obj8(g, OBJ_MATERIAL) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SILK_PIECE_FLY_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SILK_PIECE_FLY_Y_SPEED + g->x));
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0u:
    case 2u: silk_piece_aim_as_is(g); break;
    case 4u: silk_piece_aim_flip_x(g); break;
    case 6u: silk_piece_aim_flip_y(g); break;
    case 8u: silk_piece_aim_flip_both(g); break;
    default: break;
    }
}

ROUTINE(silk_piece_leaf_drift) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram16(g, SCRATCH_AMOUNT, random8(g) & 0x07u);
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
        add_obj16(g, OBJ_X, (uint16_t)(rom16(g, SILK_PIECE_LEAF_DRIFT_DATA + g->x) + ram16(g, SCRATCH_AMOUNT)));
        set_ram16(g, SCRATCH_AMOUNT, random8(g) & 0x07u);
        add_obj16(g, OBJ_Y, (uint16_t)(rom16(g, SILK_PIECE_LEAF_DRIFT_DATA_2 + g->x) + ram16(g, SCRATCH_AMOUNT)));
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - (random8(g) + 0x0100u)));
        set_obj8(g, OBJ_TIMER, 0x3Cu);
        g->x = random8(g) & 0x03u;
        start_anim(g, rom8(g, SILK_PIECE_LEAF_DRIFT_DATA_3 + g->x));
        return;
    }
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(silk_piece_run) {
    if (obj8(g, OBJ_SUB_STATE) != 6u && obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u:
    case 0x02u:
    case 0x04u:
    case 0x08u:
    case 0x0Au:
    case 0x0Cu: silk_piece_fly(g); break;
    case 0x06u: silk_piece_leaf_drift(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) != 6u || (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(silk_piece_hit) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    spawn_hit_spark(g);
}

ROUTINE(update_silk_shot) {
    bool piece = obj8(g, OBJ_PARAM) != 0u;
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u:
        if (piece) {
            silk_piece_start(g);
        } else {
            silk_shot_start(g);
        }
        break;
    case 0x02u:
        if (piece) {
            silk_piece_run(g);
        } else {
            silk_shot_run(g);
        }
        break;
    case 0x04u:
    case 0x06u:
    case 0x08u:
        if (piece) {
            silk_piece_hit(g);
        } else {
            silk_shot_hit(g);
        }
        break;
    case 0x0Au: silk_shot_remove(g); break;
    default: break;
    }
}
