#include "helpers.h"

#define BOX_BANK 0x060000u
#define PLAYER_SLOT WRAM_PLAYER_ACTIVE
#define VEHICLE_SLOT WRAM_VEHICLE_ACTIVE
#define VEHICLE_PUSH_SIDE (WRAM_VEHICLE_ACTIVE + 0x33u)
#define VEHICLE_PUSH_SPEED (WRAM_VEHICLE_ACTIVE + 0x3Fu)
#define SHOT_DRAGGED_OBJECT 0x38u
#define SHOT_HIT_X 0x33u
#define SHOT_HIT_Y 0x35u
#define TILE_KIND 0x3Fu
#define FIRST_SOLID_TILE 0x33u
#define PASSABLE_WALL_TILE 0x36u
#define ARMOUR_BLOCK_TILE 0x3Cu
#define FACING_LEFT 0x40u
#define GIGA_FULL 0x1C00u
#define GIGA_FILLED_BITS 0xC000u

#define OVERLAP_X 0x00u
#define OVERLAP_Y 0x02u
#define OTHER_X 0x04u
#define OTHER_Y 0x06u
#define OTHER_ATTR 0x08u
#define OWN_ATTR 0x09u
#define OFFSET 0x0Au
#define OWN_X 0x0Cu
#define OWN_Y 0x0Eu
#define SIDE 0x10u

static uint8_t box8(Game *g, uint16_t box, uint32_t part) {
    return mem8(g, BOX_BANK + box + part);
}

ROUTINE(clear_player_landing) {
    uint8_t pass = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    set_a8(g, pass);
    if (pass & 0x80u) {
        set_ram16(g, WRAM_PLAYER_PUSH_X_SPEED, 0u);
    }
}

static uint8_t probe_at(Game *g, uint32_t field, int value) {
    set_obj8(g, field, (uint8_t)value);
    probe_terrain(g);
    set_a8(g, (uint8_t)(g->a & TILE_KIND));
    return (uint8_t)g->a;
}

ROUTINE(check_ceiling) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    set_obj8(g, PLAYER_PROBE_Y, (uint8_t)(box8(g, box, 6u) - box8(g, box, 8u) - 2u));
    uint8_t tile = probe_at(g, PLAYER_PROBE_X, box8(g, box, 5u));
    if (tile < FIRST_SOLID_TILE) {
        box = obj16(g, PLAYER_HITBOX);
        tile = probe_at(g, PLAYER_PROBE_X, box8(g, box, 5u) + box8(g, box, 7u));
    }
    if (tile < FIRST_SOLID_TILE) {
        box = obj16(g, PLAYER_HITBOX);
        tile = probe_at(g, PLAYER_PROBE_X, box8(g, box, 5u) - box8(g, box, 7u));
    }
    g->c = tile >= FIRST_SOLID_TILE;
    if (g->c && tile == ARMOUR_BLOCK_TILE) {
        set_a8(g, ram8(g, WRAM_ARMOUR));
        g->c = (g->a & 1u) == 0u;
    }
    g->y &= 0xFFu;
}

ROUTINE(check_wall_ahead) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    uint8_t reach = (uint8_t)(box8(g, box, 7u) + 1u);
    if (!(obj8(g, PLAYER_ATTR) & FACING_LEFT)) {
        reach = (uint8_t)(0u - reach);
    }
    set_obj8(g, PLAYER_PROBE_X, (uint8_t)(reach + box8(g, box, 5u)));
    uint8_t tile = probe_at(g, PLAYER_PROBE_Y, box8(g, box, 6u) + box8(g, box, 8u) - box8(g, box, 9u));
    if (tile < FIRST_SOLID_TILE) {
        box = obj16(g, PLAYER_HITBOX);
        tile = probe_at(g, PLAYER_PROBE_Y, box8(g, box, 6u) - box8(g, box, 8u) + box8(g, box, 9u));
    }
    g->c = tile >= FIRST_SOLID_TILE;
    g->y &= 0xFFu;
}

