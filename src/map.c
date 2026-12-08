#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <stdio.h>

static char **alloc_grid(int h, int w) {
    char **g = (char **)malloc(h * sizeof(char *));
    if (!g) return NULL;
    for (int i = 0; i < h; i++) {
        g[i] = (char *)malloc(w * sizeof(char));
        if (!g[i]) { while (i > 0) free(g[--i]); free(g); return NULL; }
    }
    return g;
}

struct Map *map_create(enum Biome biome, int floor_num) {
    struct Map *m = (struct Map *)malloc(sizeof(struct Map));
    if (!m) return NULL;

    m->width = rnd(MAP_MIN, MAP_MAX);
    m->height = rnd(MAP_MIN, MAP_MAX);
    m->floor_num = floor_num;
    m->biome = biome;
    m->portal_active = 0;
    m->jumps = 0;
    m->map_drawn = 0;
    m->camp_x = m->camp_y = -1;
    m->grid = alloc_grid(m->height, m->width);
    if (!m->grid) { free(m); return NULL; }

    const BiomeParams *bp = biome_get_params(biome);
    int pct = rnd(bp->obstacle_pct_min, bp->obstacle_pct_max);

    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++) {
            if (rnd(1, 100) <= pct) {
                int k = rnd(1, 100);
                m->grid[y][x] = (k <= 60) ? T_TREE : (k <= 90) ? T_ROCK : T_WALL;
            } else {
                m->grid[y][x] = T_EMPTY;
            }
        }

    if (map_put_random(m, T_CAMP)) {
        for (int y = 0; y < m->height; y++)
            for (int x = 0; x < m->width; x++)
                if (m->grid[y][x] == T_CAMP) { m->camp_x = x; m->camp_y = y; }
    }
    return m;
}

void map_free(struct Map *m) {
    if (!m) return;
    if (m->grid) {
        for (int i = 0; i < m->height; i++) free(m->grid[i]);
        free(m->grid);
    }
    printf("Память структуры по адресу %p освобождена\n", (void *)m);
    free(m);
}

void map_render(const struct Map *m) {
    if (!m) return;
    const BiomeParams *bp = biome_get_params(m->biome);
    printf("\n--- Этаж %d | Биом: %s | Размер: %dx%d ---\n",
           m->floor_num, bp->name, m->width, m->height);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) putchar(m->grid[y][x]);
        putchar('\n');
    }
}

int map_put_random(struct Map *m, char sym) {
    for (int i = 0; i < 200; i++) {
        int y = rnd(0, m->height - 1);
        int x = rnd(0, m->width - 1);
        if (m->grid[y][x] == T_EMPTY) { m->grid[y][x] = sym; return 1; }
    }
    return 0;
}

int map_step(struct Map *m, int *hx, int *hy, int dx, int dy) {
    int nx = *hx + dx, ny = *hy + dy;
    int wrapped = 0;
    if (nx < 0) { nx += m->width; wrapped = 1; }
    else if (nx >= m->width) { nx -= m->width; wrapped = 1; }
    if (ny < 0) { ny += m->height; wrapped = 1; }
    else if (ny >= m->height) { ny -= m->height; wrapped = 1; }

    char t = m->grid[ny][nx];
    if (t == T_WALL || t == T_TREE || t == T_ROCK) return -1;

    m->grid[*hy][*hx] = T_EMPTY;
    m->grid[ny][nx] = T_HERO;
    *hx = nx; *hy = ny;
    if (wrapped) m->jumps++;

    if (t == T_PORTAL) return 1;
    if (t == T_CAMP) return 2;
    return 0;
}