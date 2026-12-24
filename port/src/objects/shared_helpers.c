#include "helpers.h"

#define SAVED_PLAYER_STATE 0x0A42u
#define GRAB_PLAYER_STATE 0x0A45u
#define SHAKE_SIZE_X 0x1E89u
#define SHAKE_SIZE_Y 0x1E8Au
#define SHAKE_TIME_X 0x1E92u
#define SHAKE_TIME_Y 0x1E93u
#define SHAKE_PERIOD_X 0x1E8Eu
#define SHAKE_PERIOD_Y 0x1E8Fu
#define SHAKE_TIMER_X 0x1E90u
#define SHAKE_TIMER_Y 0x1E91u
#define SHAKE_PHASE_X 0x1E94u
#define SHAKE_PHASE_Y 0x1E95u
#define PLAYER_SPARE_63 0x63u
#define PLAYER_SPARE_AA 0xAAu
#define SCENE_ABILITY_LOCK 0x10u
#define SAME_LIST 0x00u
#define SAME_LIST_SELF 0x2Cu
#define EXPLOSION_EFFECT 0x0508u
#define BOSS_TILE_TARGET 0x7000u
#define FRAGMENT_X 0x33u
#define FRAGMENT_Y 0x35u

static void force_state(Game *g, uint8_t state) {
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, state);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
}

ROUTINE(player_freeze) {
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 8u);
    force_state(g, 0x96u);
}

ROUTINE(player_freeze_hurt) {
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 8u);
    set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
    player_freeze(g);
}

static void hurt_player(Game *g) {
    uint8_t damage = ram8(g, WRAM_PLAYER_DAMAGE);
    set_a8(g, damage);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (damage != 0u) {
        set_ram8(g, 0u, damage);
        if (ram8(g, WRAM_ARMOUR) & 4u) {
            armour_reduce_damage(g);
        }
        uint8_t health = (uint8_t)((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
        set_ram8(g, WRAM_PLAYER_HEALTH, health);
        if (health == 0u || (health & 0x80u)) {
            set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
            force_state(g, 0x8Cu);
            set_ram8(g, WRAM_PLAYER_HEALTH, 0x80u);
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    set_a8(g, 0x0Du);
    sound_queue_centred_long(g);
}

static void keeping_flags(Game *g, void (*action)(Game *)) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    action(g);
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static void knock_back(Game *g) {
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 8u);
    force_state(g, 0x8Eu);
    hurt_player(g);
}

ROUTINE(damage_player_knockback) {
    keeping_flags(g, knock_back);
}

ROUTINE(damage_player_push_hold) {
    keeping_flags(g, knock_back);
}

ROUTINE(damage_player_quietly) {
    keeping_flags(g, hurt_player);
}

ROUTINE(player_release_grab) {
    uint8_t flags = ram8(g, WRAM_PLAYER_SCENE_FLAGS);
    set_a8(g, flags);
    if (!(flags & SCENE_ABILITY_LOCK)) {
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
        force_state(g, 0x88u);
    }
}

ROUTINE(player_start_fall) {
    force_state(g, 0x88u);
}

ROUTINE(player_hold_for_scene) {
    uint8_t sub_state = ram8(g, WRAM_PLAYER_SUB_STATE);
    set_a8(g, sub_state);
    if (sub_state == 0x18u) {
        set_a8(g, 0x80u);
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, ram8(g, WRAM_PLAYER_FORCED_STATE) & 0x7Fu);
        return;
    }
    uint8_t forced = ram8(g, WRAM_PLAYER_FORCED_STATE);
    if (forced & 0x80u) {
        set_ram8(g, WRAM_PLAYER_FORCED_STEP, 0u);
        set_ram8(g, SAVED_PLAYER_STATE, forced);
    } else {
        set_ram8(g, SAVED_PLAYER_STATE, sub_state);
        set_ram8(g, WRAM_PLAYER_FORCED_STEP, ram8(g, WRAM_PLAYER_STEP));
    }
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 1u);
    force_state(g, 0x98u);
}

ROUTINE(player_resume) {
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, ram8(g, SAVED_PLAYER_STATE) | 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) | 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
}

