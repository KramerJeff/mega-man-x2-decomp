#include "common.h"

#define M7A_REGISTER 0x211Bu
#define M7B_REGISTER 0x211Cu
#define PRODUCT_LOW 0x2134u
#define PRODUCT_MIDDLE 0x2135u
#define PRODUCT_HIGH 0x2136u
#define DIVIDEND_REGISTER 0x4204u
#define DIVISOR_REGISTER 0x4206u
#define QUOTIENT_REGISTER 0x4214u
#define SPARK_CX4_RADIUS 0x7F80u
#define SPARK_CX4_RADIUS_HIGH 0x7F82u
#define SPARK_CX4_ANGLE 0x7F83u
#define SPARK_CX4_OFFSET_X 0x7F86u
#define SPARK_CX4_OFFSET_Y 0x7F89u

#define SPARK_WAIT OBJ_SPAWN_FLAG
#define SPARK_ANGLE (OBJ_SPAWN_FLAG + 1u)
#define ORBIT_CENTRE 0x0D1Cu
#define GATHERED 0x0D52u
#define SPARKS_OUT 0x0D53u

#define LOB_X_SPEED 0x00u
#define LOB_Y_SPEED 0x02u
#define LOB_X 0x00u
#define LOB_Y 0x02u
#define LOB_TARGET_X 0x04u
#define LOB_TARGET_Y 0x06u
#define LOB_POWER 0x08u
#define LOB_DISTANCE 0x0Au
#define LOB_HEIGHT 0x0Cu
#define LOB_HEIGHT_HIGH 0x0Eu
#define LOB_ANGLE 0x10u
#define LOB_LEFT 0x12u
#define LOB_ABOVE 0x13u
#define LOB_TIME 0x14u
#define LOB_FALL 0x16u
#define LOB_STEP 0x18u
#define LOB_MISSED 0x1Au

ROUTINE(new_weapon_spark_start) {
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x0Du);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Du);
    set_obj16(g, OBJ_Y, 0x00E0u);
    random(g);
    set_obj16(g, OBJ_X, (uint16_t)((g->a & 0x1Fu) << 3));
    set_obj16(g, OBJ_X_SPEED, 0u);
    start_anim(g, obj16(g, OBJ_Y_SPEED) >= 0x0C00u ? 9u : 8u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(new_weapon_spark_rise) {
    if (ram8(g, GATHERED) == 0u) {
        check_far_off_screen(g);
        if (g->c) {
            add_ram8(g, SPARKS_OUT, -1);
            remove_object(g);
            return;
        }
        move_object(g);
        step_and_draw(g);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, SPARK_WAIT, (uint8_t)((random8(g) & 0x3Fu) + 1u));
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_STATE, 4u);
}

static void steer(Game *g, uint32_t speed, bool forward) {
    set_obj16(g, speed, (uint16_t)(obj16(g, speed) + (forward ? 0x20 : -0x20)));
}

ROUTINE(new_weapon_spark_chase) {
    uint16_t x = obj16(g, OBJ_X);
    bool behind_x = (x & 0x8000u) || ((uint16_t)(x - ram16(g, 0x0D1Du)) & 0x8000u);
    steer(g, OBJ_X_SPEED, behind_x);
    uint16_t y = obj16(g, OBJ_Y);
    bool behind_y = (y & 0x8000u) || ((uint16_t)(y - ram16(g, 0x0D20u)) & 0x8000u);
    steer(g, OBJ_Y_SPEED, !behind_y);
    move_object(g);
    step_and_draw(g);
}

ROUTINE(place_new_weapon_spark) {
    uint32_t x = (uint32_t)ram16(g, ORBIT_CENTRE) + reg_read16(g, SPARK_CX4_OFFSET_X);
    set_obj16(g, OBJ_X_SUB, (uint16_t)x);
    uint8_t extend = (reg_read8(g, SPARK_CX4_OFFSET_X + 1u) & 0x80u) ? 0xFFu : 0u;
    set_obj8(g, OBJ_X + 1u, (uint8_t)(extend + ram8(g, ORBIT_CENTRE + 2u) + (x >> 16)));
    uint16_t height = ram16(g, ORBIT_CENTRE + 3u);
    uint16_t offset = reg_read16(g, SPARK_CX4_OFFSET_Y);
    set_obj16(g, OBJ_Y_SUB, (uint16_t)(height - offset));
    uint8_t sign = (reg_read8(g, SPARK_CX4_OFFSET_Y + 1u) & 0x80u) ? 0xFFu : 0u;
    set_ram8(g, 0x0000u, sign);
    set_obj8(g, OBJ_Y + 1u, (uint8_t)(ram8(g, ORBIT_CENTRE + 5u) - sign - (height < offset)));
}

