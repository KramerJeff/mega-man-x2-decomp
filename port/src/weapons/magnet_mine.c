#include "common.h"

#define OBJ_FUSE 0x37u
#define OBJ_FLAGS 0x38u
#define OBJ_EXPLOSION_STEP 0x3Au
#define UNCOUNTED 0x40u
#define SHOT_LIST 0x10D8u
#define SHOT_SIZE 0x40u
#define SHOT_LIST_END 0x1318u
#define SCRATCH_SELF 0x0000u

static bool overlaps_other_shot(Game *g) {
    set_ram16(g, SCRATCH_SELF, g->dp);
    if (g->x == g->dp || ram8(g, g->x) == 0u) {
        return false;
    }
    check_overlap(g);
    return g->c;
}

ROUTINE(magnet_mine_set_off_shots) {
    for (g->x = SHOT_LIST; g->x < SHOT_LIST_END; g->x = (uint16_t)(g->x + SHOT_SIZE)) {
        if (!overlaps_other_shot(g)) {
            continue;
        }
        uint8_t state = ram8(g, g->x + OBJ_STATE);
        if (state != 0u && state != 8u && state != 0x0Au) {
            set_ram8(g, g->x + OBJ_STATE, 8u);
            set_ram8(g, g->x + OBJ_SUB_STATE, 0u);
            set_ram8(g, g->x + OBJ_STEP, 0u);
        }
    }
    g->x &= 0xFFu;
}

ROUTINE(magnet_mine_check_shots) {
    bool found = false;
    for (g->x = SHOT_LIST; g->x < SHOT_LIST_END; g->x = (uint16_t)(g->x + SHOT_SIZE)) {
        if (overlaps_other_shot(g)) {
            found = true;
            break;
        }
    }
    g->x &= 0xFFu;
    g->z = !found;
}

ROUTINE(magnet_mine_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_EXPLOSION_STEP, 0u);
    set_obj8(g, OBJ_FLAGS, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_speed_by_facing(g, 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, MAGNET_MINE_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Fu);
    start_anim(g, 0x01u);
    draw_on_screen(g);
}

ROUTINE(magnet_mine_fly) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x52u);
    }
    steer_shot_up_down(g);
    move_object(g);
    magnet_mine_check_shots(g);
    bool stuck = !g->z;
    if (!stuck) {
        collide_terrain(g);
        stuck = obj8(g, OBJ_TERRAIN_TOUCH) != 0u;
    }
    if (stuck) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    step_anim(g);
}

ROUTINE(magnet_mine_stick_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    play_sound_here(g, 0x53u);
    start_anim(g, 0x02u);
}

ROUTINE(magnet_mine_stick_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, OBJ_FUSE, 0x3Cu);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        set_obj8(g, OBJ_FLAGS, obj8(g, OBJ_FLAGS) | UNCOUNTED);
    }
    step_anim(g);
}

ROUTINE(magnet_mine_stick_wait) {
    add_obj8(g, OBJ_FUSE, -1);
    if (obj8(g, OBJ_FUSE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
    }
}

ROUTINE(magnet_mine_stick) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: magnet_mine_stick_begin(g); break;
    case 2u: magnet_mine_stick_open(g); break;
    case 4u: magnet_mine_stick_wait(g); break;
    default: break;
    }
}

ROUTINE(magnet_mine_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: magnet_mine_fly(g); break;
    case 2u: magnet_mine_stick(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(magnet_mine_explode_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    play_sound_here(g, 0x23u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_hitbox(g, MAGNET_MINE_EXPLODE_BEGIN_HITBOX);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x04u));
    set_obj8(g, OBJ_SPRITE_SET, 0x08u);
    start_anim(g, 0x05u);
}

ROUTINE(magnet_mine_explode_step) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
        magnet_mine_set_off_shots(g);
    }
    step_anim(g);
}

ROUTINE(magnet_mine_explode) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_EXPLOSION_STEP));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: magnet_mine_explode_begin(g); break;
    case 2u: magnet_mine_explode_step(g); break;
    default: break;
    }
    set_obj8(g, OBJ_EXPLOSION_STEP, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, OBJ_INVULNERABLE, ram8(g, WRAM_FRAME_COUNTER) & 1u);
    draw_on_screen(g);
}

ROUTINE(magnet_mine_remove) {
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    if ((obj8(g, OBJ_FLAGS) & UNCOUNTED) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    }
    remove_enemy(g);
}

ROUTINE(update_magnet_mine) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: magnet_mine_start(g); break;
    case 0x02u: magnet_mine_run(g); break;
    case 0x04u:
    case 0x06u:
    case 0x08u: magnet_mine_explode(g); break;
    case 0x0Au: magnet_mine_remove(g); break;
    default: break;
    }
}
