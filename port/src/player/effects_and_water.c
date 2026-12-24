#include "common.h"

#define BODY_ARMOUR_BIT 0x04u
#define UNNAMED_POSE_FLAG 0x6Au
#define ARMOUR_SLOTS 0x0AE8u
#define DRAW_LAYER 0x11u
#define SPLASH_EFFECT 0x0Cu
#define SOUND_SPLASH 0x14u
#define PALETTE_BYTES 0x200u
#define WATER_TILE_SURFACE 0x0Eu
#define QUICKSAND_TILE 0x11u
#define LADDER_TILE 0x12u
#define SILK_AMMO_RELEASE 0x1F71u

static uint16_t signed_byte(uint8_t value) {
    return (uint16_t)(value | (value >= 0x80u ? 0xFF00u : 0u));
}

static void put_at_player(Game *g) {
    set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
    set_field16(g, g->x, OBJ_Y, obj16(g, PLAYER_Y));
}

static void narrow_indexes(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void add_one(Game *g, uint32_t field) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) + 1u));
}

static bool new_effect(Game *g, uint8_t type, uint8_t kind) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, type);
    set_field8(g, g->x, OBJ_PARAM, kind);
    return true;
}

ROUTINE(set_state_speed) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    uint8_t entry = (uint8_t)(state * 3u);
    g->x = entry;
    set_obj16(g, PLAYER_X_SPEED, toward_facing(g, rom16(g, SET_STATE_SPEED_DATA + entry)));
    set_obj16(g, PLAYER_Y_SPEED, rom16(g, SET_STATE_SPEED_Y_SPEED + entry));
    set_obj8(g, PLAYER_Y_ACCEL, rom8(g, SET_STATE_SPEED_Y_ACCEL + entry));
}

ROUTINE(set_slope_speed) {
    slope_to_facing_frame(g);
    g->x = (uint8_t)(g->a << 1);
    set_obj16(g, PLAYER_X_SPEED, toward_facing(g, rom16(g, SET_SLOPE_SPEED_DATA + g->x)));
}

ROUTINE(set_air_speed) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    read_facing(g);
    if (!g->z) {
        set_obj16(g, PLAYER_X_SPEED, toward_facing(g, obj16(g, PLAYER_RUN_SPEED)));
    }
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static bool owns_weapon(Game *g) {
    g->x = obj8(g, PLAYER_WEAPON);
    return (ram8(g, WRAM_SUB_TANKS + 3u + g->x) & 0x40u) != 0u;
}

static bool previous_weapon(Game *g) {
    do {
        uint8_t weapon = obj8(g, PLAYER_WEAPON);
        if (weapon == 2u) {
            return false;
        }
        set_obj8(g, PLAYER_WEAPON, weapon == 0u ? 0x14u : (uint8_t)(weapon - 2u));
    } while (!owns_weapon(g));
    return true;
}

static bool next_weapon(Game *g) {
    do {
        uint8_t weapon = obj8(g, PLAYER_WEAPON);
        if (weapon == 0x14u) {
            return false;
        }
        set_obj8(g, PLAYER_WEAPON, (uint8_t)(weapon + 2u));
    } while (!owns_weapon(g));
    return true;
}

static void show_weapon(Game *g) {
    set_obj8(g, PLAYER_ATTR, 2u);
    if (obj8(g, PLAYER_FIRST_SHOT_READY) == 0u) {
        charge_sound_off(g);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    }
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 0u);
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x3Eu);
    queue_uploads_long(g);
    add_ram8(g, WRAM_VRAM_QUEUE_LOAD, 0x20);
}

static void take_weapon(Game *g) {
    g->x = obj8(g, PLAYER_WEAPON) >> 1;
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, START_WEAPON_DEMO_PLAYER_SHOT_LIMIT + g->x));
    g->x = 0x30u;
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x40u);
    load_palette_set_at(g);
    g->y = (uint16_t)(obj8(g, PLAYER_WEAPON) + 0x100u);
    load_palette_set(g);
    narrow_indexes(g);
    set_ram8(g, WRAM_PALETTE_DIRTY, 0u);
    add_ram8(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, 0u);
}

