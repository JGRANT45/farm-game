#ifndef MAP_H
#define MAP_H

#include "biome.h"

#define MAP_MIN       5
#define MAP_MAX       30
#define JUMPS_NEEDED  3

#define T_EMPTY  '.'
#define T_TREE   'T'
#define T_ROCK   'R'
#define T_WALL   '#'
#define T_HERO   '@'
#define T_PORTAL 'P'
#define T_CAMP   '^'

/* Структура карты (ЛР5, п.1) */
struct Map {
    char **grid;
    int width;
    int height;
    int floor_num;
    enum Biome biome;
    int portal_active;
    int jumps;
    int camp_x, camp_y;
    int map_drawn;   /* вариант 6: этаж уже зарисован? */
};

struct Map *map_create(enum Biome biome, int floor_num);
void map_free(struct Map *m);
void map_render(const struct Map *m);
int map_step(struct Map *m, int *hx, int *hy, int dx, int dy);
int map_put_random(struct Map *m, char sym);

#endif // MAP_H