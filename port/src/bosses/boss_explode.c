#include "helpers.h"

#define EXPLODE_TIMER 0x34u
#define EXPLODE_DONE 0x33u
#define BLAST_TIMER 0x35u
#define FLASH_TASK_STATE 0x0058u
#define BACK_LAYER_BOSS 0x1EAAu

static void health_left(Game *g, void (*action)(Game *)) {
    uint8_t health = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health != 0u) {
        action(g);
    }
}

ROUTINE(boss_explode) {
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: boss_explode_begin(g); break;
    case 2u: boss_explode_flash(g); break;
    case 4u: boss_explode_wait(g); break;
    default: break;
    }
}

ROUTINE(boss_explode_begin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: boss_explode_freeze(g); break;
    case 2u: boss_explode_unfreeze(g); break;
    default: break;
    }
    boss_explode_draw(g);
}

ROUTINE(boss_explode_freeze) {
    freeze_for_boss_death(g);
    set_a8(g, 0xF6u);
    g->y = 3u;
    sound_queue_long(g);
    set_obj8(g, EXPLODE_TIMER, 0x3Cu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(boss_explode_unfreeze) {
    add_obj8(g, EXPLODE_TIMER, -1);
    if (obj8(g, EXPLODE_TIMER) == 0u) {
        unfreeze_after_boss_death(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(boss_explode_flash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: boss_explode_flash_start(g); break;
    case 2u: boss_explode_flash_run(g); break;
    case 4u: boss_explode_flash_end(g); break;
    default: break;
    }
}

ROUTINE(boss_explode_flash_start) {
    g->a = (uint16_t)TASK_FLASH_TO_WHITE;
    g->x = 0x20u;
    task_start_long(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, BLAST_TIMER, 1u);
    boss_explode_draw(g);
}

ROUTINE(boss_explode_flash_run) {
    uint8_t stage = ram8(g, FLASH_TASK_STATE);
    set_a8(g, stage);
    if (stage == 5u) {
        if (ram8(g, BACK_LAYER_BOSS) != 0u) {
            set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~2u));
        }
        set_obj8(g, EXPLODE_DONE, 1u);
        set_obj8(g, OBJ_STEP, 4u);
        play_sound_here(g, 0x29u);
        return;
    }
    if (stage < 3u) {
        boss_explode_spawn_rays(g);
    }
    boss_explode_spawn_blasts(g);
}

ROUTINE(boss_explode_flash_end) {
    set_a8(g, ram8(g, FLASH_TASK_STATE));
    if (g->a & 0x80u) {
        set_obj8(g, EXPLODE_TIMER, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(boss_explode_wait) {
    add_obj8(g, EXPLODE_TIMER, -1);
    if (obj8(g, EXPLODE_TIMER) != 0u) {
        return;
    }
    if (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) {
        uint16_t camera = ram16(g, WRAM_CAMERA_X);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, camera);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, camera);
    }
    set_obj8(g, EXPLODE_DONE, 0xFFu);
}

ROUTINE(freeze_for_boss_death) {
    static const uint32_t frozen[] = {
        WRAM_FREEZE_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, WRAM_FREEZE_ENEMIES,
        WRAM_FREEZE_ITEMS, WRAM_FREEZE_EFFECTS, WRAM_FREEZE_SMALL_OBJECTS,
        WRAM_FREEZE_CAMERA, WRAM_FREEZE_PALETTE_SCRIPTS, WRAM_WEAPON_SWITCH_OFF,
    };
    for (uint32_t i = 0u; i < 9u; i++) {
        set_ram8(g, frozen[i], 0x7Fu);
    }
    set_obj8(g, OBJ_ACTIVE, 0x80u);
    health_left(g, player_hold_for_scene);
}

static void resume_and_walk(Game *g) {
    player_resume(g);
    player_enter_door(g);
}

ROUTINE(unfreeze_after_boss_death) {
    static const uint32_t frozen[] = {
        WRAM_FREEZE_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, WRAM_FREEZE_ENEMIES,
        WRAM_FREEZE_ITEMS, WRAM_FREEZE_EFFECTS, WRAM_FREEZE_SMALL_OBJECTS,
        WRAM_FREEZE_CAMERA,
    };
    for (uint32_t i = 0u; i < 7u; i++) {
        set_ram8(g, frozen[i], 0u);
    }
    set_obj8(g, OBJ_ACTIVE, 1u);
    g->y = 0xC8u;
    load_palette_set(g);
    health_left(g, resume_and_walk);
}

static uint16_t random_offset(Game *g, uint16_t mask) {
    random(g);
    uint16_t value = g->a & mask;
    uint16_t half = value >> 1;
    return (value & 1u) ? (uint16_t)(0u - half) : half;
}

ROUTINE(boss_explode_spawn_rays) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 9u);
        set_ram8(g, slot + OBJ_PARAM, 0x80u);
        set_ram8(g, slot + OBJ_SPAWN_FLAG, obj8(g, OBJ_ATTR) & 0x40u);
        uint16_t across = random_offset(g, 0x1Fu);
        set_ram16(g, slot + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
        uint16_t down = random_offset(g, 0x0Fu);
        set_ram16(g, slot + OBJ_Y, (uint16_t)(down + obj16(g, OBJ_Y)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(boss_explode_spawn_blasts) {
    add_obj8(g, BLAST_TIMER, -1);
    if (obj8(g, BLAST_TIMER) == 0u) {
        play_random_explosion_sound(g);
        g->x = ram8(g, FLASH_TASK_STATE);
        set_obj8(g, BLAST_TIMER, rom8(g, BOSS_EXPLODE_SPAWN_BLASTS_DATA_3 + g->x));
        g->x = (uint8_t)(g->x * 4u);
        uint16_t offset = rom16(g, BOSS_EXPLODE_SPAWN_BLASTS_DATA + g->x);
        uint16_t spread = rom16(g, BOSS_EXPLODE_SPAWN_BLASTS_DATA_2 + g->x);
        set_ram16(g, 0x0000u, offset);
        set_ram16(g, 0x0002u, offset);
        set_ram16(g, 0x0004u, spread);
        set_ram16(g, 0x0006u, spread);
        spawn_effect_near(g);
    }
    boss_explode_draw(g);
}

ROUTINE(boss_explode_draw) {
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        return;
    }
    if (ram8(g, BACK_LAYER_BOSS) != 0u) {
        back_layer_follow_object(g);
    } else {
        draw_on_screen(g);
    }
}
