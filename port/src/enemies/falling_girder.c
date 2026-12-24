#include "helpers.h"

#define GIRDER_ATTR 0x33u
#define GIRDER_TIMER 0x34u
#define GIRDER_FALLEN (WRAM_SCENE_VARS + 1u)
#define GIRDER_PUSHER 0x0CC8u
#define GIRDER_PUSHER_FLAGS 0x0CF4u
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void draw_girder(Game *g) {
    if (obj8(g, OBJ_STATE) == 4u && obj8(g, OBJ_SUB_STATE) == 4u) {
        add_obj16(g, OBJ_X, 0x20);
        draw_near_screen(g);
        add_obj16(g, OBJ_X, -0x20);
        return;
    }
    draw_near_screen(g);
}

ROUTINE(update_falling_girder) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: falling_girder_start(g); break;
    case 2u: falling_girder_stand(g); break;
    case 4u: falling_girder_down(g); break;
    case 6u: falling_girder_remove(g); break;
    default: break;
    }
}

ROUTINE(falling_girder_start) {
    uint8_t number;
    add_obj16(g, OBJ_X, -0x10);
    init_object(g);
    set_obj8(g, GIRDER_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 0x0Fu);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FALLING_GIRDER_START_HITBOX);
    start_anim(g, 0u);
    set_state(g, 2u);
    set_obj8(g, GIRDER_TIMER, 0u);
    number = obj8(g, OBJ_PARAM);
    if (!(number & 0x80u) && ram8(g, GIRDER_FALLEN + number) == 0u) {
        return;
    }
    start_anim(g, 2u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(falling_girder_stand) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, GIRDER_ATTR)));
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            start_anim(g, 1u);
            set_obj8(g, GIRDER_TIMER, 4u);
            play_sound_here(g, 0x22u);
            set_state(g, 4u);
        } else {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    g->x = GIRDER_PUSHER;
    check_overlap(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (g->c) {
        set_ram8(g, GIRDER_PUSHER_FLAGS, (uint8_t)(ram8(g, GIRDER_PUSHER_FLAGS) | 0x03u));
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
    }
    draw_girder(g);
}

ROUTINE(falling_girder_down) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: falling_girder_wait(g); break;
    case 2u: falling_girder_land(g); break;
    case 4u: falling_girder_ramp(g); break;
    default: break;
    }
    draw_girder(g);
}

ROUTINE(falling_girder_wait) {
    if (obj8(g, GIRDER_TIMER) == 0u) {
        falling_girder_land(g);
        return;
    }
    add_obj8(g, GIRDER_TIMER, -1);
}

ROUTINE(falling_girder_land) {
    set_ram16(g, BLOCK_X, obj16(g, OBJ_X));
    set_ram16(g, BLOCK_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x20u));
    set_a8(g, obj8(g, OBJ_PARAM) == 0u ? 0x07u : 0x0Au);
    change_blocks_at(g);
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    set_ram8(g, GIRDER_FALLEN + g->x, 0xFFu);
    start_anim(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(falling_girder_ramp) {
    falling_girder_carry_player(g);
}

ROUTINE(falling_girder_remove) {
    remove_and_respawn(g);
}

ROUTINE(falling_girder_carry_player) {
    uint16_t x = obj16(g, OBJ_X);
    uint16_t player_x = ram16(g, WRAM_PLAYER_X);
    uint16_t top;
    uint16_t player_y;
    if (x >= player_x || (uint16_t)(x + 0x38u) < player_x) {
        return;
    }
    set_ram16(g, 0x0000u, (uint16_t)((uint16_t)(player_x - x) >> 1));
    top = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, 0x0000u) - 0x18u);
    player_y = ram16(g, WRAM_PLAYER_Y);
    if (top >= player_y) {
        return;
    }
    set_ram16(g, 0x0000u, top);
    if ((uint16_t)(top + 0x40u) < player_y) {
        return;
    }
    set_ram16(g, WRAM_PLAYER_Y, top);
    set_ram16(g, WRAM_PLAYER_LAST_Y, top);
    set_ram8(g, WRAM_PLAYER_CONTACT, (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) | 0x04u));
}