static void put_weapon_away(Game *g) {
    set_obj8(g, PLAYER_WEAPON, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    take_weapon(g);
}

static void change_weapon(Game *g, bool (*step)(Game *g)) {
    if (step(g)) {
        show_weapon(g);
        take_weapon(g);
    } else {
        put_weapon_away(g);
    }
}

ROUTINE(switch_weapon) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    uint8_t buttons;
    if (obj8(g, PLAYER_WEAPON_WAIT) != 0u) {
        count_down(g, PLAYER_WEAPON_WAIT);
        return;
    }
    if (ram8(g, WRAM_STAGE_END) != 0u || obj8(g, PLAYER_SCENE_HOLD) != 0u || obj8(g, PLAYER_SHOT_COUNT) != 0u
        || (obj8(g, PLAYER_SHOT_FLAGS) & 1u) != 0u || ram8(g, WRAM_WEAPON_SWITCH_OFF) != 0u || state == 0x18u
        || state == 0x42u) {
        return;
    }
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x0Cu) == 0x0Cu && (ram8(g, WRAM_ARMOUR) & BODY_ARMOUR_BIT) != 0u) {
        set_obj8(g, PLAYER_WEAPON, 0x12u);
        show_weapon(g);
        take_weapon(g);
        return;
    }
    buttons = obj8(g, PLAYER_PAD_PRESSED);
    if ((buttons & 0x30u) != 0u && (obj8(g, PLAYER_PAD_HELD) & 0x30u) == 0x30u) {
        put_weapon_away(g);
    } else if (buttons & 0x20u) {
        change_weapon(g, previous_weapon);
    } else if (buttons & 0x10u) {
        change_weapon(g, next_weapon);
    }
}

ROUTINE(check_low_health) {
    if ((ram8(g, WRAM_MAX_HEALTH) >> 2) >= obj8(g, PLAYER_HEALTH)) {
        set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0x1Eu);
    } else if (obj8(g, PLAYER_LOW_HEALTH_POSE) != 0u) {
        uint8_t state = obj8(g, PLAYER_SUB_STATE);
        if (state == 0u || (state == 0x18u && obj8(g, UNNAMED_POSE_FLAG) == 0u)) {
            set_obj8(g, PLAYER_STEP, 0u);
        }
        set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0u);
    }
}

ROUTINE(spawn_weapon_aura) {
    g->y = 0x16u;
    queue_uploads_long(g);
    if (new_effect(g, 0x10u, 0x22u)) {
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)(obj8(g, PLAYER_ATTR) & 0x70u));
        set_ram8(g, WRAM_SPRITE_SET_ATTR + 155u, 0x30u);
        set_ram8(g, WRAM_SPRITE_SET_TILE + 155u, 0x10u);
        put_at_player(g);
    }
    narrow_indexes(g);
}

ROUTINE(compare_water_level) {
    uint16_t level = ram16(g, WRAM_WATER_LEVEL);
    g->z = level == 0u;
    if (level != 0u) {
        g->c = level >= obj16(g, PLAYER_Y);
        g->z = level == obj16(g, PLAYER_Y);
    }
}

ROUTINE(set_water_gravity) {
    g->x = 0x40u;
    compare_water_level(g);
    if (g->z) {
        return;
    }
    if (!g->c) {
        g->x = 0x20u;
    }
    set_obj8(g, PLAYER_Y_ACCEL, (uint8_t)g->x);
}

ROUTINE(spawn_splash) {
    uint8_t kind = (uint8_t)g->a;
    set_ram8(g, 0u, kind);
    find_effect_slot(g);
    if (g->z) {
        play_sound_centred(g, SOUND_SPLASH);
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
        set_field8(g, g->x, OBJ_PARAM, kind);
        set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
        set_field16(g, g->x, OBJ_Y, ram16(g, WRAM_WATER_LEVEL));
    }
    narrow_indexes(g);
}

ROUTINE(check_water_line) {
    uint16_t level = ram16(g, WRAM_WATER_LEVEL);
    uint16_t last;
    if (level == 0u) {
        return;
    }
    last = obj16(g, PLAYER_LAST_Y);
    if (level < obj16(g, PLAYER_Y)) {
        if (level >= last) {
            set_obj8(g, PLAYER_DRIP_TIMER, 0x20u);
            set_a8(g, 0u);
            spawn_splash(g);
        }
    } else if (level < last) {
        set_a8(g, 1u);
        spawn_splash(g);
    }
}

