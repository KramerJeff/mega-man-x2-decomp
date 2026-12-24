#include "game.h"

typedef struct {
    uint16_t first;
    uint16_t size;
    uint16_t end;
} SlotList;

static const SlotList ENEMIES = {0x0D18u, 0x40u, 0x10D8u};
static const SlotList SHOTS = {0x10D8u, 0x40u, 0x1318u};
static const SlotList ENEMY_SHOTS = {0x1318u, 0x40u, 0x1518u};
static const SlotList ITEMS = {0x1518u, 0x30u, 0x1818u};
static const SlotList EFFECTS = {0x1818u, 0x20u, 0x1D18u};
static const SlotList SHOT_EFFECTS = {0x0B48u, 0x20u, 0x0CC8u};
static const SlotList SMALL_OBJECTS = {0x1D18u, 0x10u, 0x1E18u};

static void find_free_slot(Game *g, SlotList list) {
    for (g->x = list.first; g->x < list.end; g->x = (uint16_t)(g->x + list.size)) {
        if (ram16(g, g->x) == 0u) {
            g->a = 0u;
            g->z = true;
            return;
        }
        g->c = (uint16_t)(g->x + list.size) >= list.end;
    }
    g->a = (uint16_t)((list.end & 0xFF00u) | 1u);
    g->z = false;
}

ROUTINE(find_item_slot) {
    find_free_slot(g, ITEMS);
}

ROUTINE(find_effect_slot) {
    find_free_slot(g, EFFECTS);
}

ROUTINE(find_shot_effect_slot) {
    find_free_slot(g, SHOT_EFFECTS);
}

ROUTINE(find_small_object_slot) {
    find_free_slot(g, SMALL_OBJECTS);
}

ROUTINE(find_enemy_slot) {
    find_free_slot(g, ENEMIES);
}

ROUTINE(find_shot_slot) {
    find_free_slot(g, SHOTS);
}

ROUTINE(find_enemy_shot_slot) {
    find_free_slot(g, ENEMY_SHOTS);
}

ROUTINE(find_slot_by_kind) {
    switch (g->x) {
    case 0u: find_item_slot(g); break;
    case 2u: find_effect_slot(g); break;
    case 4u: find_small_object_slot(g); break;
    case 6u: find_enemy_slot(g); break;
    default: break;
    }
}

ROUTINE(init_object) {
    uint8_t type = (uint8_t)((obj8(g, OBJ_TYPE) - 1u) * 2u);
    uint8_t set = rom8(g, INIT_OBJECT_DATA + type);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, INIT_OBJECT_SPRITE_SET + type));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + set));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, ram8(g, WRAM_SPRITE_SET_ATTR + set));
}

ROUTINE(clear_objects) {
    for (g->x = 0x09D8u, g->y = 0x0ACFu; g->y != 0u; g->y--) {
        set_ram16(g, g->x, 0u);
        g->x = (uint16_t)(g->x + 2u);
    }
    g->x &= 0xFFu;
}

ROUTINE(clear_objects_long) {
    clear_objects(g);
}

ROUTINE(remove_object) {
    set_obj16(g, OBJ_ACTIVE, 0u);
    set_obj16(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_VISIBLE, 0u);
}

ROUTINE(remove_for_good) {
    uint16_t flag = obj16(g, OBJ_SPAWN_FLAG);
    if (flag != 0u) {
        set_a8(g, 0x87u);
        set_ram8(g, flag, 0x87u);
    }
    remove_object(g);
}

ROUTINE(remove_and_respawn) {
    uint16_t flag = obj16(g, OBJ_SPAWN_FLAG);
    if (flag != 0u) {
        set_a8(g, 0x7Eu);
        set_ram8(g, flag, 0u);
    }
    remove_object(g);
}

ROUTINE(remove_enemy) {
    remove_object(g);
    set_obj16(g, OBJ_CONTACT, 0u);
}
