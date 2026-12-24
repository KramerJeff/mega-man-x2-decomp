#include "helpers.h"

#define BLOCK_PARENT 0x33u
#define BLOCK_COLUMN_SPEED 0x36u
#define PARENT_BLOCK_COUNT 0x26u
#define COLUMN_HEIGHT 64u
#define COLUMN_USED 102u
#define FIRST_COLUMN_X 0x1030u

static void leave_parent(Game *g) {
    uint16_t parent = obj16(g, BLOCK_PARENT);
    uint16_t count = (uint16_t)(parent + PARENT_BLOCK_COUNT);
    if (count < 0x2000u) {
        add_ram8(g, count, -1);
    }
}

static uint8_t column_of_block(const Game *g) {
    return (uint8_t)((uint16_t)(obj16(g, OBJ_X) - FIRST_COLUMN_X) >> 5);
}

static void copy_tile(Game *g, uint16_t x, uint16_t y) {
    set_ram16(g, 0x0000u, x);
    set_ram16(g, 0x0002u, y);
    alarm_block_copy_tile(g);
}

static void break_into_pieces(Game *g) {
    spawn_explosion(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(update_alarm_block) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: alarm_block_start(g); break;
    case 2u: alarm_block_run(g); break;
    default: break;
    }
}

ROUTINE(alarm_block_start) {
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    g->x = (uint8_t)(obj16(g, BLOCK_COLUMN_SPEED) * 2u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, ALARM_BLOCK_START_Y_SPEED + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)ALARM_BLOCK_START_HITBOX);
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    move_object(g);
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0380u) >= 0) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
            leave_parent(g);
            alarm_block_free_column(g);
            return;
        }
    }
    alarm_block_run(g);
}

ROUTINE(alarm_block_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: alarm_block_fall(g); break;
    case 2u: alarm_block_land(g); break;
    case 4u: alarm_block_break(g); break;
    case 6u: alarm_block_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(alarm_block_fall) {
    bool explode;
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x14D8u) >= 0) {
        spawn_explosion(g);
        alarm_block_free_column(g);
        return;
    }
    move_object(g);
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0560u) >= 0) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            start_anim(g, 1u);
        }
    }
    take_shot_hits(g);
    explode = !g->z && (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
    if (!explode) {
        hurt_player_on_touch(g);
        explode = !g->z;
    }
    if (explode) {
        break_into_pieces(g);
    } else {
        g->x = WRAM_PLAYER_ACTIVE;
        check_overlap(g);
        if (g->c && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
            break_into_pieces(g);
        }
    }
    step_anim(g);
}

ROUTINE(alarm_block_land) {
    uint8_t column;
    uint8_t height;
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    leave_parent(g);
    column = column_of_block(g);
    height = ram8(g, WRAM_BOSS_VARS + COLUMN_HEIGHT + column);
    if (!((uint8_t)(height - rom8(g, ALARM_BLOCK_LAND_DATA + column)) & 0x80u)) {
        alarm_block_free_column(g);
        return;
    }
    set_ram8(g, WRAM_BOSS_VARS + COLUMN_HEIGHT + column, (uint8_t)(height + 1u));
    copy_tile(g, (uint16_t)(obj16(g, OBJ_X) - 8u), (uint16_t)(obj16(g, OBJ_Y) - 8u));
    copy_tile(g, (uint16_t)(obj16(g, OBJ_X) + 8u), ram16(g, 0x0002u));
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + 8u));
    copy_tile(g, (uint16_t)(obj16(g, OBJ_X) - 8u), (uint16_t)(obj16(g, OBJ_Y) + 8u));
    copy_tile(g, (uint16_t)(obj16(g, OBJ_X) + 8u), ram16(g, 0x0002u));
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(alarm_block_break) {
    leave_parent(g);
    alarm_block_free_column(g);
    alarm_block_end(g);
}

ROUTINE(alarm_block_end) {
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        step_anim(g);
        return;
    }
    if ((int16_t)(obj16(g, OBJ_Y) - 0x06B0u) >= 0) {
        copy_tile(g, (uint16_t)(obj16(g, OBJ_X) - 8u), (uint16_t)(obj16(g, OBJ_Y) + 0x18u));
        copy_tile(g, (uint16_t)(obj16(g, OBJ_X) + 8u), ram16(g, 0x0002u));
    }
    alarm_block_free_column(g);
}

ROUTINE(alarm_block_copy_tile) {
    uint16_t object = g->dp;
    uint16_t block;
    set_ram16(g, 0x0002u, (uint16_t)(ram16(g, 0x0002u) + 0x0200u));
    g->dp = 0u;
    block_address_front_long(g);
    block = ram16(g, WRAM_BLOCK_MAP + g->x);
    set_ram16(g, 0x0008u, block);
    if (block != 0u) {
        set_ram16(g, 0x0002u, (uint16_t)(ram16(g, 0x0002u) - 0x0200u));
        block_address_front_long(g);
        g->a = ram16(g, 0x0008u);
        set_ram16(g, WRAM_BLOCK_MAP + g->x, g->a);
        redraw_front_block_long(g);
    }
    g->dp = object;
}

ROUTINE(alarm_block_free_column) {
    uint8_t column = column_of_block(g);
    set_a8(g, 0u);
    set_ram8(g, WRAM_BOSS_VARS + COLUMN_USED + column, 0u);
    remove_object(g);
}