ROUTINE(touch_player) {
    bool carry = g->c;
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (g->c) {
        uint8_t contact = (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) | 0xC0u);
        g->y = ram16(g, OVERLAP_X);
        if (g->y & 0x8000u) {
            contact &= (uint8_t)~0x40u;
        }
        set_ram8(g, WRAM_PLAYER_CONTACT, contact);
    }
    g->c = carry;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(check_walls) {
    check_wall_right(g);
    if (g->c) {
        g->y = 0u;
        return;
    }
    check_wall_left(g);
    if (g->c) {
        g->y = 0x40u;
    }
}

static bool overflowed(uint8_t left, uint8_t right) {
    return ((left ^ right) & (left ^ (uint8_t)(left - right)) & 0x80u) != 0u;
}

static void check_wall(Game *g, uint8_t reach) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    set_obj8(g, PLAYER_PROBE_X, (uint8_t)(reach + box8(g, box, 5u)));
    set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
    uint8_t low = (uint8_t)(box8(g, box, 6u) + box8(g, box, 8u));
    uint8_t edge = box8(g, box, 9u);
    bool overflow = overflowed(low, edge);
    uint8_t tile = probe_at(g, PLAYER_PROBE_Y, low - edge);
    bool clear = false;
    if (tile != ARMOUR_BLOCK_TILE && tile < FIRST_SOLID_TILE) {
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        box = obj16(g, PLAYER_HITBOX);
        tile = probe_at(g, PLAYER_PROBE_Y, box8(g, box, 6u));
        if (tile < FIRST_SOLID_TILE) {
            add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
            box = obj16(g, PLAYER_HITBOX);
            uint8_t middle = box8(g, box, 6u);
            uint8_t half = box8(g, box, 8u);
            overflow = overflowed(middle, half);
            tile = probe_at(g, PLAYER_PROBE_Y, middle - half);
            clear = tile < FIRST_SOLID_TILE;
        }
    } else if (tile == ARMOUR_BLOCK_TILE) {
        g->c = true;
        g->v = true;
        g->y &= 0xFFu;
        return;
    }
    if (clear || tile == PASSABLE_WALL_TILE) {
        g->c = false;
        g->v = overflow;
    } else {
        g->c = true;
        g->v = false;
    }
    g->y &= 0xFFu;
}

ROUTINE(check_wall_right) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    check_wall(g, (uint8_t)(box8(g, box, 7u) + 8u));
}

ROUTINE(check_wall_left) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    check_wall(g, (uint8_t)(0u - box8(g, box, 7u) - 8u));
}

ROUTINE(slope_to_frame) {
    uint8_t tile = obj8(g, OBJ_FLOOR_TILE);
    uint8_t frame = 4u;
    if (tile != 0u) {
        static const uint8_t limits[] = {3u, 5u, 9u, 13u};
        frame = 0u;
        for (int i = 0; i < 4 && !((uint8_t)(tile - limits[i]) & 0x80u); i++) {
            frame++;
        }
    }
    set_a8(g, frame);
}

