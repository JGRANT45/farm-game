#ifndef MAP_H
#define MAP_H

#include "ecology.h"

#define MAP_MIN       5
#define MAP_MAX       30
#define JUMPS_NEEDED  3     /* ЛР4 вариант 5: портал после 3 переходов через край */

#define MAP_OBST_MIN  15
#define MAP_OBST_MAX  25
#define MAP_TREE_PCT  20
#define MAP_ANIM_PCT  10
#define MAP_BUSH_PCT  5

#define T_EMPTY  '.'
#define T_WALL   '#'
#define T_TREE   'T'   /* ресурс: дерево */
#define T_ANIMAL 'A'   /* ресурс: зверь */
#define T_BUSH   '+'   /* целебный куст */
#define T_ENT    'E'   /* энт (враг при гневе) */
#define T_HERO   '@'
#define T_PORTAL 'P'   /* ЛР4: портал на новый этаж */
#define T_CAMP   '^'   /* ЛР4: лагерь (выход домой) */

struct Map {
    char **grid;
    int width, height;
    int floor_num;
    EcologyState eco;
    int hero_x, hero_y;

    /* Лес-кольцо (ЛР4) */
    int jumps;           /* счётчик переходов через край */
    int portal_active;   /* 1, если портал уже стоит на карте */
    int camp_x, camp_y;  /* координаты лагеря */

    int bushes_total;
    int bushes_eaten;
};

struct Map *map_create(int floor_num, int gentle_bonus);
void map_free(struct Map *m);
void map_render(const struct Map *m);
int  map_put_random(struct Map *m, char sym);
void map_spawn_ents(struct Map *m, int count);

/* Шаг героя. Возвращает:
 *  -1 — стена;
 *   0 — обычный шаг;
 *   1 — срублен ресурс (T/A);
 *   2 — съеден куст (+);
 *   3 — атака энта (E);
 *   4 — герой встал на портал P (переход на этаж);
 *   5 — герой встал на лагерь ^. */
int  map_step(struct Map *m, int dx, int dy);

#endif