ROUTINE(new_weapon_spark_orbit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        set_obj8(g, SPARK_ANGLE, random8(g));
        random(g);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(g->a - 0x8000u));
        set_obj16(g, OBJ_Y_SPEED, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    reg_write16(g, SPARK_CX4_RADIUS, (uint16_t)(obj8(g, SPARK_ANGLE) * 2u));
    reg_write16(g, SPARK_CX4_ANGLE, obj16(g, OBJ_X_SPEED));
    reg_write8(g, SPARK_CX4_RADIUS_HIGH, 0u);
    g->y = 0x10u;
    set_a8(g, 2u);
    cx4_run(g);
    place_new_weapon_spark(g);
    step_and_draw(g);
    add_obj8(g, SPARK_ANGLE, 2);
    uint16_t swing = obj16(g, OBJ_Y_SPEED);
    swing = (uint16_t)((obj16(g, OBJ_X_SPEED) & 0x8000u) ? swing + 0x20u : swing - 0x20u);
    set_obj16(g, OBJ_Y_SPEED, swing);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(swing + obj16(g, OBJ_X_SPEED)));
}

ROUTINE(new_weapon_spark_restart) {
    set_obj8(g, 0x02u, 0u);
}

ROUTINE(update_new_weapon_spark) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: new_weapon_spark_start(g); break;
    case 2u: new_weapon_spark_rise(g); break;
    case 4u: new_weapon_spark_orbit(g); break;
    default: break;
    }
}

ROUTINE(new_weapon_spark_nothing) {
    (void)g;
}

ROUTINE(list_pickup_items) {
    uint16_t count = 0u;
    for (uint16_t slot = 0x1518u; slot < 0x1818u; slot = (uint16_t)(slot + 0x30u)) {
        if (ram16(g, slot + OBJ_ACTIVE) == 0u) {
            continue;
        }
        uint8_t type = ram8(g, slot + OBJ_TYPE);
        if (type != 0u && type != 3u && (type < 6u || type == 0x0Bu)) {
            set_ram16(g, count, slot);
            count = (uint16_t)(count + 2u);
        }
    }
    g->x = 0x18u;
    g->y = count & 0xFFu;
}

ROUTINE(face_player) {
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    uint8_t facing = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0x40u : 0u;
    set_a8(g, facing);
    set_obj_bits(g, OBJ_ATTR, facing);
}

static void multiply(Game *g, uint8_t low, uint8_t high, uint8_t by) {
    reg_write8(g, M7A_REGISTER, low);
    reg_write8(g, M7A_REGISTER, high);
    reg_write8(g, M7B_REGISTER, 0u);
    reg_write8(g, M7B_REGISTER, by);
}

ROUTINE(set_lob_speeds) {
    uint16_t at = (uint16_t)((uint8_t)(obj8(g, LOB_ANGLE) + 1u) * 4u);
    uint32_t tables[2] = {SET_LOB_SPEEDS_DATA, SET_LOB_SPEEDS_DATA_3};
    uint32_t speeds[2] = {LOB_X_SPEED, LOB_Y_SPEED};
    for (int axis = 0; axis < 2; axis++) {
        uint8_t low = table8(g, tables[axis], at);
        uint8_t high = table8(g, axis == 0 ? SET_LOB_SPEEDS_DATA_2 : SET_LOB_SPEEDS_DATA_4, at);
        multiply(g, low, high, obj8(g, LOB_POWER));
        reg_read8(g, PRODUCT_LOW);
        set_obj8(g, speeds[axis], reg_read8(g, PRODUCT_MIDDLE));
        set_obj8(g, speeds[axis] + 1u, reg_read8(g, PRODUCT_HIGH));
    }
    g->x = at & 0xFFu;
}

ROUTINE(compare_lob_distance) {
    multiply(g, obj8(g, LOB_X_SPEED), obj8(g, LOB_X_SPEED + 1u), obj8(g, LOB_TIME));
    reg_read8(g, PRODUCT_LOW);
    g->c = reg_read16(g, PRODUCT_MIDDLE) >= obj16(g, LOB_DISTANCE);
}