ROUTINE(slope_to_facing_frame) {
    bool moving = obj16(g, OBJ_X_SPEED) != 0u;
    slope_to_frame(g);
    uint8_t frame = (uint8_t)g->a;
    bool mirrored = moving ? (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u : (obj8(g, OBJ_ATTR) & FACING_LEFT) != 0u;
    g->c = frame >= 4u;
    if (frame == 4u) {
        if (moving ? mirrored : !mirrored) {
            set_a8(g, 5u);
        }
    } else if (moving ? !mirrored : mirrored) {
        g->x = frame;
        set_a8(g, rom8(g, SLOPE_TO_FACING_FRAME_DATA + frame));
    }
}

static void answer(Game *g, uint8_t value) {
    set_a8(g, value);
    g->z = value == 0u;
    g->n = (value & 0x80u) != 0u;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void armour_and_giga(Game *g) {
    g->a = g->dp;
    if (g->dp >= 0x1318u) {
        uint16_t energy = ram16(g, WRAM_GIGA_ENERGY) & 0x3FFFu;
        g->a = energy;
        if (energy < GIGA_FULL) {
            add_ram16(g, 1u, 1);
            uint32_t type = obj8(g, OBJ_TYPE) * 2u;
            uint16_t gained = (uint16_t)(energy + rom16(g, CONTACT_DAMAGE + type));
            if (gained >= GIGA_FULL) {
                add_ram16(g, 1u, -2);
                g->a = 0x18u;
                sound_queue_centred_long(g);
                gained = GIGA_FULL;
            }
            g->a = (uint16_t)(gained | GIGA_FILLED_BITS);
            set_ram16(g, WRAM_GIGA_ENERGY, g->a);
        }
    }
    armour_reduce_damage(g);
}

ROUTINE(damage_player) {
    uint8_t damage = obj8(g, OBJ_DAMAGE);
    if (damage == 0u || (damage & 0x80u)) {
        answer(g, 1u);
        return;
    }
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
    add_ram8(g, WRAM_PLAYER_HURT_OFF, 1);
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Eu);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram16(g, 0u, damage);
    set_a8(g, damage);
    if (ram8(g, WRAM_ARMOUR) & 4u) {
        armour_and_giga(g);
    }
    uint8_t note = ram8(g, 1u);
    if (!(note & 0x80u)) {
        set_a8(g, note ? 0x0Eu : 0x0Du);
        sound_queue_centred_long(g);
    }
    uint8_t health = (uint8_t)((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
    if (health == 0u || (health & 0x80u)) {
        health = 0u;
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, (uint8_t)(health | 0x80u));
    g->y = obj16(g, OBJ_X);
    set_ram8(g, WRAM_PLAYER_FACING, g->y >= ram16(g, WRAM_PLAYER_X) ? 0x40u : 0u);
    answer(g, 1u);
}

ROUTINE(armour_reduce_damage) {
    uint8_t damage = (uint8_t)(ram8(g, 0u) - 1u);
    if (damage < 1u) {
        damage = 1u;
    }
    if (damage >= 5u) {
        damage--;
    }
    set_ram8(g, 0u, damage);
    set_a8(g, damage);
}

ROUTINE(damage_vehicle) {
    uint8_t damage = obj8(g, OBJ_DAMAGE);
    if (damage & 0x80u) {
        answer(g, damage);
        return;
    }
    add_ram8(g, WRAM_VEHICLE_INVULNERABLE, 1);
    set_ram8(g, WRAM_VEHICLE_DAMAGE, 0x79u);
    uint8_t health = (uint8_t)((ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu) - damage);
    if (health & 0x80u) {
        health = 0u;
    }
    set_ram8(g, WRAM_VEHICLE_HEALTH, (uint8_t)(health | 0x80u));
    answer(g, 1u);
}

ROUTINE(damage_vehicle_push) {
    uint8_t damage = obj8(g, OBJ_DAMAGE);
    if (damage & 0x80u) {
        answer(g, damage);
        return;
    }
    g->y = obj16(g, OBJ_X);
    uint8_t side = g->y >= ram16(g, WRAM_VEHICLE_X) ? 0x40u : 0u;
    add_ram8(g, WRAM_VEHICLE_INVULNERABLE, 1);
    set_ram8(g, WRAM_VEHICLE_DAMAGE, 0x79u);
    set_ram8(g, VEHICLE_PUSH_SIDE, side);
    uint8_t push = damage < 8u ? damage : 7u;
    if (side & 0x40u) {
        push = (uint8_t)(0u - push);
    }
    set_ram8(g, VEHICLE_PUSH_SPEED, push);
    uint8_t health = (uint8_t)((ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu) - damage);
    if (health & 0x80u) {
        health = 0u;
    }
    set_ram8(g, WRAM_VEHICLE_HEALTH, (uint8_t)(health | 0x80u));
    answer(g, 1u);
}

ROUTINE(hurt_player_on_touch) {
    if (obj8(g, OBJ_HEALTH) == 0u) {
        answer(g, 0u);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u || ram8(g, WRAM_BOSS_BEATEN) != 0u) {
        answer(g, 0u);
        return;
    }
    if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u && ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) == 0u) {
        g->x = PLAYER_SLOT;
        check_overlap(g);
        if (g->c) {
            damage_player(g);
            return;
        }
    } else if (ram8(g, VEHICLE_SLOT) != 0u && ram8(g, WRAM_VEHICLE_INVULNERABLE) == 0u) {
        g->x = VEHICLE_SLOT;
        check_overlap(g);
        if (g->c) {
            if (ram8(g, WRAM_VEHICLE_TYPE) != 0u) {
                damage_vehicle(g);
            } else {
                damage_vehicle_push(g);
            }
            return;
        }
    }
    answer(g, 0u);
}

static bool can_be_hit(Game *g) {
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_obj8(g, OBJ_HEALTH, health);
    set_a8(g, health);
    if (health == 0u) {
        return false;
    }
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        set_a8(g, obj8(g, OBJ_INVULNERABLE));
        return false;
    }
    set_a8(g, obj8(g, OBJ_VISIBLE));
    return (uint8_t)g->a != 0u;
}

