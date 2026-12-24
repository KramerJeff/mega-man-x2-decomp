#include "helpers.h"
#include "../enemy_shots/cx4.h"

#define BREAK_TIMER 0x33u
#define BREAK_ROW 0x34u
#define PATH 0x35u
#define SPEED 0x37u
#define HEADING 0x39u
#define ATTACK 0x3Bu
#define ATTACK_DELAY 0x3Cu
#define ATTACK_TABLE 0x3Du
#define BEATEN 0x3Fu
#define BLOCK_COLUMN 0x002Cu
#define BLOCK_ROW 0x002Eu
#define WALL_TARGET_X (WRAM_SCENE_VARS + 0u)
#define WALL_TARGET_Y (WRAM_SCENE_VARS + 2u)
#define TURN_RATE (WRAM_SCENE_VARS + 4u)

static void go_sub_state_at(Game *g, uint16_t path) {
    set_obj8(g, OBJ_SUB_STATE, rom8(g, SEA_CANTHLLER_SPAWN_PARTS_SUB_STATE + path));
    set_obj8(g, OBJ_STEP, 0u);
}

static void break_blocks(Game *g, uint16_t column, uint16_t row) {
    set_ram16(g, BLOCK_COLUMN, column);
    set_ram16(g, BLOCK_ROW, row);
}

ROUTINE(update_sea_canthller) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sea_canthller_start(g); break;
    case 2u: sea_canthller_run(g); break;
    case 4u: sea_canthller_destroyed(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sea_canthller_place(g); break;
    case 2u: sea_canthller_spawn_parts(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_place) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    set_obj16(g, OBJ_X, 0x0080u);
    set_obj16(g, OBJ_Y, 0x04B0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SEA_CANTHLLER_PLACE_HITBOX);
    set_obj16(g, PATH, 0u);
    set_obj16(g, HEADING, 0u);
    set_ram16(g, TURN_RATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 7u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 8u, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, ATTACK, 0u);
    set_obj8(g, ATTACK_DELAY, 0u);
    set_obj8(g, BEATEN, 6u);
    set_ram8(g, WRAM_SCENE_VARS + 6u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 9u, 1u);
    set_ram8(g, WRAM_SCENE_VARS + 10u, 0u);
    set_a8(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sea_canthller_spawn_parts) {
    set_obj8(g, BREAK_ROW, 7u);
    do {
        find_enemy_slot(g);
        if (!g->z) {
            g->x &= 0xFFu;
            g->y &= 0xFFu;
            return;
        }
        uint16_t part = g->x;
        add_ram8(g, part + OBJ_ACTIVE, 1);
        set_ram8(g, part + OBJ_TYPE, 0x2Au);
        set_ram8(g, part + OBJ_PARAM, obj8(g, BREAK_ROW));
        set_ram8(g, part + OBJ_STATE, 0u);
        set_ram16(g, part + OBJ_SUB_STATE, 0u);
        set_ram16(g, part + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, part + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, part + 0x33u, g->dp);
        add_obj8(g, BREAK_ROW, -1);
    } while (obj8(g, BREAK_ROW) < 0x80u);
    set_obj16(g, SPEED, 0x0200u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_STATE, 2u);
    set_a8(g, rom8(g, SEA_CANTHLLER_SPAWN_PARTS_SUB_STATE));
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sea_canthller_run) {
    uint8_t beaten = obj8(g, BEATEN);
    set_a8(g, beaten);
    if (beaten != 0u && beaten < 0x80u) {
        sea_canthller_choose_attack(g);
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0x00u: sea_canthller_swim_to_point(g); break;
        case 0x02u: sea_canthller_break_wall(g); break;
        case 0x04u: sea_canthller_path_next(g); break;
        case 0x06u: sea_canthller_path_random(g); break;
        case 0x08u: sea_canthller_path_jump(g); break;
        case 0x0Au: sea_canthller_stop(g); break;
        case 0x0Cu: sea_canthller_path_end(g); break;
        default: break;
        }
        set_a8(g, obj8(g, OBJ_STEP));
        if (obj8(g, OBJ_STEP) < 0x80u) {
            sea_canthller_choose_speed(g);
            move_object(g);
            set_a8(g, 1u);
            set_obj8(g, OBJ_VISIBLE, 1u);
            take_shot_hits(g);
            hurt_player_on_touch(g);
            return;
        }
    }
    set_ram8(g, WRAM_SCENE_VARS + 7u, 1u);
    if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        set_ram8(g, WRAM_SCENE_VARS + 8u, 1u);
    }
    set_a8(g, 4u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(sea_canthller_swim_to_point) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        uint16_t path = obj16(g, PATH);
        set_ram16(g, WALL_TARGET_X, rom16(g, SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS + path));
        set_ram16(g, WALL_TARGET_Y, rom16(g, SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS_2 + path));
        g->a = (uint16_t)(path + 5u);
        set_obj16(g, PATH, g->a);
        g->x = path & 0xFFu;
        g->y &= 0xFFu;
        if (g->a >= 0x00B8u) {
            set_ram8(g, WRAM_SCENE_VARS + 10u, 1u);
        }
        sea_canthller_set_speed(g);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        play_sound_here(g, 0x70u);
    }
    uint16_t distance = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WALL_TARGET_X));
    if (distance >= 0x8000u) {
        distance = (uint16_t)(0u - distance);
    }
    if (distance < 0x10u) {
        distance = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WALL_TARGET_Y));
        if (distance >= 0x8000u) {
            distance = (uint16_t)(0u - distance);
        }
        if (distance < 0x10u) {
            uint16_t path = obj16(g, PATH);
            go_sub_state_at(g, path);
            g->x = path & 0xFFu;
            g->y &= 0xFFu;
            return;
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    reg_write16(g, CX4_X, (uint16_t)(ram16(g, WALL_TARGET_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WALL_TARGET_Y)));
    call_cx4(g, 0x1Fu);
    uint16_t angle = reg_read16(g, CX4_SPEED);
    if (angle >= 0x0100u) {
        angle = (uint16_t)(angle + 0xFE00u);
    }
    uint16_t turn = (uint16_t)(angle - obj16(g, HEADING));
    g->a = turn;
    if (turn != 0u) {
        g->a = turn >= 0x8000u ? (uint16_t)(obj16(g, HEADING) - ram16(g, TURN_RATE))
                               : (uint16_t)(obj16(g, HEADING) + ram16(g, TURN_RATE));
        set_obj16(g, HEADING, g->a);
    }
    sea_canthller_set_speed(g);
}