ROUTINE(player_grab) {
    uint8_t sub_state = ram8(g, WRAM_PLAYER_SUB_STATE);
    set_a8(g, sub_state);
    if (sub_state != 0x1Cu) {
        set_ram8(g, GRAB_PLAYER_STATE, sub_state);
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, sub_state);
        set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
        force_state(g, 0x9Cu);
    }
}

ROUTINE(player_let_go) {
    force_state(g, ram8(g, GRAB_PLAYER_STATE) | 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
}

ROUTINE(player_enter_door) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_SCENE_FLAGS));
    if (g->a & SCENE_ABILITY_LOCK) {
        set_a8(g, 0x20u);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) | 0x20u);
        return;
    }
    force_state(g, 0x9Eu);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
}

ROUTINE(player_leave_door) {
    force_state(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & (uint8_t)~0x20u);
    set_a8(g, 0x20u);
}

ROUTINE(force_weapon_pose) {
    force_state(g, 0xB8u);
}

ROUTINE(force_scene_walk) {
    force_state(g, 0xBAu);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
    set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
}

ROUTINE(force_scene_walk_unless_busy) {
    set_a8(g, ram8(g, WRAM_PLAYER_SCENE_FLAGS));
    if (!(g->a & SCENE_ABILITY_LOCK)) {
        force_scene_walk(g);
    }
}

ROUTINE(force_teleport_out) {
    force_state(g, 0xB4u);
}

ROUTINE(force_new_power) {
    force_state(g, 0xC0u);
}

ROUTINE(force_flame_dash) {
    force_state(g, 0xDCu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
}

ROUTINE(force_flame_air_dash) {
    force_state(g, 0xDEu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
}

static uint16_t distance(uint16_t to, uint16_t from, uint8_t *octant, uint8_t turn) {
    uint16_t apart = (uint16_t)(to - from);
    if (apart & 0x8000u) {
        apart = (uint16_t)(0u - apart);
        *octant = (uint8_t)(*octant + turn);
    }
    return apart;
}

static void find_direction(Game *g) {
    uint8_t direction = 0u;
    uint16_t wide = distance(ram16(g, 4u), ram16(g, 0u), &direction, 0x20u);
    uint16_t tall = distance(ram16(g, 2u), ram16(g, 6u), &direction, 0x10u);
    if (tall < wide) {
        uint16_t longer = wide;
        wide = tall;
        tall = longer;
        direction = (uint8_t)(direction + 8u);
    }
    uint16_t limit = (uint16_t)(wide * 8u);
    uint16_t step = (uint16_t)(tall * 2u);
    set_ram16(g, 8u, limit);
    set_ram16(g, 0x0Cu, step);
    for (int i = 0; i < 4 && tall < limit; i++) {
        tall = (uint16_t)(tall + step);
        direction++;
    }
    set_ram16(g, 0x0Au, tall);
    g->a = (uint16_t)((tall & 0xFF00u) | rom8(g, DIRECTION_BETWEEN_DATA + direction));
}

ROUTINE(direction_between) {
    find_direction(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(direction_to_player) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 6u, ram16(g, WRAM_PLAYER_Y));
    direction_between(g);
}

static void clear_slots(Game *g, uint16_t first, uint16_t end, uint16_t size, bool health) {
    for (uint16_t slot = first; slot < end; slot = (uint16_t)(slot + size)) {
        set_ram16(g, slot + OBJ_ACTIVE, 0u);
        set_ram16(g, slot + OBJ_SUB_STATE, 0u);
        if (health) {
            set_ram16(g, slot + OBJ_HEALTH, 0u);
        }
        set_ram16(g, slot + OBJ_VISIBLE, 0u);
    }
    g->a = end;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(clear_enemies) {
    clear_slots(g, 0x0D18u, 0x10D8u, 0x40u, true);
    g->x = 0xD8u;
}

ROUTINE(clear_items) {
    clear_slots(g, 0x1518u, 0x1818u, 0x30u, false);
    g->x = 0x18u;
}

ROUTINE(clear_enemy_shots) {
    clear_slots(g, 0x1318u, 0x1518u, 0x40u, false);
    g->x = 0x18u;
}

ROUTINE(clear_shots) {
    clear_slots(g, 0x10D8u, 0x1318u, 0x40u, false);
    for (uint16_t slot = 0x0B48u; slot < 0x0CC8u; slot = (uint16_t)(slot + 0x20u)) {
        if (ram8(g, slot + OBJ_TYPE) != 1u) {
            set_ram16(g, slot + OBJ_ACTIVE, 0u);
            set_ram16(g, slot + OBJ_SUB_STATE, 0u);
        }
    }
    uint8_t weapon = (uint8_t)(ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_WEAPON) >> 1);
    set_a8(g, rom8(g, START_WEAPON_DEMO_PLAYER_SHOT_LIMIT + weapon));
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SHOT_LIMIT, (uint8_t)g->a);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SPARE_63, 0u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SHOT_COUNT, 0u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_BIG_SHOT_COUNT, 0u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_COMBO_BUSY, 0u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SPARE_AA, 0u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SHIELD_COUNT, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_a8(g, 4u);
    set_ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_ACTIVE + PLAYER_SCENE_FLAGS) & (uint8_t)~4u);
}