static void mark_shot(Game *g, uint16_t shot, uint8_t state) {
    set_ram8(g, (uint16_t)(shot + OBJ_STATE), state);
    set_ram8(g, (uint16_t)(shot + OBJ_SUB_STATE), 0u);
    set_ram8(g, (uint16_t)(shot + OBJ_STEP), 0u);
}

static void spend_shot(Game *g, uint16_t shot) {
    add_ram8(g, (uint16_t)(shot + OBJ_INVULNERABLE), 1);
}

ROUTINE(shot_reflected) {
    uint16_t shot = ram16(g, 0u);
    g->x = shot;
    set_ram8(g, (uint16_t)(shot + OBJ_STATE), 4u);
    set_ram8(g, (uint16_t)(shot + OBJ_SUB_STATE), 0u);
    uint8_t type = ram8(g, (uint16_t)(shot + OBJ_TYPE));
    if (type != 4u && type != 0x0Fu) {
        spend_shot(g, shot);
    }
    set_ram8(g, 4u, 0u);
    add_ram8(g, 5u, 1);
    set_a8(g, 0x2Au);
    sound_queue_at_object_long(g);
}

ROUTINE(shot_stopped) {
    g->x = ram16(g, 0u);
    set_a8(g, 8u);
    set_ram8(g, (uint16_t)(g->x + OBJ_STATE), 8u);
}

static void damage_by_shot(Game *g, uint16_t shot, uint32_t entry) {
    uint8_t damage = rom8(g, SHOT_DAMAGE + entry);
    if (damage == 0u) {
        set_ram8(g, 4u, 0u);
    }
    uint8_t kind = ram8(g, WRAM_HIT_SHOT_TYPE);
    set_a8(g, kind);
    if (kind == 0x19u || kind == 0x1Au) {
        set_a8(g, 0x34u);
        sound_queue_at_object_long(g);
    }
    uint8_t health = (uint8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - rom8(g, SHOT_DAMAGE + entry));
    if (health != 0u && !(health & 0x80u)) {
        set_obj8(g, OBJ_HEALTH, health);
        set_a8(g, 0x20u);
        sound_queue_at_object_long(g);
        mark_shot(g, shot, 8u);
        if (ram8(g, (uint16_t)(shot + OBJ_TYPE)) != 0x0Fu) {
            spend_shot(g, shot);
        }
    } else {
        set_obj8(g, OBJ_HEALTH, 0u);
        set_ram8(g, 4u, 0xFFu);
        set_ram8(g, (uint16_t)(shot + OBJ_STATE), 6u);
    }
    set_obj8(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) | 0x80u);
}

