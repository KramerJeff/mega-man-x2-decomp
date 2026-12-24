#include "common.h"

#define GLOW_OWNER OBJ_Y_ACCEL
#define FLASH_TIME OBJ_Y_ACCEL
#define BLAST_TIME OBJ_X_SPEED
#define BLOCK_COUNT OBJ_Y_ACCEL
#define BLOCK_TIME OBJ_X_ACCEL

ROUTINE(zero_scene_effect_init) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 57u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x39u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
}

ROUTINE(zero_scene_glow_run) {
    uint16_t owner = obj16(g, GLOW_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    bool kept = slot8(g, owner, 0x0Au) == 0x68u && ram8(g, WRAM_BOSS_VARS + 64u) != 0u;
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    if (!kept) {
        remove_object(g);
        return;
    }
    step_anim(g);
    if (obj8(g, OBJ_PARAM) == 0u || (ram8(g, WRAM_FRAME_COUNTER) & 1u)) {
        draw_on_screen(g);
    }
}

ROUTINE(zero_scene_glow_a_start) {
    set_obj8(g, OBJ_STATE, 2u);
    zero_scene_effect_init(g);
    start_anim(g, 7u);
}

ROUTINE(zero_scene_glow_a) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_scene_glow_a_start(g); break;
    case 2u: zero_scene_glow_run(g); break;
    default: break;
    }
}

ROUTINE(zero_scene_glow_b_start) {
    set_obj8(g, OBJ_STATE, 2u);
    add_obj8(g, OBJ_ATTR, 2);
    zero_scene_effect_init(g);
    start_anim(g, 0x0Eu);
    zero_scene_glow_run(g);
}

ROUTINE(zero_scene_glow_b) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_scene_glow_b_start(g); break;
    case 2u: zero_scene_glow_run(g); break;
    default: break;
    }
}

ROUTINE(zero_scene_shot_run) {
    move_object(g);
    if (!((uint16_t)(obj16(g, OBJ_X) - 0x0EA8u) & 0x8000u)) {
        spawn_explosion(g);
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(zero_scene_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) + 2u) | 0x40u));
    zero_scene_effect_init(g);
    start_anim(g, obj8(g, OBJ_SUB_STATE));
    set_obj16(g, OBJ_X, 0x0DC0u);
    set_obj16(g, OBJ_Y, 0x01BAu);
    set_obj16(g, OBJ_X_SPEED, 0x0600u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    play_sound_here(g, obj8(g, OBJ_STEP));
    zero_scene_shot_run(g);
}

ROUTINE(zero_scene_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_scene_shot_start(g); break;
    case 2u: zero_scene_shot_run(g); break;
    default: break;
    }
}

ROUTINE(zero_scene_blasts_run) {
    add_obj8(g, BLAST_TIME, -1);
    if (obj8(g, BLAST_TIME) == 0u) {
        remove_object(g);
        return;
    }
    set_ram16(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0x0030u);
    set_ram16(g, 0x0006u, 0x0010u);
    set_ram8(g, 0x0008u, 0x0Fu);
    set_a8(g, 0x0Fu);
    spawn_random_explosions(g);
}

ROUTINE(zero_scene_blasts_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 57u));
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, BLAST_TIME, 0x3Cu);
    set_obj16(g, OBJ_X, 0x0E68u);
    set_obj16(g, OBJ_Y, 0x01B5u);
    zero_scene_blasts_run(g);
}

ROUTINE(zero_scene_blasts) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_scene_blasts_start(g); break;
    case 2u: zero_scene_blasts_run(g); break;
    default: break;
    }
}

ROUTINE(zero_scene_flash_run) {
    add_obj8(g, FLASH_TIME, -1);
    if (obj8(g, FLASH_TIME) & 0x80u) {
        remove_object(g);
    } else if (obj8(g, FLASH_TIME) & 1u) {
        add_obj8(g, OBJ_LAYER, 2);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(zero_scene_flash_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 155u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 155u)));
    set_obj8(g, OBJ_GROUP, 0x9Bu);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x94u);
    start_anim(g, 0u);
    set_obj8(g, FLASH_TIME, 6u);
    zero_scene_flash_run(g);
}

ROUTINE(zero_scene_flash) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_scene_flash_start(g); break;
    case 2u: zero_scene_flash_run(g); break;
    default: break;
    }
}

ROUTINE(zero_scene_lock_pause) {
    if (ram8(g, WRAM_PAUSE_OFF) != 0u) {
        return;
    }
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    remove_object(g);
}

ROUTINE(zero_scene_change_blocks) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, BLOCK_COUNT, 3u);
        set_obj8(g, BLOCK_TIME, 1u);
    }
    add_obj8(g, BLOCK_TIME, -1);
    if (obj8(g, BLOCK_TIME) != 0u) {
        return;
    }
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    uint16_t below = (uint16_t)(obj16(g, OBJ_Y) + 0x10u);
    set_obj16(g, OBJ_Y, below);
    g->a = (uint16_t)((below & 0xFF00u) | 0x0Cu);
    change_blocks_at(g);
    play_sound_here(g, 0x0Cu);
    set_obj8(g, BLOCK_TIME, 3u);
    add_obj8(g, BLOCK_COUNT, -1);
    if (obj8(g, BLOCK_COUNT) == 0u) {
        remove_object(g);
    }
}

ROUTINE(update_zero_scene_effect) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0x0u: zero_scene_glow_a(g); break;
    case 0x2u: zero_scene_glow_b(g); break;
    case 0x4u: zero_scene_shot(g); break;
    case 0x6u: zero_scene_blasts(g); break;
    case 0x8u: zero_scene_flash(g); break;
    case 0xAu: zero_scene_lock_pause(g); break;
    case 0xCu: zero_scene_change_blocks(g); break;
    default: break;
    }
}
