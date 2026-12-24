#include "common.h"

ROUTINE(update_radar_target) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    }
}
