#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <stdio.h>

/* Внутренняя функция: выделение char** (height × width).
 * Требование ЛР4/5: карта хранится строго в динамической памяти. */
static char **alloc_grid(int h, int w) {
    char **g = (char **)malloc(h * sizeof(char *));
    if (!g) return NULL;
    for (int i = 0; i < h; i++) {
        g[i] = (char *)malloc(w * sizeof(char));
        if (!g[i]) {
            /* Если не хватило памяти — откатываем уже выделенное */
            while (i > 0) free(g[--i]);
            free(g);
            return NULL;
        }
    }
    return g;
}

/* Создание карты: выбираем размер, генерируем препятствия
 * по параметрам биома (вариант 6), ставим лагерь. */
struct Map *map_create(enum Biome biome, int floor_num) {
    struct Map *m = (struct Map *)malloc(sizeof(struct Map));
    if (!m) return NULL;

    m->width  = rnd(MAP_MIN, MAP_MAX);
    m->height = rnd(MAP_MIN, MAP_MAX);
    m->floor_num = floor_num;
    m->biome = biome;
    m->portal_active = 0;
    m->jumps = 0;
    m->map_drawn = 0;
    m->camp_x = m->camp_y = -1;

    m->grid = alloc_grid(m->height, m->width);
    if (!m->grid) { free(m); return NULL; }

    /* % препятствий зависит от биома (вариант 6) */
    const BiomeParams *bp = biome_get_params(biome);
    int pct = rnd(bp->obstacle_pct_min, bp->obstacle_pct_max);

    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++) {
            if (rnd(1, 100) <= pct) {
                /* Среди препятствий: 60% деревья, 30% камни, 10% стены */
                int k = rnd(1, 100);
                m->grid[y][x] = (k <= 60) ? T_TREE : (k <= 90) ? T_ROCK : T_WALL;
            } else {
                m->grid[y][x] = T_EMPTY;
            }
        }

    /* Лагерь (вариант 5 ЛР4): ставим в случайную пустую клетку */
    if (map_put_random(m, T_CAMP)) {
        for (int y = 0; y < m->height; y++)
            for (int x = 0; x < m->width; x++)
                if (m->grid[y][x] == T_CAMP) { m->camp_x = x; m->camp_y = y; }
    }

    return m;
}

/* Освобождение карты.
 * Порядок: сначала строки, потом массив указателей.
 * Печатаем адрес — требование ЛР5. */
void map_free(struct Map *m) {
    if (!m) return;
    if (m->grid) {
        for (int i = 0; i < m->height; i++) free(m->grid[i]);
        free(m->grid);
    }

#include "player.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int rnd(int min, int max) {
    return min + rand() % (max - min + 1);
}

static char **alloc_tiles(int h, int w) {
    char **t = (char **)malloc(h * sizeof(char *));
    if (!t) return NULL;
    for (int i = 0; i < h; i++) {
        t[i] = (char *)malloc(w * sizeof(char));
        if (!t[i]) {
            while (i > 0) free(t[--i]);
            free(t);
            return NULL;
        }
    }
    return t;
}

static void free_tiles(char **t, int h) {
    if (!t) return;
    for (int i = 0; i < h; i++) free(t[i]);
    free(t);
}

static int put_random(char **t, int h, int w, char sym) {
    for (int i = 0; i < 200; i++) {
        int y = rnd(0, h - 1), x = rnd(0, w - 1);
        if (t[y][x] == T_EMPTY) { t[y][x] = sym; return 1; }
    }
    return 0;
}

Map *map_create(int depth) {
    Map *m = (Map *)malloc(sizeof(Map));
    if (!m) { printf("[!] Нет памяти под карту.\n"); return NULL; }

    m->width  = rnd(MAP_MIN, MAP_MAX);
    m->height = rnd(MAP_MIN, MAP_MAX);
    m->depth  = depth;

    m->tiles = alloc_tiles(m->height, m->width);
    if (!m->tiles) {
        printf("[!] Нет памяти под клетки.\n");
        free(m);
        return NULL;
    }

    int pct = rnd(OBST_MIN, OBST_MAX);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            int r = rnd(1, 100);
            if (r <= pct) {
                int k = rnd(1, 100);
                m->tiles[y][x] = (k <= 60) ? T_TREE : (k <= 90) ? T_ROCK : T_WALL;
            } else {
                m->tiles[y][x] = T_EMPTY;
            }
        }
    }
    return m;
}

void map_destroy(Map *m) {
    if (m == NULL) return;
    free_tiles(m->tiles, m->height);

    printf("Память структуры по адресу %p освобождена\n", (void *)m);
    free(m);
}


/* Отрисовка карты + строка с биомом */
void map_render(const struct Map *m) {
    if (!m) return;
    const BiomeParams *bp = biome_get_params(m->biome);
    printf("\n--- Этаж %d | Биом: %s | Размер: %dx%d ---\n",
           m->floor_num, bp->name, m->width, m->height);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) putchar(m->grid[y][x]);

void map_print(const Map *m) {
    if (m == NULL) return;
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) putchar(m->tiles[y][x]);

        putchar('\n');
    }
}


/* Поставить символ в случайную пустую клетку (до 200 попыток) */
int map_put_random(struct Map *m, char sym) {
    for (int i = 0; i < 200; i++) {
        int y = rnd(0, m->height - 1), x = rnd(0, m->width - 1);
        if (m->grid[y][x] == T_EMPTY) { m->grid[y][x] = sym; return 1; }
    }
    return 0;
}

/* Шаг героя (вариант 5 ЛР4 + биомы ЛР5).
 * Возвращает:
 *  -1 — препятствие;
 *   0 — обычный шаг;
 *   1 — встал на портал;
 *   2 — встал на лагерь. */
int map_step(struct Map *m, int *hx, int *hy, int dx, int dy) {
    int nx = *hx + dx, ny = *hy + dy;
    int wrapped = 0;

    /* Телепортация через край (вариант 5 ЛР4) */
    if (nx < 0)              { nx += m->width;  wrapped = 1; }
    else if (nx >= m->width) { nx -= m->width;  wrapped = 1; }
    if (ny < 0)              { ny += m->height; wrapped = 1; }
    else if (ny >= m->height){ ny -= m->height; wrapped = 1; }

    char t = m->grid[ny][nx];
    if (t == T_WALL || t == T_TREE || t == T_ROCK) return -1;

    m->grid[*hy][*hx] = T_EMPTY;
    m->grid[ny][nx] = T_HERO;
    *hx = nx; *hy = ny;
    if (wrapped) m->jumps++;

    if (t == T_PORTAL) return 1;
    if (t == T_CAMP)   return 2;
    return 0;

int map_step(Map *m, Player *p, int dx, int dy, int *jumps) {
    if (m == NULL || p == NULL) return -1;

    int nx = p->x + dx, ny = p->y + dy;
    int wrapped = 0;

    if (nx < 0)        { nx += m->width;  wrapped = 1; }
    else if (nx >= m->width)  { nx -= m->width;  wrapped = 1; }
    if (ny < 0)        { ny += m->height; wrapped = 1; }
    else if (ny >= m->height) { ny -= m->height; wrapped = 1; }

    char t = m->tiles[ny][nx];
    if (t == T_WALL || t == T_TREE || t == T_ROCK) return -1;

    m->tiles[p->y][p->x] = T_EMPTY;
    m->tiles[ny][nx]     = T_HERO;
    p->x = nx;
    p->y = ny;
    if (wrapped) (*jumps)++;

    return (t == T_PORTAL) ? 1 : 0;
}