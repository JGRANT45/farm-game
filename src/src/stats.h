#ifndef STATS_H
#define STATS_H

typedef struct {
    int total_steps;
    int resources_gathered;
    int bushes_eaten;
    int monsters_defeated;
    int max_floor;
    int max_damage_dealt;
    int max_damage_taken;
    int min_floor_seconds;
    long total_play_seconds;
} Stats;

void stats_init(Stats *s);

#endif