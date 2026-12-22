#include "stats.h"

void stats_init(Stats *s) {
    if (!s) return;
    s->total_steps = 0;
    s->resources_gathered = 0;
    s->bushes_eaten = 0;
    s->monsters_defeated = 0;
    s->max_floor = 0;
    s->max_damage_dealt = 0;
    s->max_damage_taken = 0;
    s->min_floor_seconds = -1;
    s->total_play_seconds = 0;
}