ROUTINE(find_lob_time) {
    set_obj16(g, LOB_TIME, 0u);
    set_obj16(g, LOB_MISSED, 0u);
    set_obj16(g, LOB_FALL, obj16(g, LOB_Y_SPEED));
    uint16_t height = 0u;
    for (;;) {
        uint32_t next = (uint32_t)height + obj16(g, LOB_FALL);
        if (next > 0xFFFFu || next >= obj16(g, LOB_HEIGHT_HIGH)) {
            break;
        }
        height = (uint16_t)next;
        set_obj16(g, LOB_TIME, (uint16_t)(obj16(g, LOB_TIME) + 1u));
        if (obj8(g, LOB_ABOVE) != 0u) {
            uint16_t faster = (uint16_t)(obj16(g, LOB_FALL) + 0x40u);
            if (faster >= 0x2000u) {
                break;
            }
            set_obj16(g, LOB_FALL, faster);
        } else {
            if (obj16(g, LOB_FALL) < 0x40u) {
                set_obj16(g, LOB_MISSED, (uint16_t)(obj16(g, LOB_MISSED) + 1u));
                break;
            }
            set_obj16(g, LOB_FALL, (uint16_t)(obj16(g, LOB_FALL) - 0x40u));
        }
    }
    reg_write16(g, DIVIDEND_REGISTER, obj16(g, LOB_Y_SPEED));
    reg_write8(g, DIVISOR_REGISTER, 0x40u);
    uint16_t rise = (uint16_t)(reg_read16(g, QUOTIENT_REGISTER) << 1);
    g->x = obj8(g, LOB_ABOVE);
    if (g->x != 0u) {
        set_obj16(g, LOB_TIME, (uint16_t)(rise + obj16(g, LOB_TIME)));
    } else {
        set_obj16(g, LOB_TIME, (uint16_t)(rise - obj16(g, LOB_TIME)));
    }
}

static bool aim_again(Game *g) {
    set_lob_speeds(g);
    find_lob_time(g);
    if (obj8(g, LOB_MISSED) != 0u) {
        return true;
    }
    compare_lob_distance(g);
    return g->c;
}

ROUTINE(aim_lob) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_obj16(g, LOB_LEFT, 0u);
    set_obj16(g, LOB_ANGLE, 0xFFFFu);
    uint16_t distance = (uint16_t)(obj16(g, LOB_X) - obj16(g, LOB_TARGET_X));
    if (distance & 0x8000u) {
        set_obj16(g, LOB_LEFT, (uint16_t)(obj16(g, LOB_LEFT) + 1u));
        distance = (uint16_t)(0u - distance);
    }
    set_obj16(g, LOB_DISTANCE, distance);
    uint16_t height = (uint16_t)(obj16(g, LOB_TARGET_Y) - obj16(g, LOB_Y));
    if (!((uint16_t)(height - 0x100u) & 0x8000u)) {
        height = 0x00FFu;
    }
    if (height & 0x8000u) {
        set_obj16(g, LOB_ABOVE, (uint16_t)(obj16(g, LOB_ABOVE) + 1u));
        height = (uint16_t)(0u - height);
    }
    set_obj16(g, LOB_HEIGHT, height);
    set_obj16(g, LOB_HEIGHT_HIGH, (uint16_t)((height << 8) | (height >> 8)));
    set_obj16(g, LOB_POWER, (uint16_t)(obj16(g, LOB_POWER) >> 5));
    if (aim_again(g)) {
        set_obj8(g, LOB_STEP, 0x10u);
        set_obj8(g, LOB_ANGLE, 0x20u);
        do {
            set_lob_speeds(g);
            find_lob_time(g);
            bool raise_angle = obj8(g, LOB_MISSED) != 0u;
            if (!raise_angle) {
                compare_lob_distance(g);
                raise_angle = g->c;
            }
            int step = obj8(g, LOB_STEP);
            add_obj8(g, LOB_ANGLE, raise_angle ? step : -step);
            set_obj8(g, LOB_STEP, (uint8_t)(obj8(g, LOB_STEP) >> 1));
        } while (obj8(g, LOB_STEP) != 0u);
        set_lob_speeds(g);
    }
    if (obj8(g, LOB_LEFT) != 0u) {
        set_obj16(g, LOB_X_SPEED, (uint16_t)(0u - obj16(g, LOB_X_SPEED)));
    }
    g->dp = page;
}