ROUTINE(take_hit) {
    uint16_t shot = g->x;
    set_ram16(g, WRAM_HIT_SHOT, shot);
    uint16_t type = ram8(g, (uint16_t)(shot + OBJ_TYPE));
    set_ram16(g, 0u, type);
    if (type == 7u) {
        set_ram16(g, (uint16_t)(shot + SHOT_DRAGGED_OBJECT), g->dp);
    }
    uint16_t entry = (uint16_t)(rom16(g, SHOT_DAMAGE + obj8(g, OBJ_WEAKNESS) * 2u) + ram16(g, 0u));
    set_ram8(g, 5u, 0u);
    set_ram8(g, WRAM_HIT_SHOT_TYPE, ram8(g, 0u));
    set_ram8(g, 4u, 1u);
    uint8_t damage = rom8(g, SHOT_DAMAGE + entry);
    g->a = damage;
    g->y = entry;
    if (damage & 0x80u) {
        set_ram16(g, 0u, shot);
        g->x = damage & 0x7Fu;
        switch (g->x) {
        case 0u: shot_reflected(g); break;
        case 2u: shot_stopped(g); break;
        default: break;
        }
        shot = ram16(g, 0u);
    } else {
        damage_by_shot(g, shot, entry);
    }
    set_ram8(g, WRAM_HIT_SIDE, 0u);
    uint16_t speed = ram16(g, (uint16_t)(shot + OBJ_X_SPEED));
    bool from_right = speed != 0u ? (speed & 0x8000u) != 0u : ram16(g, (uint16_t)(shot + OBJ_X)) >= obj16(g, OBJ_X);
    if (from_right) {
        set_ram8(g, WRAM_HIT_SIDE, 0x40u);
    }
    uint8_t result = ram8(g, 4u);
    uint8_t deflected = ram8(g, 5u);
    g->x = shot;
    find_hit_point(g);
    set_ram16(g, (uint16_t)(shot + SHOT_HIT_X), ram16(g, 0u));
    set_ram16(g, (uint16_t)(shot + SHOT_HIT_Y), ram16(g, 2u));
    g->a = (uint16_t)(ram16(g, 2u) & 0xFF00u);
    answer(g, result);
    g->v = deflected != 0u;
    g->x = (uint8_t)shot;
}

ROUTINE(take_shot_hits) {
    g->v = false;
    if (can_be_hit(g)) {
        for (uint16_t shot = 0x10D8u; shot < 0x1318u; shot = (uint16_t)(shot + 0x40u)) {
            g->x = shot;
            if (ram8(g, shot) != 0u && ram8(g, (uint16_t)(shot + OBJ_INVULNERABLE)) == 0u) {
                check_overlap(g);
                if (g->c) {
                    take_hit(g);
                    return;
                }
            }
            g->a = (uint16_t)(shot + 0x40u);
            g->v = false;
        }
    }
    answer(g, 0u);
}