ROUTINE(sea_canthller_break_wall) {
    set_obj8(g, ATTACK, 0u);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sea_canthller_break_wall_begin(g); break;
    case 2u: sea_canthller_break_wall_step(g); break;
    case 4u: sea_canthller_break_wall_move(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_break_wall_begin) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    uint16_t path = obj16(g, PATH);
    set_obj8(g, BREAK_ROW, rom8(g, SEA_CANTHLLER_BREAK_WALL_BEGIN_DATA + path));
    uint8_t wall = rom8(g, SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS + path);
    set_a8(g, wall);
    set_obj8(g, OBJ_X_ACCEL, wall);
    g->x = path;
    if (wall == 0u) {
        player_enter_door(g);
    }
    g->x = (uint16_t)(g->x + 3u);
    set_obj16(g, PATH, g->x);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, BREAK_TIMER, 4u);
    set_a8(g, 2u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sea_canthller_break_wall_step) {
    add_obj8(g, BREAK_TIMER, -1);
    if (obj8(g, BREAK_TIMER) != 0u) {
        return;
    }
    uint16_t row = (uint16_t)((obj16(g, BREAK_ROW) << 4) & 0xFFu);
    break_blocks(g, row, 0u);
    uint8_t wall = obj8(g, OBJ_X_ACCEL);
    set_a8(g, wall);
    if (wall < 1u) {
        break_blocks(g, 0u, row);
        g->x = row & 0xFFu;
        g->y = 0u;
    }
    set_a8(g, (uint8_t)(wall << 1));
    change_blocks_at(g);
    play_sound_here(g, 0x5Du);
    set_obj8(g, BREAK_TIMER, 4u);
    add_obj8(g, BREAK_ROW, -1);
    if (obj8(g, BREAK_ROW) < 0x80u) {
        return;
    }
    uint8_t entry = (uint8_t)((uint8_t)(obj8(g, OBJ_X_ACCEL) << 2) + obj8(g, OBJ_X_ACCEL));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SEA_CANTHLLER_BREAK_WALL_STEP_X_SPEED + entry));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SEA_CANTHLLER_BREAK_WALL_STEP_Y_SPEED + entry));
    set_obj8(g, BREAK_TIMER, rom8(g, SEA_CANTHLLER_BREAK_WALL_STEP_DATA + entry));
    g->x = entry;
    set_a8(g, 4u);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(sea_canthller_break_wall_move) {
    add_obj8(g, BREAK_TIMER, -1);
    if (obj8(g, BREAK_TIMER) != 0u) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    uint8_t wall = obj8(g, OBJ_X_ACCEL);
    set_a8(g, wall);
    if (wall == 2u) {
        set_a8(g, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    uint16_t path = obj16(g, PATH);
    go_sub_state_at(g, path);
    set_a8(g, obj8(g, OBJ_X_ACCEL));
    g->x = path & 0xFFu;
    g->y &= 0xFFu;
    if ((uint8_t)g->a == 0u) {
        player_leave_door(g);
        set_ram8(g, WRAM_SCENE_VARS + 9u, 0u);
    }
}

ROUTINE(sea_canthller_path_next) {
    uint16_t path = (uint16_t)(obj16(g, PATH) + 3u);
    set_obj16(g, PATH, path);
    go_sub_state_at(g, path);
    g->a = (uint16_t)((path & 0xFF00u) | obj8(g, OBJ_SUB_STATE));
    g->x = path & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_path_random) {
    uint16_t path = obj16(g, PATH);
    g->x = path;
    random(g);
    uint32_t table = (g->a & 0x0Fu) < 6u ? SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS
                                         : SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS_2;
    g->a = rom16(g, table + path);
    path = g->a;
    set_obj16(g, PATH, path);
    go_sub_state_at(g, path);
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    g->x = path & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_path_jump) {
    uint16_t path = rom16(g, SEA_CANTHLLER_SWIM_TO_POINT_SCENE_VARS + obj16(g, PATH));
    set_obj16(g, PATH, path);
    go_sub_state_at(g, path);
    g->a = (uint16_t)((path & 0xFF00u) | obj8(g, OBJ_SUB_STATE));
    g->x = path & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_stop) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, 0x80u);
    set_obj8(g, ATTACK, 0x80u);
}

