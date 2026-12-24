#include "common.h"

#define OBJ_LIFE 0x37u
#define OBJ_SLOT_BIT 0x38u
#define SCRATCH_BIT 0x0000u
#define LIFTING_TILE 0x0Du

ROUTINE(find_free_bubble) {
    uint8_t bit = 2u;
    uint8_t index = 1u;
    uint8_t used = (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) >> 1);
    while ((used & 1u) != 0u) {
        used >>= 1;
        bit = (uint8_t)(bit << 1);
        index++;
    }
    set_ram8(g, SCRATCH_BIT, bit);
    g->y = index;
}

ROUTINE(bubble_splash_set_lift) {
    set_obj8(g, OBJ_Y_ACCEL, 0x0Cu);
    probe_terrain_long(g);
    if ((uint8_t)g->a == LIFTING_TILE) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    }
}

ROUTINE(spawn_bubble_pop_puff) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x31u);
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
}

ROUTINE(bubble_splash_start) {
    if (ram8(g, WRAM_SHOT_SLOTS_USED) == 0xFEu) {
        set_obj8(g, OBJ_SLOT_BIT, 0u);
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    find_free_bubble(g);
    set_obj8(g, OBJ_TILE_BASE, (uint8_t)(g->y * 2u));
    set_obj8(g, OBJ_SLOT_BIT, ram8(g, SCRATCH_BIT));
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) | ram8(g, SCRATCH_BIT)));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_obj16(g, OBJ_PROBE_X, 0u);
    uint16_t moved = (uint16_t)(ram16(g, WRAM_PLAYER_LAST_X) - ram16(g, WRAM_PLAYER_X));
    if (moved >= 0x8000u) {
        moved = (uint16_t)(0u - moved);
    }
    set_obj16(g, OBJ_X_SPEED, (uint16_t)((uint16_t)((moved << 8) | (moved >> 8)) >> 1));
    uint16_t speed = (uint16_t)(random8(g) + 0x0100u + obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_X_SPEED, faces_right(g) ? speed : (uint16_t)(0u - speed));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x000Cu);
    set_hitbox(g, BUBBLE_SPLASH_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)BUBBLE_SPLASH_START_TILE_SET);
    set_obj8(g, OBJ_LIFE, (uint8_t)((random8(g) & 0x0Fu) + 0x06u));
    set_obj8(g, OBJ_SPRITE_SET, 0x44u);
    g->x = random8(g) & 0x0Fu;
    set_obj8(g, OBJ_PARAM, rom8(g, BUBBLE_SPLASH_START_PARAM + g->x));
    start_anim(g, 0x01u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(bubble_splash_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 0x01u);
}

ROUTINE(bubble_splash_grow) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, obj8(g, OBJ_PARAM));
    }
    step_anim(g);
    move_object_x(g);
}

ROUTINE(bubble_splash_slow_down) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    step_anim(g);
    move_speed_y_brake_x(g);
}

ROUTINE(bubble_splash_float) {
    add_obj8(g, OBJ_LIFE, -1);
    if (obj8(g, OBJ_LIFE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    move_speed_y_brake_x(g);
}

ROUTINE(bubble_splash_run) {
    bubble_splash_set_lift(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bubble_splash_begin(g); break;
    case 2u: bubble_splash_grow(g); break;
    case 4u: bubble_splash_slow_down(g); break;
    case 6u: bubble_splash_float(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(bubble_splash_pop_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    play_sound_here(g, 0x41u);
    g->x = obj8(g, OBJ_PARAM);
    start_anim(g, rom8(g, BUBBLE_SPLASH_POP_BEGIN_DATA + g->x));
    if (obj8(g, OBJ_LIFE) != 0u) {
        spawn_bubble_pop_puff(g);
    }
}

ROUTINE(bubble_splash_pop_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
}

ROUTINE(bubble_splash_pop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bubble_splash_pop_begin(g); break;
    case 2u: bubble_splash_pop_end(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(bubble_splash_hit) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    bubble_splash_pop(g);
}

ROUTINE(bubble_splash_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) & ~obj8(g, OBJ_SLOT_BIT)));
    remove_enemy(g);
}

ROUTINE(update_bubble_splash_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: bubble_splash_start(g); break;
    case 0x02u: bubble_splash_run(g); break;
    case 0x04u:
    case 0x06u: bubble_splash_hit(g); break;
    case 0x08u: bubble_splash_pop(g); break;
    case 0x0Au: bubble_splash_remove(g); break;
    default: break;
    }
}