static void splash_on_entering(Game *g) {
    uint16_t fall;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    play_sound_centred(g, SOUND_SPLASH);
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
    g->y = 1u;
    fall = (uint16_t)(obj16(g, PLAYER_Y) - obj16(g, PLAYER_LAST_Y));
    if (fall == 0u || (fall & 0x8000u) == 0u) {
        set_obj8(g, PLAYER_DRIP_TIMER, 0x20u);
        g->y = 0u;
    }
    set_field8(g, g->x, OBJ_PARAM, (uint8_t)g->y);
    set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
    set_field16(g, g->x, OBJ_Y, (uint16_t)((obj8(g, PLAYER_PROBE_Y) + obj16(g, PLAYER_Y)) & 0xFFF0u));
}

static uint8_t probe_at(Game *g, uint8_t across, uint8_t down) {
    set_obj8(g, PLAYER_PROBE_X, across);
    set_obj8(g, PLAYER_PROBE_Y, down);
    player_probe(g);
    return (uint8_t)g->a;
}

ROUTINE(check_water_tile) {
    set_obj8(g, PLAYER_WATER_HISTORY, (uint8_t)(obj8(g, PLAYER_WATER_HISTORY) << 1));
    if (probe_at(g, 0u, 8u) == WATER_TILE_SURFACE && obj8(g, PLAYER_HEALTH) != 0u) {
        set_bits(g, PLAYER_WATER_HISTORY, 1u);
        if ((obj8(g, PLAYER_WATER_HISTORY) & 2u) == 0u) {
            splash_on_entering(g);
        }
    }
    narrow_indexes(g);
}

static void spawn_drop(Game *g) {
    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
    set_field8(g, g->x, OBJ_PARAM, 2u);
    random(g);
    set_field16(g, g->x, OBJ_X, (uint16_t)((g->a & 0x0Fu) + obj16(g, PLAYER_X) - 8u));
    random(g);
    set_field16(g, g->x, OBJ_Y, (uint16_t)((g->a & 0x07u) + obj16(g, PLAYER_Y) + 8u));
}

ROUTINE(spawn_drips) {
    uint8_t timer = obj8(g, PLAYER_DRIP_TIMER);
    if (timer != 0u) {
        timer--;
        set_obj8(g, PLAYER_DRIP_TIMER, timer);
        if ((timer & 3u) == 0u) {
            for (g->y = 3u; g->y != 0u; g->y--) {
                find_effect_slot(g);
                if (!g->z) {
                    break;
                }
                activate_slot(g);
                spawn_drop(g);
            }
        }
    }
    narrow_indexes(g);
}

ROUTINE(spawn_breath) {
    uint8_t wet = obj8(g, PLAYER_UNDERWATER);
    set_a8(g, wet);
    if (wet != 0u) {
        uint8_t health = obj8(g, PLAYER_HEALTH);
        set_a8(g, health);
        if (health != 0u) {
            uint8_t timer = (uint8_t)(obj8(g, PLAYER_BUBBLE_TIMER) + 1u);
            set_obj8(g, PLAYER_BUBBLE_TIMER, timer);
            set_a8(g, timer);
            if (timer >= 0x3Cu) {
                find_effect_slot(g);
                if (g->z) {
                    uint32_t across;
                    uint16_t height;
                    activate_slot(g);
                    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
                    set_field8(g, g->x, OBJ_PARAM, 3u);
                    across = (uint32_t)(facing_right(g) ? 0x0007u : 0xFFF9u) + obj16(g, PLAYER_X);
                    set_field16(g, g->x, OBJ_X, (uint16_t)across);
                    height = (uint16_t)(obj16(g, PLAYER_Y) + 0xFFFAu + (across >> 16));
                    set_field16(g, g->x, OBJ_Y, height);
                    set_a8(g, (uint8_t)height);
                }
                set_obj8(g, PLAYER_BUBBLE_TIMER, 0u);
            }
        }
    }
    narrow_indexes(g);
}