ROUTINE(touch_enemies) {
    if (can_be_hit(g)) {
        for (uint16_t enemy = 0x0D18u; enemy < 0x10D8u; enemy = (uint16_t)(enemy + 0x40u)) {
            g->x = enemy;
            set_ram16(g, 0u, g->dp);
            if (enemy != g->dp && ram8(g, enemy) != 0u && ram8(g, (uint16_t)(enemy + OBJ_INVULNERABLE)) == 0u) {
                check_overlap(g);
                if (g->c) {
                    uint8_t type = ram8(g, (uint16_t)(enemy + OBJ_TYPE));
                    set_a8(g, type);
                    g->z = type == 0u;
                    set_ram16(g, 0u, enemy);
                    g->x &= 0xFFu;
                    g->y &= 0xFFu;
                    return;
                }
            }
            g->a = (uint16_t)(enemy + 0x40u);
        }
    }
    g->z = true;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(touch_enemy_shots) {
    if (obj8(g, OBJ_INVULNERABLE) == 0u && obj8(g, OBJ_VISIBLE) != 0u) {
        for (uint16_t shot = 0x1318u; shot < 0x1518u; shot = (uint16_t)(shot + 0x40u)) {
            g->x = shot;
            if (ram8(g, shot) != 0u) {
                check_overlap(g);
                if (g->c) {
                    if (ram8(g, (uint16_t)(shot + OBJ_WEAKNESS)) != 0u) {
                        set_ram16(g, shot, 0u);
                        set_ram16(g, (uint16_t)(shot + 2u), 0u);
                        set_ram16(g, (uint16_t)(shot + OBJ_VISIBLE), 0u);
                        set_ram16(g, (uint16_t)(shot + OBJ_CONTACT), 0u);
                        answer(g, 1u);
                    } else {
                        g->n = true;
                        g->z = true;
                        g->x &= 0xFFu;
                        g->y &= 0xFFu;
                    }
                    return;
                }
            }
            g->a = (uint16_t)(shot + 0x40u);
        }
    }
    answer(g, 0u);
}

static uint16_t signed_part(Game *g, uint16_t box, uint32_t part) {
    return (uint16_t)(int16_t)(int8_t)box8(g, box, part);
}

static uint16_t measure_axis(Game *g, uint32_t overlap, uint32_t other, uint16_t apart) {
    if (apart & 0x8000u) {
        set_ram16(g, SIDE, 0xFFFFu);
        apart = (uint16_t)(0u - apart);
    }
    set_ram16(g, other, apart);
    uint16_t size = ram16(g, overlap);
    uint16_t depth = (uint16_t)(size - apart + 1u);
    g->c = size >= apart;
    set_ram16(g, other, depth);
    g->v = ram8(g, SIDE) != 0u;
    if (!(ram8(g, SIDE) & 0x80u)) {
        depth = (uint16_t)(0u - depth);
    }
    set_ram16(g, overlap, depth);
    return depth;
}

ROUTINE(check_overlap) {
    uint16_t own = obj16(g, OBJ_HITBOX);
    uint16_t other = own ? ram16(g, (uint16_t)(g->x + OBJ_HITBOX)) : 0u;
    if (other == 0u) {
        g->c = false;
        return;
    }
    set_ram16(g, OTHER_X, ram16(g, (uint16_t)(g->x + OBJ_X)));
    set_ram16(g, OTHER_Y, ram16(g, (uint16_t)(g->x + OBJ_Y)));
    set_ram16(g, OWN_X, obj16(g, OBJ_X));
    set_ram16(g, OWN_Y, obj16(g, OBJ_Y));
    set_ram8(g, OTHER_ATTR, ram8(g, (uint16_t)(g->x + OBJ_ATTR)));
    set_ram8(g, OWN_ATTR, obj8(g, OBJ_ATTR));
    set_ram16(g, OVERLAP_X, (uint8_t)(box8(g, own, 2u) + box8(g, other, 2u)));
    set_ram16(g, OVERLAP_Y, (uint8_t)(box8(g, own, 3u) + box8(g, other, 3u)));
    uint16_t shift = signed_part(g, other, 0u);
    if (ram8(g, OTHER_ATTR) & FACING_LEFT) {
        shift = (uint16_t)(0u - shift);
    }
    set_ram16(g, OFFSET, shift);
    set_ram16(g, SIDE, 0u);
    uint16_t mine = signed_part(g, own, 0u);
    if (ram8(g, OWN_ATTR) & FACING_LEFT) {
        mine = (uint16_t)(0u - mine);
    }
    g->a = measure_axis(g, OVERLAP_X, OTHER_X, (uint16_t)(mine + ram16(g, OWN_X) - ram16(g, OTHER_X) - ram16(g, OFFSET)));
    if (!g->c) {
        return;
    }
    set_ram16(g, OFFSET, signed_part(g, other, 1u));
    set_ram16(g, SIDE, 0u);
    g->a = measure_axis(g, OVERLAP_Y, OTHER_Y, (uint16_t)(signed_part(g, own, 1u) + ram16(g, OWN_Y) - ram16(g, OTHER_Y) - ram16(g, OFFSET)));
}
