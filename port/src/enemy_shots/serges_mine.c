#include "common.h"

#define SPIN_DELAY 0x33u
#define SPIN_SHOT_FLAGS 0x34u
#define SPIN_FRAME 0x3Au
#define SPIN_ANGLE 0x3Bu
#define MINE_SPOT 0x38u
#define OWNER_MINES 0x39u
#define OWNER_PHASE 1u

ROUTINE(update_serges_mine) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_mine_start(g); break;
    case 2u: serges_mine_run(g); break;
    case 4u: serges_mine_explode(g); break;
    default: break;
    }
}

ROUTINE(serges_mine_start) {
    set_obj8(g, OBJ_STATE, 2u);
    serges_set_palette_5(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_obj16(g, OBJ_Y, 0x10);
    g->x = (uint8_t)(obj8(g, MINE_SPOT) * 2u);
    set_obj16(g, OBJ_X, (uint16_t)(rom16(g, SERGES_MINE_SPOT_CHECK_DATA + g->x) + ram16(g, WRAM_CAMERA_X)));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_MINE_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x7Cu);
    set_a8(g, 0x0Au);
    serges_set_anim(g);
}

ROUTINE(serges_mine_run) {
    bool struck = peek8(g, (uint32_t)obj16(g, OBJ_SPAWN_FLAG) + OWNER_PHASE) == 4u;
    if (!struck) {
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: serges_mine_fall(g); break;
        case 2u: serges_mine_open(g); break;
        case 4u: serges_mine_armed(g); break;
        default: break;
        }
        take_shot_hits(g);
        struck = !g->z;
    }
    if (!struck) {
        hurt_player_on_touch(g);
        struck = !g->z;
    }
    if (struck) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(serges_mine_fall) {
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    move_brake_both(g);
}

ROUTINE(serges_mine_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_a8(g, 0x0Bu);
        serges_set_anim(g);
    }
    serges_mine_armed(g);
}

ROUTINE(serges_mine_armed) {
    serges_step_anim(g);
}

ROUTINE(serges_mine_explode) {
    uint16_t owner;
    uint8_t mines;
    spawn_explosion(g);
    owner = obj16(g, OBJ_SPAWN_FLAG);
    mines = peek8(g, (uint32_t)owner + OWNER_MINES);
    g->y = obj8(g, MINE_SPOT);
    mines = (uint8_t)(mines & ~rom8(g, SERGES_LAY_MINE_DATA + g->y));
    set_ram8(g, 0x0000u, mines);
    set_a8(g, mines);
    set_ram8(g, (uint32_t)owner + OWNER_MINES, mines);
    g->x = owner;
    remove_enemy(g);
}

ROUTINE(serges_hover_platform_hurt) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_HOVER_PLATFORM_HURT_HITBOX);
    hurt_player_on_touch(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_HOVER_PLATFORM_HURT_HITBOX_2);
    hurt_player_on_touch(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_HOVER_PLATFORM_START_HITBOX);
    g->x = SERGES_HOVER_PLATFORM_START_HITBOX & 0xFFu;
    g->y &= 0xFFu;
}

static void write_point(Game *g, uint32_t at, uint8_t low, uint8_t middle) {
    reg_write8(g, at, low);
    reg_write8(g, at + 1u, middle);
    reg_write8(g, at + 2u, 0u);
}

ROUTINE(serges_draw_spin) {
    load_frame_tiles_cx4(g);
    reg_write8(g, 0x7F80u, obj8(g, SPIN_ANGLE));
    reg_write8(g, 0x7F81u, obj8(g, SPIN_ANGLE + 1u));
    reg_write8(g, 0x7F82u, 0u);
    reg_write8(g, 0x7F83u, 0x18u);
    reg_write8(g, 0x7F84u, 0u);
    reg_write8(g, 0x7F85u, 0u);
    write_point(g, 0x7F86u, 0x18u, 0u);
    write_point(g, 0x7F89u, 0x30u, 0u);
    write_point(g, 0x7F8Cu, 0x30u, 0u);
    write_point(g, 0x7F8Fu, 0u, 0x10u);
    write_point(g, 0x7F92u, 0u, 0x10u);
    reg_write8(g, 0x7F96u, 0x10u);
    reg_write8(g, 0x7F97u, 0u);
    reg_write8(g, 0x7F95u, rom8(g, CRYSTAL_SNAIL_DRAW_SHELL_SPIN_DATA + obj8(g, SPIN_FRAME)));
    set_a8(g, 7u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, SPIN_FRAME) + 0x19u));
    copy_cx4_picture(g);
    add_obj8(g, SPIN_FRAME, 1);
    if (obj8(g, SPIN_FRAME) == 3u) {
        set_obj8(g, SPIN_FRAME, 0u);
        g->x = 0x40u;
        load_boss_tiles(g);
        set_obj16(g, SPIN_ANGLE, (uint16_t)((obj16(g, SPIN_ANGLE) + 0xFFE0u) & 0x01FFu));
    }
}

ROUTINE(serges_spin_fire) {
    if (obj8(g, SPIN_DELAY) != 0u) {
        add_obj8(g, SPIN_DELAY, -1);
        return;
    }
    if (obj8(g, SPIN_FRAME) != 0u) {
        return;
    }
    if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x60u) < obj16(g, OBJ_Y)) {
        return;
    }
    find_enemy_shot_slot(g);
    if (g->z) {
        play_sound_here(g, 0x76u);
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x26u);
        copy_look(g);
        set_ram8(g, g->x + SPIN_SHOT_FLAGS, obj8(g, SPIN_SHOT_FLAGS));
        set_ram16(g, g->x + 0x35u, obj16(g, SPIN_ANGLE));
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