static bool may_raise_dust(Game *g) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        return false;
    }
    compare_water_level(g);
    return g->z || g->c;
}

ROUTINE(spawn_slide_dust) {
    if ((obj8(g, PLAYER_UNDERWATER) & 1u) == 0u && obj8(g, PLAYER_WALL_SLIDE_DELAY) == 0u && may_raise_dust(g)
        && new_effect(g, 0x10u, 0x0Du)) {
        uint16_t side = (obj8(g, PLAYER_TIMER) & 0x40u) != 0u ? 0x000Cu : 0xFFF4u;
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0xF1u) | 0x04u));
        set_field16(g, g->x, OBJ_Y, (uint16_t)(obj16(g, PLAYER_Y) + 0x0Cu));
        random(g);
        set_field16(g, g->x, OBJ_X, (uint16_t)(side + (g->a & 3u) + obj16(g, PLAYER_X)));
    }
    narrow_indexes(g);
}

ROUTINE(spawn_dash_dust) {
    if ((obj8(g, PLAYER_UNDERWATER) & 1u) == 0u && obj8(g, PLAYER_DUST_COUNT) < 6u && may_raise_dust(g)) {
        check_dust_floor(g);
        if (!g->z) {
            find_effect_slot(g);
            if (g->z) {
                add_one(g, PLAYER_DUST_COUNT);
                activate_slot(g);
                set_field8(g, g->x, OBJ_TYPE, 0x31u);
                set_field8(g, g->x, OBJ_PARAM, 0u);
                set_field8(g, g->x, OBJ_ATTR, obj8(g, PLAYER_ATTR));
                set_field16(g, g->x, OBJ_Y, (uint16_t)(obj16(g, PLAYER_Y) + 0x0Fu));
                set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
            }
        }
    }
    narrow_indexes(g);
}

ROUTINE(check_dust_floor) {
    set_obj8(g, PLAYER_PROBE_X, 0u);
    set_obj8(g, PLAYER_PROBE_Y, 0x22u);
    probe_terrain_long(g);
    g->z = (uint8_t)g->a == QUICKSAND_TILE;
    if (!g->z) {
        set_obj8(g, PLAYER_PROBE_Y, 0x10u);
        probe_terrain_long(g);
        g->z = (uint8_t)g->a == QUICKSAND_TILE;
    }
}

ROUTINE(spawn_after_image) {
    uint8_t kind = (uint8_t)g->a;
    set_ram8(g, 0u, kind);
    find_effect_slot(g);
    if (g->z) {
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0x0Bu);
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)(obj8(g, PLAYER_LOOK) | obj8(g, PLAYER_FACING)));
        set_field8(g, g->x, OBJ_PARAM, kind);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static uint16_t brighter(uint16_t colour, uint16_t channel, uint16_t one) {
    uint16_t level = (uint16_t)(colour & channel);
    return level == channel ? level : (uint16_t)(level + one);
}

ROUTINE(fade_palette_white) {
    for (uint32_t at = 0u; at < PALETTE_BYTES; at += 2u) {
        uint16_t colour = ram16(g, WRAM_PALETTE + at);
        set_ram16(g, WRAM_PALETTE + at, (uint16_t)(brighter(colour, 0x001Fu, 0x0001u)
            | brighter(colour, 0x03E0u, 0x0020u) | brighter(colour, 0x7C00u, 0x0400u)));
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->x = 0xFEu;
    g->y &= 0xFFu;
}

ROUTINE(set_palette_1) {
    set_obj8(g, DRAW_LAYER, 2u);
}

static uint8_t box_byte(Game *g, uint16_t box, uint16_t at) {
    return mem8(g, 0x060000u + (uint16_t)(box + at));
}

ROUTINE(probe_spikes_ahead) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    uint8_t reach = (uint8_t)(box_byte(g, box, 7u) + 8u);
    if ((obj8(g, PLAYER_NEXT_FACING) & FACING_RIGHT) == 0u) {
        reach = (uint8_t)(0u - reach);
    }
    set_obj8(g, PLAYER_PROBE_X, (uint8_t)(reach + box_byte(g, box, 5u)));
    set_obj8(g, PLAYER_PROBE_Y, (uint8_t)(box_byte(g, box, 6u) + box_byte(g, box, 8u) - box_byte(g, box, 9u)));
    g->x = box;
    player_probe(g);
    narrow_indexes(g);
}

