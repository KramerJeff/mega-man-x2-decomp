#include "helpers.h"

#define LAVA_TIMER 0x33u
#define LAVA_SLOWDOWNS 0x34u
#define LAVA_LEAVE_FLAGS 0x35u
#define KEEP_CAMERA 0x40u
#define ROOM_REQUEST_BUSY 0x1EAAu
#define ENTRY_X 0x0290u
#define TOP_Y 0x0660u

ROUTINE(update_rising_lava) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: rising_lava_start(g); break;
    case 2u: rising_lava_run(g); break;
    case 4u: rising_lava_leave(g); break;
    default: break;
    }
}

ROUTINE(rising_lava_start) {
    if (ram16(g, WRAM_PLAYER_X) < ENTRY_X) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, LAVA_LEAVE_FLAGS, (uint8_t)(obj8(g, LAVA_LEAVE_FLAGS) | KEEP_CAMERA));
        rising_lava_leave(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rising_lava_wait_player(g); break;
    case 2u: rising_lava_show(g); break;
    case 4u: rising_lava_wait_trigger(g); break;
    default: break;
    }
}

ROUTINE(rising_lava_wait_player) {
    if (ram16(g, WRAM_PLAYER_X) < ENTRY_X) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, ROOM_REQUEST_BUSY, 0x0Au);
    set_obj16(g, OBJ_X, 0x0380u);
    set_obj16(g, OBJ_Y, 0x0A90u);
    set_obj16(g, OBJ_LAYER, 0x0780u);
    set_obj16(g, OBJ_ANIM_STEP, 0x0500u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 1u);
    set_obj8(g, LAVA_TIMER, 0x21u);
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~2u));
    set_obj8(g, LAVA_SLOWDOWNS, 0u);
    set_obj8(g, LAVA_LEAVE_FLAGS, 0u);
    rising_lava_spawn_tiles(g);
}

ROUTINE(rising_lava_show) {
    back_layer_follow_object(g);
    add_obj8(g, LAVA_TIMER, -1);
    if (obj8(g, LAVA_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 2u));
    }
}

ROUTINE(rising_lava_wait_trigger) {
    if (ram16(g, WRAM_PLAYER_X) >= 0x0320u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    back_layer_follow_object(g);
}

ROUTINE(rising_lava_run) {
    if (ram16(g, WRAM_PLAYER_X) >= 0x0490u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, LAVA_LEAVE_FLAGS, (uint8_t)(obj8(g, LAVA_LEAVE_FLAGS) & ~KEEP_CAMERA));
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rising_lava_rise(g); break;
    case 2u: rising_lava_at_top(g); break;
    default: break;
    }
    rising_lava_touch_player(g);
    back_layer_follow_object(g);
}

static void spawn_surface(Game *g) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x31u);
        set_ram8(g, slot + OBJ_PARAM, 0u);
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
}

static void pace_the_rise(Game *g) {
    uint16_t gap;
    if (obj16(g, OBJ_Y_SPEED) >= 0x0180u) {
        gap = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
        if (!(gap & 0x8000u) && gap < 0x0040u) {
            g->x = (uint8_t)(obj8(g, LAVA_SLOWDOWNS) + 1u);
            set_obj8(g, LAVA_SLOWDOWNS, (uint8_t)g->x);
            if (g->x < 3u) {
                set_obj16(g, OBJ_Y_SPEED, 0x0080u);
            }
            return;
        }
    }
    gap = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    if (gap >= 0x00C0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0180u);
    }
}

ROUTINE(rising_lava_rise) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) == 0u) {
        play_sound_here(g, 0x71u);
        g->x = 1u;
        g->y = 2u;
        set_a8(g, 0x20u);
        start_shake_y_with(g);
    }
    move_speed_y_brake_x(g);
    if (obj16(g, OBJ_Y_SPEED) > 0x0140u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0140u);
    }
    if (obj16(g, OBJ_Y) <= TOP_Y) {
        set_obj16(g, OBJ_Y, TOP_Y);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        spawn_surface(g);
        return;
    }
    rising_lava_spawn_sparks(g);
    pace_the_rise(g);
}

ROUTINE(rising_lava_at_top) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) == 0u) {
        play_sound_here(g, 0x71u);
        set_a8(g, 0x20u);
        start_shake_y(g);
    }
}

ROUTINE(rising_lava_leave) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        if (!(obj8(g, LAVA_LEAVE_FLAGS) & KEEP_CAMERA)) {
            set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
        }
        set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
        set_ram8(g, ROOM_REQUEST_BUSY, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, LAVA_TIMER, 0x15u);
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~2u));
        return;
    }
    add_obj8(g, LAVA_TIMER, -1);
    if (obj8(g, LAVA_TIMER) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 2u));
        remove_and_respawn(g);
    }
}

ROUTINE(rising_lava_touch_player) {
    uint16_t player_y;
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        return;
    }
    g->x = 0u;
    player_y = ram16(g, WRAM_PLAYER_Y);
    if (player_y >= obj16(g, OBJ_Y)) {
        bool deep;
        player_y = (uint16_t)(player_y - 1u);
        set_ram16(g, WRAM_PLAYER_Y, player_y);
        deep = !((uint16_t)(player_y - obj16(g, OBJ_Y) - 0x0100u) & 0x8000u);
        if (deep || ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            set_a8(g, deep ? 0x7Fu : 0x08u);
            set_ram8(g, WRAM_PLAYER_DAMAGE, (uint8_t)g->a);
            damage_player_knockback(g);
        }
        g->x = 4u;
    }
    set_a8(g, (uint8_t)g->x);
    set_ram8(g, WRAM_PLAYER_CONTACT, (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) | g->x));
}

ROUTINE(rising_lava_spawn_tiles) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x31u);
        set_ram8(g, slot + OBJ_PARAM, 1u);
        set_ram16(g, WRAM_SCENE_VARS, slot);
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
}

ROUTINE(rising_lava_spawn_sparks) {
    uint16_t spark;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        spark = g->x;
        add_ram8(g, spark + OBJ_ACTIVE, 1);
        set_ram8(g, spark + OBJ_TYPE, 0x10u);
        set_ram8(g, spark + OBJ_SUB_STATE, 0x14u);
        set_ram8(g, spark + OBJ_PARAM, (uint8_t)((random8(g) & 1u) + 0x19u));
        set_ram8(g, spark + OBJ_ATTR, (uint8_t)((random8(g) & 0x40u) | 0x20u));
        set_ram16(g, spark + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 8u));
        set_ram16(g, spark + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, 0x0000u, random8(g) & 0x7Fu);
        set_ram16(g, spark + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0xFFC0u + ram16(g, 0x0000u)));
    }
    g->x &= 0xFFu;
}