static void list_same(Game *g, uint16_t first, uint16_t end, uint16_t size) {
    uint8_t type = obj8(g, OBJ_TYPE);
    uint16_t found = 0u;
    for (uint16_t slot = first; slot < end; slot = (uint16_t)(slot + size)) {
        if (ram16(g, slot + OBJ_ACTIVE) != 0u && ram8(g, slot + OBJ_TYPE) == type) {
            set_ram16(g, SAME_LIST + found, slot);
            set_ram16(g, SAME_LIST_SELF, g->dp);
            if (slot != ram16(g, SAME_LIST_SELF)) {
                found = (uint16_t)(found + 2u);
            }
        }
    }
    g->a = end;
    g->y = found & 0xFFu;
    g->x &= 0xFFu;
}

ROUTINE(list_same_enemies) {
    list_same(g, 0x0D18u, 0x10D8u, 0x40u);
}

ROUTINE(list_same_small_objects) {
    list_same(g, 0x1D18u, 0x1E18u, 0x10u);
}

ROUTINE(list_same_items) {
    list_same(g, 0x1518u, 0x1818u, 0x30u);
}

ROUTINE(list_same_effects) {
    list_same(g, 0x1818u, 0x1D18u, 0x20u);
}

typedef struct {
    uint16_t size;
    uint16_t time;
    uint16_t period;
    uint16_t timer;
    uint16_t phase;
    uint8_t bit;
} Shake;

static void shake(Game *g, Shake axis, uint8_t time, uint8_t period) {
    set_ram8(g, axis.size, (uint8_t)g->a);
    set_ram8(g, axis.time, time);
    set_ram8(g, axis.period, period);
    set_ram8(g, axis.timer, period);
    set_ram8(g, axis.phase, 0u);
    set_a8(g, axis.bit);
    set_ram8(g, WRAM_CAMERA_SHAKE, ram8(g, WRAM_CAMERA_SHAKE) | axis.bit);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static const Shake SHAKE_X = {SHAKE_SIZE_X, SHAKE_TIME_X, SHAKE_PERIOD_X, SHAKE_TIMER_X, SHAKE_PHASE_X, 1u};
static const Shake SHAKE_Y = {SHAKE_SIZE_Y, SHAKE_TIME_Y, SHAKE_PERIOD_Y, SHAKE_TIMER_Y, SHAKE_PHASE_Y, 2u};

ROUTINE(start_shake_x) {
    shake(g, SHAKE_X, 3u, 1u);
}

ROUTINE(start_shake_x_with) {
    shake(g, SHAKE_X, (uint8_t)g->x, (uint8_t)g->y);
}

ROUTINE(start_shake_y) {
    shake(g, SHAKE_Y, 3u, 1u);
}

ROUTINE(start_shake_y_with) {
    shake(g, SHAKE_Y, (uint8_t)g->x, (uint8_t)g->y);
}

static bool claim_item(Game *g, uint8_t type) {
    find_item_slot(g);
    if (!g->z) {
        return false;
    }
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, type);
    return true;
}