ROUTINE(apply_push_speed) {
    uint16_t push = obj16(g, PLAYER_PUSH_X_SPEED);
    uint32_t low = (uint32_t)push + obj16(g, PLAYER_X_SUB);
    set_obj16(g, PLAYER_X_SUB, (uint16_t)low);
    set_obj8(g, PLAYER_X + 1u, (uint8_t)(obj8(g, PLAYER_X + 1u) + ((push & 0x8000u) ? 0xFFu : 0u) + (low >> 16)));
}

ROUTINE(check_dash_held) {
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 0x40u) == 0u) {
        g->z = !held(g, facing_right(g) ? PAD_RIGHT : PAD_LEFT);
    } else if (held(g, facing_right(g) ? PAD_LEFT : PAD_RIGHT)) {
        g->z = true;
    } else {
        g->z = (obj8(g, PLAYER_PAD_HELD) & 0x80u) == 0u;
    }
}

ROUTINE(player_collide) {
    uint16_t page = g->dp;
    g->dp = 0x09D8u;
    if (obj8(g, PLAYER_TERRAIN_OFF) == 0u) {
        collide_terrain(g);
    }
    g->dp = page;
}

ROUTINE(player_collide_long) {
    player_collide(g);
}

ROUTINE(player_probe) {
    if (obj8(g, PLAYER_SHOT_FLAGS) & 0x10u) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    probe_terrain_long(g);
}

ROUTINE(start_armour_sprites) {
    uint8_t armour = ram8(g, WRAM_ARMOUR);
    set_obj8(g, PLAYER_SPRITE_SET, (armour & 1u) != 0u ? 0x18u : 0u);
    for (uint8_t part = 0u; part < 3u; part++) {
        uint16_t slot = (uint16_t)(ARMOUR_SLOTS + part * 0x20u);
        if (((armour >> (part + 1u)) & 1u) != 0u) {
            set_field8(g, slot, OBJ_ACTIVE, (uint8_t)(field8(g, slot, OBJ_ACTIVE) + 1u));
            set_field8(g, slot, OBJ_TYPE, 0u);
            set_field8(g, slot, OBJ_STATE, 0u);
            set_field8(g, slot, OBJ_PARAM, part);
            set_field8(g, slot, OBJ_GROUP, 0x5Du);
        }
    }
}

ROUTINE(spawn_wall_kick_spark) {
    if (new_effect(g, 0x10u, 0x0Eu)) {
        uint16_t side = facing_right(g) ? 0x000Eu : 0xFFF2u;
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0xF1u) | 0x04u));
        set_field16(g, g->x, OBJ_X, (uint16_t)(side + obj16(g, PLAYER_X)));
        g->y = obj8(g, PLAYER_WALL_KICK_KIND);
        set_field16(g, g->x, OBJ_Y,
                    (uint16_t)(signed_byte(rom8(g, SPAWN_WALL_KICK_SPARK_DATA + g->y)) + obj16(g, PLAYER_Y)));
    }
    narrow_indexes(g);
}

ROUTINE(set_standing_hitbox) {
    set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
}

ROUTINE(spawn_hurt_flash) {
    find_effect_slot(g);
    if (g->z) {
        set_field8(g, g->x, OBJ_ACTIVE, (uint8_t)(field8(g, g->x, OBJ_ACTIVE) - 1u));
        set_field8(g, g->x, OBJ_TYPE, 0x10u);
        set_field8(g, g->x, OBJ_PARAM, 0x11u);
        set_field8(g, g->x, OBJ_ATTR, obj8(g, PLAYER_ATTR));
        put_at_player(g);
    }
    narrow_indexes(g);
}

ROUTINE(spawn_charge_effect) {
    find_shot_effect_slot(g);
    if (g->z) {
        set_field8(g, g->x, OBJ_ACTIVE, (uint8_t)(field8(g, g->x, OBJ_ACTIVE) - 1u));
        set_field8(g, g->x, OBJ_TYPE, 1u);
    }
    narrow_indexes(g);
}