ROUTINE(sea_canthller_path_end) {
    set_a8(g, 0xFFu);
    set_obj8(g, OBJ_STEP, 0xFFu);
}

ROUTINE(sea_canthller_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sea_canthller_destroyed_begin(g); break;
    case 2u: sea_canthller_destroyed_sink(g); break;
    case 4u: sea_canthller_destroyed_open_wall(g); break;
    case 6u: sea_canthller_remove(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_destroyed_begin) {
    set_obj8(g, OBJ_Y_ACCEL, 4u);
    set_obj8(g, BREAK_TIMER, 0xF0u);
    set_a8(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sea_canthller_destroyed_sink) {
    move_fall(g);
    uint8_t speed = obj8(g, OBJ_Y_SPEED + 1u);
    set_a8(g, speed);
    if (speed >= 0x80u && speed < 0xFEu) {
        set_a8(g, 0xFEu);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFEu);
        set_obj8(g, OBJ_Y_SPEED, 0u);
    }
    add_obj8(g, BREAK_TIMER, -1);
    if (obj8(g, BREAK_TIMER) != 0u) {
        set_ram16(g, 0x0000u, 0u);
        set_ram16(g, 0x0002u, 0u);
        set_ram16(g, 0x0004u, 0x003Cu);
        set_ram16(g, 0x0006u, 0x000Cu);
        g->a = 0x0007u;
        set_ram16(g, 0x0008u, 0x0007u);
        spawn_random_explosions(g);
        return;
    }
    sea_canthller_drop_items(g);
    set_ram8(g, WRAM_SCENE_VARS + 7u, 0xFFu);
    g->a = obj16(g, PATH);
    if (g->a <= 0x003Du) {
        set_obj8(g, BREAK_ROW, 0x0Du);
        set_obj8(g, BREAK_TIMER, 0x3Cu);
        set_a8(g, 4u);
    } else {
        set_a8(g, 6u);
    }
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
}

ROUTINE(sea_canthller_destroyed_open_wall) {
    add_obj8(g, BREAK_TIMER, -1);
    if (obj8(g, BREAK_TIMER) != 0u) {
        return;
    }
    break_blocks(g, (uint16_t)((obj16(g, BREAK_ROW) << 4) & 0xFFu), 0u);
    set_a8(g, 2u);
    change_blocks_at(g);
    play_sound_here(g, 0x5Du);
    set_obj8(g, BREAK_TIMER, 4u);
    add_obj8(g, BREAK_ROW, -1);
    if (obj8(g, BREAK_ROW) < 0x80u) {
        return;
    }
    set_a8(g, 6u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(sea_canthller_remove) {
    break_blocks(g, 0x00D0u, 0u);
    g->a = 0x0002u;
    change_blocks_at(g);
    remove_object(g);
}

ROUTINE(sea_canthller_choose_attack) {
    if (obj8(g, ATTACK) != 0u) {
        set_a8(g, obj8(g, ATTACK));
        return;
    }
    uint8_t delay = obj8(g, ATTACK_DELAY);
    if (delay != 0u) {
        set_a8(g, (uint8_t)(delay - 1u));
        set_obj8(g, ATTACK_DELAY, (uint8_t)(delay - 1u));
        return;
    }
    set_obj16(g, ATTACK_TABLE, (uint16_t)SEA_CANTHLLER_CHOOSE_ATTACK_DATA);
    uint16_t gap = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    g->a = gap;
    if (gap < 0x8000u) {
        if (gap >= 0x0040u) {
            set_obj16(g, ATTACK_TABLE, (uint16_t)SEA_CANTHLLER_CHOOSE_ATTACK_DATA_2);
        }
    } else if (gap < 0xFFC0u) {
        set_obj16(g, ATTACK_TABLE, (uint16_t)(SEA_CANTHLLER_CHOOSE_ATTACK_DATA - 0x10u));
    }
    g->x &= 0xFFu;
    random(g);
    g->y = g->a & 0x0Fu;
    uint8_t attack = mem8(g, ((uint32_t)g->db << 16) + obj16(g, ATTACK_TABLE) + g->y);
    set_a8(g, attack);
    set_obj8(g, ATTACK, attack);
    if (attack == 0u) {
        set_a8(g, 0x28u);
        set_obj8(g, ATTACK_DELAY, 0x28u);
    }
}

ROUTINE(sea_canthller_set_speed) {
    reg_write16(g, CX4_X, obj16(g, HEADING) & 0x01FFu);
    reg_write16(g, CX4_Y, obj16(g, SPEED));
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    g->x &= 0xFFu;
    g->y = 0x10u;
    set_a8(g, 2u);
    cx4_run(g);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    g->a = reg_read16(g, CX4_X_SPEED);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(sea_canthller_choose_speed) {
    uint16_t speed = 0x0100u;
    if (obj16(g, PATH) < 0x00B8u) {
        uint16_t gap = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        if (gap < 0x8000u) {
            if (gap >= 0x0200u) {
                speed = 0x0300u;
            } else if (gap >= 0x0100u) {
                speed = 0x0020u;
            } else if (gap >= 0x0020u) {
                speed = 0x0080u;
            }
        } else if (gap < 0xFF00u) {
            speed = 0x0300u;
        } else if (gap < 0xFFE0u) {
            speed = 0x0180u;
        }
    }
    g->a = speed;
    set_obj16(g, SPEED, speed);
}

ROUTINE(sea_canthller_unused_fast_speed) {
    g->a = 0x0180u;
    set_obj16(g, SPEED, 0x0180u);
}

ROUTINE(sea_canthller_unused_turn_rate) {
    uint16_t amount = g->n ? (uint16_t)(0u - g->a) : g->a;
    g->x = 0u;
    for (uint16_t limit = 0x0008u; limit <= 0x0040u && amount >= limit; limit = (uint16_t)(limit * 2u)) {
        g->x++;
    }
    g->y &= 0xFFu;
    g->a = 0x0004u;
    set_ram16(g, TURN_RATE, 0x0004u);
}

ROUTINE(sea_canthller_drop_items) {
    set_obj8(g, BREAK_ROW, 4u);
    set_ram16(g, WALL_TARGET_X, obj16(g, OBJ_X));
    set_ram16(g, WALL_TARGET_Y, obj16(g, OBJ_Y));
    do {
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0x003Fu) - 0x20u + ram16(g, WALL_TARGET_X)));
        random(g);
        set_obj16(g, OBJ_Y, (uint16_t)((g->a & 0x001Fu) - 0x10u + ram16(g, WALL_TARGET_Y)));
        set_a8(g, 5u);
        drop_random_item(g);
        add_obj8(g, BREAK_ROW, -1);
    } while (obj8(g, BREAK_ROW) != 0u);
    set_obj16(g, OBJ_X, ram16(g, WALL_TARGET_X));
    g->a = ram16(g, WALL_TARGET_Y);
    set_obj16(g, OBJ_Y, g->a);
}
