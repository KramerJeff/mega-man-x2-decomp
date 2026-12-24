#include "helpers.h"

#define WALL_BLOCK_SET 0x33u
#define WALL_TIMER 0x34u

ROUTINE(update_breakable_wall_46) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: breakable_wall_46_start(g); break;
    case 2u: breakable_wall_46_wait(g); break;
    case 4u: breakable_wall_46_crumble(g); break;
    case 6u: breakable_wall_46_end(g); break;
    default: break;
    }
}

ROUTINE(breakable_wall_46_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_VISIBLE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0x17u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BREAKABLE_WALL_46_START_HITBOX);
}

ROUTINE(breakable_wall_46_wait) {
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

static void explode_wall(Game *g) {
    set_ram16(g, 0x0000u, 0xFFE0u);
    set_ram16(g, 0x0002u, 0xFFE0u);
    set_ram16(g, 0x0004u, 0x003Fu);
    set_ram16(g, 0x0006u, 0x003Fu);
    set_ram16(g, 0x0008u, 3u);
    spawn_random_explosions(g);
}

static void collapse(Game *g) {
    int item;
    set_obj8(g, OBJ_STATE, 6u);
    for (item = 0; item < 3; item++) {
        set_a8(g, 1u);
        drop_random_item(g);
    }
}

ROUTINE(breakable_wall_46_crumble) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, WALL_TIMER, 0x78u);
        set_obj8(g, WALL_BLOCK_SET, 0u);
        set_a8(g, 0x78u);
        start_shake_x(g);
    }
    add_obj8(g, WALL_TIMER, -1);
    if (obj8(g, WALL_TIMER) == 0u) {
        set_obj8(g, WALL_TIMER, 2u);
        set_a8(g, obj8(g, WALL_BLOCK_SET));
        change_blocks(g);
        add_obj8(g, WALL_BLOCK_SET, 1);
        if (obj8(g, WALL_BLOCK_SET) >= 7u) {
            collapse(g);
        }
    }
    explode_wall(g);
    explode_wall(g);
}

ROUTINE(breakable_wall_46_end) {
    add_ram8(g, WRAM_SCENE_VARS, 1);
    remove_object(g);
}