ROUTINE(load_weapon_palette) {
    g->y = (uint16_t)(obj8(g, PLAYER_WEAPON) + 0x100u);
    load_palette_set(g);
    narrow_indexes(g);
    set_ram8(g, WRAM_PALETTE_DIRTY, 0u);
    add_ram8(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
}

static bool ladder_at(Game *g, uint8_t across) {
    set_obj8(g, PLAYER_PROBE_X, across);
    player_probe(g);
    return (uint8_t)g->a == LADDER_TILE;
}

ROUTINE(check_ladder) {
    bool found;
    set_obj8(g, PLAYER_PROBE_Y, 0u);
    found = ladder_at(g, 0u) || ladder_at(g, 8u) || ladder_at(g, 0xF8u);
    set_obj8(g, PLAYER_LADDER_OFFSET, obj8(g, PLAYER_PROBE_X));
    g->z = found;
}

ROUTINE(hold_fire_for_strike_chain) {
    if (obj8(g, PLAYER_WEAPON) == 0x0Cu && obj8(g, PLAYER_SHOT_COUNT) != 0u
        && ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u) {
        set_bits(g, PLAYER_PAD_PRESSED + 1u, PAD_SHOOT);
    }
}

ROUTINE(repeat_fire_bubble_splash) {
    if (obj8(g, PLAYER_WEAPON) == 4u && held(g, PAD_SHOOT) && obj8(g, PLAYER_BIG_SHOT_COUNT) == 0u
        && obj8(g, PLAYER_CHARGE_FLASH_LEVEL) != 1u && count_down(g, PLAYER_REPEAT_FIRE_TIMER) == 0u) {
        set_obj8(g, PLAYER_REPEAT_FIRE_TIMER, 2u);
        set_bits(g, PLAYER_PAD_PRESSED + 1u, PAD_SHOOT);
    }
}

static void gather_silk_ring(Game *g) {
    for (g->y = 8u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_one(g, PLAYER_SHOT_COUNT);
        add_one(g, PLAYER_SHIELD_COUNT);
        add_one(g, PLAYER_SHOT_LIMIT);
        add_one(g, PLAYER_BIG_SHOT_COUNT);
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0x12u);
        set_field8(g, g->x, OBJ_PARAM, (uint8_t)g->y);
        put_at_player(g);
    }
    narrow_indexes(g);
}

ROUTINE(fire_silk_shot_ring) {
    if (obj8(g, PLAYER_WEAPON) != 6u || obj8(g, PLAYER_CHARGE_STATE) == 0u
        || obj8(g, PLAYER_CHARGE_FLASH_LEVEL) != 1u || pressed(g, PAD_SHOOT)) {
        return;
    }
    if (!held(g, PAD_SHOOT) && ram8(g, SILK_AMMO_RELEASE) != 0u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        load_weapon_palette(g);
        return;
    }
    if (obj8(g, PLAYER_SHIELD_COUNT) != 0u) {
        check_silk_shield_held_long(g);
        if (g->z) {
            return;
        }
    }
    if (obj8(g, PLAYER_SHIELD_COUNT) == 0u) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x3Fu) == 0u) {
            return;
        }
        gather_silk_ring(g);
    }
    set_bits(g, PLAYER_PAD_PRESSED + 1u, PAD_SHOOT);
}

ROUTINE(play_shot_sound) {
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    uint8_t level = obj8(g, PLAYER_SHOT_LEVEL);
    uint16_t x = g->x;
    uint8_t sound;
    g->y &= 0xFFu;
    if (weapon == 0u && (level == 2u || level == 6u || level == 8u)) {
        sound = level == 2u ? 4u : 5u;
    } else {
        g->x = (uint8_t)((level == 4u ? 1u : 0u) + weapon);
        sound = rom8(g, PLAY_SHOT_SOUND_DATA + g->x);
        if (sound & 0x80u) {
            set_a8(g, sound);
            g->x = x;
            return;
        }
    }
    g->x &= 0xFFu;
    play_sound_centred(g, sound);
    g->x = x;
}