static void place_item(Game *g) {
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
}

static void drop_pickup(Game *g, uint8_t type) {
    set_ram8(g, 0u, (uint8_t)g->a);
    if (claim_item(g, type)) {
        set_ram8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        place_item(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(drop_weapon_energy) {
    drop_pickup(g, 1u);
}

ROUTINE(drop_health) {
    drop_pickup(g, 2u);
}

ROUTINE(drop_large_weapon_energy) {
    set_a8(g, 0u);
    drop_weapon_energy(g);
}

ROUTINE(drop_small_weapon_energy) {
    set_a8(g, 1u);
    drop_weapon_energy(g);
}

ROUTINE(drop_large_health) {
    set_a8(g, 0u);
    drop_health(g);
}

ROUTINE(drop_small_health) {
    set_a8(g, 2u);
    drop_health(g);
}

ROUTINE(drop_extra_life) {
    if (claim_item(g, 4u)) {
        place_item(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(drop_extra_life_long) {
    drop_extra_life(g);
}

ROUTINE(drop_item_05) {
    if (claim_item(g, 5u)) {
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        place_item(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(drop_nothing) {
    (void)g;
}

ROUTINE(drop_random_item) {
    uint8_t at = (uint8_t)((uint8_t)g->a * 8u - 1u);
    uint8_t roll = random8(g);
    bool more = true;
    while (more) {
        at++;
        uint8_t weight = rom8(g, DROP_RANDOM_ITEM_DATA + at);
        more = roll >= weight;
        roll = (uint8_t)(roll - weight);
    }
    set_a8(g, at & 7u);
    g->x = (uint8_t)((at & 7u) * 2u);
    switch (g->x) {
    case 2u: drop_small_health(g); break;
    case 4u: drop_large_health(g); break;
    case 6u: drop_small_weapon_energy(g); break;
    case 8u: drop_large_weapon_energy(g); break;
    case 10u: drop_extra_life_long(g); break;
    case 12u: drop_item_05(g); break;
    default: drop_nothing(g); break;
    }
}

ROUTINE(spawn_enemy_4a) {
    find_enemy_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x4Au);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void place_effect(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 2u);
        set_ram8(g, g->x + OBJ_SPRITE_SET, ram8(g, 4u));
        set_ram8(g, g->x + OBJ_PARAM, ram8(g, 5u));
        set_ram8(g, g->x + OBJ_TILE_BASE, 0u);
        set_ram16(g, g->x + OBJ_X, ram16(g, 0u));
        g->a = ram16(g, 2u);
        set_ram16(g, g->x + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_effect_at) {
    keeping_flags(g, place_effect);
}

static void explode(Game *g) {
    set_a8(g, 0x23u);
    sound_queue_at_object_long(g);
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, EXPLOSION_EFFECT);
    g->a = EXPLOSION_EFFECT;
    place_effect(g);
}

ROUTINE(spawn_explosion) {
    keeping_flags(g, explode);
}

static void explode_around(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
    if (!(g->a & 0x0Fu)) {
        random(g);
        g->x = g->a & 1u;
        set_a8(g, rom8(g, SPAWN_RANDOM_EXPLOSIONS_DATA + g->x));
        sound_queue_at_object_long(g);
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
    if (g->a & ram8(g, 8u)) {
        return;
    }
    random(g);
    set_ram16(g, 4u, (uint16_t)(g->a & ram16(g, 4u)));
    set_ram16(g, 0u, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0u) + ram16(g, 4u)));
    random(g);
    set_ram16(g, 6u, (uint16_t)(g->a & ram16(g, 6u)));
    set_ram16(g, 2u, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 2u) + ram16(g, 6u)));
    set_ram16(g, 4u, EXPLOSION_EFFECT);
    g->a = EXPLOSION_EFFECT;
    spawn_effect_at(g);
}

ROUTINE(spawn_random_explosions) {
    keeping_flags(g, explode_around);
}

static void hit_spark(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 9u);
        set_ram8(g, g->x + OBJ_PARAM, 1u);
        set_ram16(g, g->x + OBJ_X, obj16(g, FRAGMENT_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, FRAGMENT_Y));
        set_ram16(g, g->x + OBJ_X_SPEED, g->dp);
        g->a = g->dp;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_hit_spark) {
    keeping_flags(g, hit_spark);
}

static uint8_t box8(Game *g, uint16_t box, uint32_t part) {
    return mem8(g, 0x060000u + box + part);
}

static uint16_t signed8(uint8_t value) {
    return (uint16_t)(int16_t)(int8_t)value;
}

static void locate_hit(Game *g) {
    check_overlap(g);
    uint16_t slot = g->x;
    set_ram16(g, 0x10u, slot);
    uint16_t other = ram16(g, (uint16_t)(slot + OBJ_HITBOX));
    uint16_t own = obj16(g, OBJ_HITBOX);
    g->x = own;
    g->y = other;
    if (box8(g, other, 2u) >= ram8(g, 4u)) {
        set_ram16(g, 4u, (uint16_t)(ram16(g, 4u) >> 1));
        bool negative = (ram8(g, 1u) & 0x80u) != 0u;
        uint8_t offset = box8(g, own, 0u);
        if (obj8(g, OBJ_ATTR) & 0x40u) {
            offset = (uint8_t)(0u - offset);
        }
        uint16_t centre = (uint16_t)(signed8(offset) + obj16(g, OBJ_X));
        uint16_t half = box8(g, own, 2u);
        if (negative) {
            set_ram16(g, 8u, half);
            set_ram16(g, 0u, (uint16_t)(centre - half + ram16(g, 4u)));
        } else {
            set_ram16(g, 8u, centre);
            set_ram16(g, 0u, (uint16_t)(half + centre - ram16(g, 4u)));
        }
    } else {
        set_ram16(g, 0u, ram16(g, (uint16_t)(ram16(g, 0x10u) + OBJ_X)));
    }
    if (box8(g, other, 3u) >= ram8(g, 6u)) {
        set_ram16(g, 6u, (uint16_t)(ram16(g, 6u) >> 1));
        bool negative = (ram8(g, 3u) & 0x80u) != 0u;
        uint16_t centre = (uint16_t)(signed8(box8(g, own, 1u)) + obj16(g, OBJ_Y));
        uint16_t half = box8(g, own, 3u);
        if (negative) {
            set_ram16(g, 8u, half);
            set_ram16(g, 2u, (uint16_t)(centre - half + ram16(g, 6u)));
        } else {
            set_ram16(g, 8u, centre);
            set_ram16(g, 2u, (uint16_t)(half + centre - ram16(g, 6u)));
        }
    } else {
        set_ram16(g, 2u, ram16(g, (uint16_t)(ram16(g, 0x10u) + OBJ_Y)));
    }
}

ROUTINE(find_hit_point) {
    keeping_flags(g, locate_hit);
}

static void track_object(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(obj16(g, 0x12u) + ram16(g, WRAM_CAMERA_X) - obj16(g, OBJ_X)));
    g->a = (uint16_t)(obj16(g, 0x14u) + ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BACK_LAYER_Y, g->a);
}

ROUTINE(back_layer_track_object) {
    keeping_flags(g, track_object);
}

ROUTINE(armour_halve_damage) {
    g->a = ram16(g, WRAM_ARMOUR) & 5u;
    if (g->a == 5u) {
        set_ram16(g, 0u, (uint16_t)(ram16(g, 0u) >> 1));
    }
}

ROUTINE(copy_look) {
    set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_a8(g, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, g->x + OBJ_TILE_BASE, (uint8_t)g->a);
}

ROUTINE(copy_position) {
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    g->a = obj16(g, OBJ_Y);
    set_ram16(g, g->x + OBJ_Y, g->a);
}

ROUTINE(check_stage_12) {
    set_a8(g, ram8(g, WRAM_STAGE));
    g->z = (uint8_t)g->a == 0x0Cu;
}

ROUTINE(end_if_player_dead) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 1u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
}

ROUTINE(play_boss_music) {
    set_a8(g, rom8(g, PLAY_BOSS_MUSIC_DATA));
    sound_play_song_long(g);
    set_ram8(g, WRAM_CHECKPOINT, 1u);
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_STAGE_END, 0x80u);
}

ROUTINE(load_boss_tiles) {
    uint32_t row = g->x;
    set_ram8(g, 6u, rom8(g, LOAD_BOSS_TILES_DATA_7 + row));
    set_ram8(g, 7u, rom8(g, LOAD_BOSS_TILES_DATA_8 + row));
    uint8_t entry = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    set_ram16(g, 0u, BOSS_TILE_TARGET);
    set_ram8(g, 2u, rom8(g, LOAD_BOSS_TILES_DATA + row));
    set_ram8(g, 0x10u, rom8(g, LOAD_BOSS_TILES_DATA_2 + row));
    set_ram8(g, 0x11u, rom8(g, LOAD_BOSS_TILES_DATA_3 + row));
    set_ram8(g, 0x12u, rom8(g, LOAD_BOSS_TILES_DATA_4 + row));
    set_ram8(g, 4u, rom8(g, LOAD_BOSS_TILES_DATA_5 + row));
    set_ram8(g, 5u, rom8(g, LOAD_BOSS_TILES_DATA_6 + row));
    set_ram16(g, 8u, (uint16_t)(ram16(g, 4u) >> 5));
    do {
        set_ram8(g, WRAM_VRAM_QUEUE + entry, 0x80u);
        set_ram8(g, WRAM_VRAM_QUEUE + 5u + entry, ram8(g, 0x10u));
        set_ram8(g, WRAM_VRAM_QUEUE + 6u + entry, ram8(g, 0x11u));
        set_ram8(g, WRAM_VRAM_QUEUE + 7u + entry, ram8(g, 0x12u));
        add_ram8(g, WRAM_VRAM_QUEUE_LOAD, ram8(g, 8u));
        set_ram16(g, WRAM_VRAM_QUEUE + 1u + entry, ram16(g, 0u));
        set_ram16(g, WRAM_VRAM_QUEUE + 3u + entry, ram16(g, 4u));
        add_ram16(g, 0x10u, ram16(g, 6u));
        add_ram8(g, 1u, 1);
        entry = (uint8_t)(entry + 8u);
        add_ram8(g, 2u, -1);
    } while (ram8(g, 2u) != 0u);
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, entry);
}

ROUTINE(copy_cx4_picture) {
    uint32_t row = (g->a & 0xFFu) * 8u;
    uint16_t source = rom16(g, COPY_CX4_PICTURE_DATA + row);
    uint16_t target = rom16(g, COPY_CX4_PICTURE_DATA_2 + row);
    uint32_t count = (uint32_t)rom16(g, COPY_CX4_PICTURE_DATA_3 + row) + 1u;
    for (uint32_t i = 0; i < count; i++) {
        set_ram8(g, 0x10000u + (uint16_t)(target + i), mem8(g, (uint16_t)(source + i)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
