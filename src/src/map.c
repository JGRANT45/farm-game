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

int map_put_random(struct Map *m, char sym) {
    for (int i = 0; i < 200; i++) {
        int y = rnd(0, m->height - 1);
        int x = rnd(0, m->width - 1);
        if (m->grid[y][x] == T_EMPTY) { m->grid[y][x] = sym; return 1; }
    }
    return 0;
}

void map_spawn_ents(struct Map *m, int count) {
    for (int i = 0; i < count; i++)
        map_put_random(m, T_ENT);
    m->eco.ents_spawned += count;
    printf(">>> Гнев Природы! Энты восстали: +%d врагов!\n", count);
}

struct Map *map_create(int floor_num, int gentle_bonus) {
    struct Map *m = (struct Map *)malloc(sizeof(struct Map));
    if (!m) return NULL;

    m->width  = rnd(MAP_MIN, MAP_MAX);
    m->height = rnd(MAP_MIN, MAP_MAX);
    m->floor_num = floor_num;
    m->hero_x = m->width / 2;
    m->hero_y = m->height / 2;
    m->bushes_total = 0;
    m->bushes_eaten = 0;
    m->jumps = 0;
    m->portal_active = 0;
    m->camp_x = m->camp_y = -1;
    m->grid = alloc_grid(m->height, m->width);
    if (!m->grid) { free(m); return NULL; }

    int total_resources = 0;

    /* ЛР4 вариант 5: НЕТ сплошной рамки из стен — только случайные # внутри */
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            int r = rnd(1, 100);
            int pct_obst = rnd(MAP_OBST_MIN, MAP_OBST_MAX);
            if (r <= pct_obst) {
                m->grid[y][x] = T_WALL;
            } else if (r <= pct_obst + MAP_TREE_PCT) {
                m->grid[y][x] = T_TREE; total_resources++;
            } else if (r <= pct_obst + MAP_TREE_PCT + MAP_ANIM_PCT) {
                m->grid[y][x] = T_ANIMAL; total_resources++;
            } else if (r <= pct_obst + MAP_TREE_PCT + MAP_ANIM_PCT + MAP_BUSH_PCT) {
                m->grid[y][x] = T_BUSH; m->bushes_total++;
            } else {
                m->grid[y][x] = T_EMPTY;
            }
        }
    }

    /* Если прошлый этаж бережный — x2 кустов */
    if (gentle_bonus && m->bushes_total > 0) {
        int extra = m->bushes_total;
        for (int i = 0; i < extra; i++)
            if (map_put_random(m, T_BUSH)) m->bushes_total++;
        printf(">>> Бережный этаж: целебных кустов стало %d!\n", m->bushes_total);
    }

    /* ЛР4: лагерь ^ в случайном месте */
    if (map_put_random(m, T_CAMP)) {
        for (int y = 0; y < m->height; y++)
            for (int x = 0; x < m->width; x++)
                if (m->grid[y][x] == T_CAMP) { m->camp_x = x; m->camp_y = y; }
    }

    ecology_init(&m->eco, total_resources, gentle_bonus);

    /* Герой — в центре (или ближайшая пустая) */
    if (m->grid[m->hero_y][m->hero_x] != T_EMPTY) {
        for (int y = 0; y < m->height && m->grid[m->hero_y][m->hero_x] != T_EMPTY; y++)
            for (int x = 0; x < m->width; x++)
                if (m->grid[y][x] == T_EMPTY) { m->hero_x = x; m->hero_y = y; break; }
    }
    m->grid[m->hero_y][m->hero_x] = T_HERO;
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
    printf("\n--- Этаж %d | %dx%d | Ресурсов: %d%% | Кустов: %d | Переходов через край: %d ---\n",
           m->floor_num, m->width, m->height,
           ecology_cleared_percent(&m->eco),
           m->bushes_total, m->jumps);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) putchar(m->grid[y][x]);
        putchar('\n');
    }
}

int map_step(struct Map *m, int dx, int dy) {
    int nx = m->hero_x + dx;
    int ny = m->hero_y + dy;
    int wrapped = 0;

    /* ЛР4 вариант 5: выход за край → телепорт на противоположную сторону */
    if (nx < 0)              { nx += m->width;  wrapped = 1; }
    else if (nx >= m->width) { nx -= m->width;  wrapped = 1; }
    if (ny < 0)              { ny += m->height; wrapped = 1; }
    else if (ny >= m->height){ ny -= m->height; wrapped = 1; }

    char t = m->grid[ny][nx];
    if (t == T_WALL) return -1;

    int result = 0;

    if (t == T_TREE || t == T_ANIMAL) {
        m->grid[ny][nx] = T_EMPTY;
        int need_ents = ecology_on_cut(&m->eco);
        result = 1;
        printf(">>> Ресурс уничтожен! Гнев: %d (%d%%)\n",
               m->eco.anger, ecology_cleared_percent(&m->eco));
        if (need_ents && m->eco.ents_spawned < 5)
            map_spawn_ents(m, 2);
    } else if (t == T_BUSH) {
        m->grid[ny][nx] = T_EMPTY;
        m->bushes_eaten++;
        result = 2;
    } else if (t == T_ENT) {
        result = 3;
    } else if (t == T_PORTAL) {
        result = 4;
    } else if (t == T_CAMP) {
        result = 5;
    }

    /* Перемещаем героя */
    m->grid[m->hero_y][m->hero_x] = T_EMPTY;
    m->grid[ny][nx] = T_HERO;
    m->hero_x = nx;
    m->hero_y = ny;

    if (wrapped) {
        m->jumps++;
        printf(">>> Край! Телепорт на другую сторону (переходов: %d)\n", m->jumps);
    }

    return result;
}