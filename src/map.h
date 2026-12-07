#ifndef MAP_H
#define MAP_H

#include "biome.h"

/* ============================================================
 * МОДУЛЬ MAP (ЛР5)
 * Назначение: структура карты, генерация, перемещение.
 * ============================================================ */

/* ---------- Константы карты ---------- */
#define MAP_MIN       5      /* минимальный размер карты */
#define MAP_MAX       30     /* максимальный размер карты */
#define JUMPS_NEEDED  3      /* вариант 5 ЛР4: портал после 3 переходов */

/* ---------- Символы карты ---------- */
#define T_EMPTY  '.'   /* пустая клетка      */
#define T_TREE   'T'   /* дерево             */
#define T_ROCK   'R'   /* камень             */
#define T_WALL   '#'   /* стена              */
#define T_HERO   '@'   /* герой              */
#define T_PORTAL 'P'   /* портал (ЛР4)       */
#define T_CAMP   '^'   /* лагерь/костёр (ЛР4)*/

/* Структура карты (требование ЛР5, п.1) */
struct Map {
    char **grid;          /* двумерный динамический массив */
    int width;            /* ширина */
    int height;           /* высота */
    int floor_num;        /* номер этажа/локации */
    enum Biome biome;     /* биом (вариант 6 ЛР5) */
    int portal_active;    /* 1, если портал уже стоит на карте */
    int jumps;            /* переходов через край (для варианта 5 ЛР4) */
    int camp_x, camp_y;   /* координаты лагеря */
    int map_drawn;        /* вариант 6: этаж уже зарисован? */
};

/* ---------- Прототипы ---------- */

/* Создать новую карту (выделяет память, генерирует содержимое) */
struct Map *map_create(enum Biome biome, int floor_num);

/* Освободить карту с отладочным сообщением */
void map_free(struct Map *m);

/* Отрисовать карту */
void map_render(const struct Map *m);

/* Попытка шага героя. Возвращает:
 *  -1 — препятствие;
 *   0 — обычный шаг;
 *   1 — герой встал на портал;
 *   2 — герой встал на лагерь. */
int map_step(struct Map *m, int *hx, int *hy, int dx, int dy);

/* Поставить символ в случайную пустую клетку (1 — успех, 0 — нет места) */
int map_put_random(struct Map *m, char sym);

#endif

#include "player.h"

/* ==== Размеры и параметры ==== */
#define MAP_MIN       5
#define MAP_MAX       30
#define OBST_MIN      15
#define OBST_MAX      30
#define JUMPS_NEEDED  3

/* ==== Тайлы ==== */
#define T_EMPTY  '.'
#define T_TREE   'T'
#define T_ROCK   'R'
#define T_WALL   '#'
#define T_HERO   '@'
#define T_PORTAL 'P'

typedef struct Map {
    char **tiles;
    int    width;
    int    height;
    int    depth;
} Map;

/* Жизненный цикл */
Map  *map_create(int depth);
void  map_destroy(Map *m);

/* Печать */
void  map_print(const Map *m);

/* Движение: -1 блок, 0 шаг, 1 портал */
int   map_step(Map *m, Player *p, int dx, int dy, int *jumps);

#endif /* MAP_H */
