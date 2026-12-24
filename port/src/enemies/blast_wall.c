#include "helpers.h"

#define WALL_ATTR 0x33u
#define WALL_TIMER 0x34u
#define WALL_COLUMN 0x35u
#define WALL_PIECE 0x36u
#define WALL_VEHICLE 0x0CC8u

ROUTINE(update_blast_wall) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: blast_wall_start(g); break;
    case 2u: blast_wall_run(g); break;
    default: break;
    }
}

ROUTINE(blast_wall_start) {
    init_object(g);
    set_obj8(g, WALL_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_WEAKNESS, 0x15u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HITBOX, 0x45u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xD5u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(blast_wall_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: blast_wall_stand(g); break;
    case 2u: blast_wall_break(g); break;
    case 4u: blast_wall_explode(g); break;
    default: break;
    }
}

static void change_block_set(Game *g, uint8_t set) {
    set_a8(g, set);
    change_blocks(g);
}

ROUTINE(blast_wall_stand) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, WALL_ATTR)));
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
    } else {
        g->x = WALL_VEHICLE;
        check_overlap(g);
        if (g->c) {
            set_ram16(g, WRAM_VEHICLE_X, ram16(g, 0x0CEAu));
        }
        g->x &= 0xFFu;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            change_block_set(g, 0u);
            set_obj8(g, WALL_COLUMN, 3u);
            set_obj8(g, WALL_TIMER, 1u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
        } else {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    draw_near_screen(g);
}

ROUTINE(blast_wall_break) {
    uint8_t set;
    add_obj8(g, WALL_TIMER, -1);
    if (obj8(g, WALL_TIMER) != 0u) {
        return;
    }
    set_obj8(g, WALL_TIMER, 4u);
    set_obj8(g, WALL_PIECE, 3u);
    do {
        set_ram16(g, 0x0000u, (uint16_t)((obj8(g, WALL_COLUMN) << 4) + 0x01E8u));
        set_ram16(g, 0x0002u, (uint16_t)((obj8(g, WALL_PIECE) << 4) + 0x0690u));
        set_ram16(g, 0x0004u, 0x0508u);
        spawn_effect_at(g);
        add_obj8(g, WALL_PIECE, -1);
    } while (!(obj8(g, WALL_PIECE) & 0x80u));
    play_sound_here(g, 0x23u);
    set = (uint8_t)(obj8(g, WALL_COLUMN) * 2u + 1u);
    change_block_set(g, set);
    change_block_set(g, (uint8_t)(set + 1u));
    add_obj8(g, WALL_COLUMN, -1);
    if (!(obj8(g, WALL_COLUMN) & 0x80u)) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0100u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0200u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0700u);
    set_obj16(g, OBJ_X, 0x0120u);
    set_obj16(g, OBJ_Y, 0x0620u);
    set_obj8(g, WALL_TIMER, 0xF0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

static void explode_area(Game *g, uint16_t x, uint16_t width, uint16_t rate) {
    set_ram16(g, 0x0000u, x);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, width);
    set_ram16(g, 0x0006u, 0x00FFu);
    set_ram16(g, 0x0008u, rate);
    spawn_random_explosions(g);
}

ROUTINE(blast_wall_explode) {
    explode_area(g, 0u, 0x007Fu, 1u);
    explode_area(g, 0x0080u, 0x003Fu, 3u);
    add_obj8(g, WALL_TIMER, -1);
    if (obj8(g, WALL_TIMER) == 0u) {
        remove_object(g);
    }
}
