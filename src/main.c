#include "utils.h"
#include "player.h"
#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>


/* ============================================================
 * КОНСТАНТЫ (требование ЛР4: никаких «магических чисел»)
 * ============================================================ */
#define INVENTORY_SIZE 10
#define MAX_ITEMS      10
#define MAX_NAME_LEN   32
#define MAX_LINE_LEN   256

#define SLOT_EMPTY     0
#define START_DAY      1
#define START_HOUR     8
#define HOURS_IN_DAY   24
#define MIN_SLOT       0
#define MAX_SLOT       (INVENTORY_SIZE - 1)
#define MIN_ITEM_ID    0
#define MAX_ITEM_ID    9

#define FILE_ITEMS     "items.txt"
#define FILE_INPUT     "input.txt"
#define FILE_OUTPUT    "output.txt"
#define FILE_DIARY     "diary.txt"

/* ---------- Параметры генерации карты (ЛР4) ---------- */
#define MAP_MIN      5      /* минимальный размер карты 5x5  */
#define MAP_MAX      30     /* максимальный размер карты 30x30 */
#define OBST_MIN     15     /* минимальная вероятность препятствий, % */
#define OBST_MAX     30     /* максимальная вероятность препятствий, % */
#define JUMPS_NEEDED 3      /* вариант 5: портал появляется после 3 переходов через край */

/* ---------- Символы карты ---------- */
#define T_EMPTY  '.'   /* пустая клетка                    */
#define T_TREE   'T'   /* дерево (препятствие)             */
#define T_ROCK   'R'   /* камень (препятствие)             */
#define T_WALL   '#'   /* стена                            */
#define T_HERO   '@'   /* герой                            */
#define T_PORTAL 'P'   /* портал (вариант 5)               */

/* Каталог названий предметов (загружается из items.txt или задаётся по умолчанию) */
char item_names[MAX_ITEMS][MAX_NAME_LEN];

/* ============================================================
 * ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ВВОДА («защита от дурака»)
 * ============================================================ */

/* Очистка буфера stdin после scanf — чтобы «мусор» не ломал следующий ввод */
static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Безопасное чтение целого числа в диапазоне [min; max].
 * Возвращает 1 при успехе, 0 при ошибке (не число / вне диапазона). */
static int read_int(const char *prompt, int min, int max, int *out) {
    int value;
    printf("%s", prompt);
    if (scanf("%d", &value) != 1) {
        printf("Ошибка: нужно ввести целое число.\n");
        clear_input();
        return 0;
    }
    clear_input();
    if (value < min || value > max) {
        printf("Ошибка: диапазон [%d; %d].\n", min, max);
        return 0;
    }
    *out = value;
    return 1;
}

/* ============================================================
 * ФУНКЦИИ ЛР2–3 (старый функционал фермера — остаётся по требованию ЛР4)
 * ============================================================ */

/* Загрузка названий предметов из items.txt.
 * Если файла нет — используются стандартные названия (защита от отсутствия файла). */
static void load_item_names(void) {
    FILE *f = fopen(FILE_ITEMS, "r");
    if (f == NULL) {
        printf("[!] Файл %s не найден. Использую стандартные названия.\n", FILE_ITEMS);
        strcpy(item_names[0], "Пусто");
        strcpy(item_names[1], "Дерево");
        strcpy(item_names[2], "Камень");
        strcpy(item_names[3], "Семена");
        strcpy(item_names[4], "Железо");
        strcpy(item_names[5], "Золото");
        strcpy(item_names[6], "Яблоко");
        strcpy(item_names[7], "Хлеб");
        strcpy(item_names[8], "Вода");
        strcpy(item_names[9], "Инструмент");
        return;
    }
    char line[MAX_LINE_LEN];
    int idx = 0;
    /* Читаем максимум MAX_ITEMS строк; пустые пропускаем */
    while (idx < MAX_ITEMS && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        strncpy(item_names[idx], line, MAX_NAME_LEN - 1);
        item_names[idx][MAX_NAME_LEN - 1] = '\0';
        idx++;
    }
    fclose(f);
    /* Если в файле меньше строк — добиваем заглушками */
    for (int i = idx; i < MAX_ITEMS; i++) {
        snprintf(item_names[i], MAX_NAME_LEN, "Предмет %d", i);
    }
}

/* Показать текущее игровое время */
static void show_clock(int day, int hour) {
    printf("Текущее время: День %d, %02d:00\n", day, hour);
}

/* Промотать время на N часов с переносом через сутки */
static void pass_time(int *day, int *hour) {
    int worked = 0;
    if (!read_int("Сколько часов хотите потратить на работу? ", 0, 100000, &worked)) return;
    *hour += worked;
    while (*hour >= HOURS_IN_DAY) {
        *hour -= HOURS_IN_DAY;
        (*day)++;
    }
    printf("Новое время: День %d, %02d:00\n", *day, *hour);
}

/* Вывод инвентаря: слот → ID → название */
static void print_inventory(const int inv[INVENTORY_SIZE]) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, inv[i], item_names[inv[i]]);
    }
}

/* Положить предмет в слот (с проверкой ввода) */
static void put_item(int inv[INVENTORY_SIZE]) {
    int slot = 0, id = 0;
    if (!read_int("Введите индекс слота (0-9): ", MIN_SLOT, MAX_SLOT, &slot)) return;
    if (!read_int("Введите ID предмета (0-9): ", MIN_ITEM_ID, MAX_ITEM_ID, &id)) return;
    inv[slot] = id;
    printf("Предмет [%d] (%s) положен в слот %d.\n", id, item_names[id], slot);
}

/* Выбросить предмет из слота */
static void drop_item(int inv[INVENTORY_SIZE]) {
    int slot = 0;
    if (!read_int("Введите индекс слота (0-9): ", MIN_SLOT, MAX_SLOT, &slot)) return;
    if (inv[slot] == SLOT_EMPTY) {
        printf("Слот %d уже пуст.\n", slot);
        return;
    }
    printf("Из слота %d выброшен [%d] (%s).\n", slot, inv[slot], item_names[inv[slot]]);
    inv[slot] = SLOT_EMPTY;
}

/* ВАРИАНТ 6 ЛР2: поиск слотов с ID > a */
static void variant_search_heavy(const int inv[INVENTORY_SIZE]) {
    int a = 0;
    if (!read_int("Введите ID предмета a (0-9): ", MIN_ITEM_ID, MAX_ITEM_ID, &a)) return;
    printf("Слоты с предметами, чей ID строго больше %d:\n", a);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inv[i] > a) {
            printf("  Слот %d: [%d] (%s)\n", i, inv[i], item_names[inv[i]]);
            found = 1;
        }
    }
    if (!found) printf("  Таких предметов нет.\n");
}

/* Поиск предмета по названию (доп. функционал) */
static void find_by_name(const int inv[INVENTORY_SIZE]) {
    char name[MAX_NAME_LEN];
    printf("Введите название предмета: ");
    if (scanf("%31s", name) != 1) { clear_input(); return; }
    clear_input();

    int target_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(item_names[i], name) == 0) { target_id = i; break; }
    }
    if (target_id == -1) { printf("Название '%s' не найдено в каталоге.\n", name); return; }

    printf("Предмет '%s' (ID %d). Слоты: ", name, target_id);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inv[i] == target_id) { printf("%d ", i); found = 1; }
    }
    if (!found) printf("(в рюкзаке нет)");
    printf("\n");
}

/* Запись состояния в дневник (append в diary.txt) */
static void write_diary(const char *farmer_name, int day, int hour, const int inv[INVENTORY_SIZE]) {
    FILE *f = fopen(FILE_DIARY, "a");
    if (f == NULL) { printf("[!] Не удалось открыть %s\n", FILE_DIARY); return; }

    fprintf(f, "=== Дневник: %s ===\n", farmer_name);
    fprintf(f, "Время: День %d, %02d:00\n", day, hour);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inv[i] != SLOT_EMPTY) fprintf(f, "  Слот %d: %s\n", i, item_names[inv[i]]);
    }
    fprintf(f, "====================\n\n");
    fclose(f);
    printf("Сохранено в %s\n", FILE_DIARY);
}

/* ВАРИАНТ ЛР3: обработка логов input.txt → output.txt + счётчики INFO/WARN/ERROR */
static void variant_process_logs(void) {
    FILE *in = fopen(FILE_INPUT, "r");
    if (in == NULL) { printf("[!] Нет файла %s\n", FILE_INPUT); return; }

    FILE *out = fopen(FILE_OUTPUT, "w");
    if (out == NULL) { fclose(in); return; }

    char line[MAX_LINE_LEN];
    int line_num = 0, c_info = 0, c_warn = 0, c_err = 0;

    while (fgets(line, sizeof(line), in)) {
        line_num++;
        line[strcspn(line, "\n")] = '\0';

        if (strncmp(line, "[INFO]", 6) == 0) {
            c_info++;
        } else if (strncmp(line, "[WARN]", 6) == 0) {
            c_warn++;
            fprintf(out, "Строка %d: %s\n", line_num, line + 6);
            printf("Строка %d: %s\n", line_num, line + 6);
        } else if (strncmp(line, "[ERROR]", 7) == 0) {
            c_err++;
            fprintf(out, "Строка %d: %s\n", line_num, line + 7);
            printf("Строка %d: %s\n", line_num, line + 7);
        }
    }
    fclose(in);
    fclose(out);

    printf("\nINFO: %d | WARN: %d | ERROR: %d\n", c_info, c_warn, c_err);
}

/* Главное меню фермера (пункт 10 — приключение, ЛР4) */
static void print_menu(const char *farmer_name) {
    printf("\n===== Фермер: %s =====\n", farmer_name);
    printf("[0] Выход\n[1] Часы\n[2] Промотать время\n[3] Инвентарь\n");
    printf("[4] Положить\n[5] Выбросить\n[6] Поиск тяжестей\n");
    printf("[7] Поиск по названию\n");
    printf("[8] Записать в дневник\n");
    printf("[9] Логи\n");
    printf("[10] Приключение\n");
    printf("Выберите пункт: ");
}

/* ============================================================
 * ДИНАМИЧЕСКАЯ КАРТА (ядро ЛР4)
 * ============================================================ */

/* Случайное число в [min; max] включительно */
static int rnd(int min, int max) {
    return min + rand() % (max - min + 1);
}

/* Выделение двумерного динамического массива char** (height × width).
 * По требованию ЛР4 карта хранится СТРОГО в динамической памяти. */
static char **alloc_map(int h, int w) {
    char **m = (char **)malloc(h * sizeof(char *));   /* массив указателей на строки */
    if (!m) return NULL;
    for (int i = 0; i < h; i++) {
        m[i] = (char *)malloc(w * sizeof(char));      /* каждая строка — отдельный malloc */
        if (!m[i]) {                                  /* если память кончилась — откат */
            while (i > 0) free(m[--i]);
            free(m);
            return NULL;
        }
    }
    return m;
}

/* Освобождение карты в ОБРАТНОМ порядке: сначала строки, потом массив указателей.
 * Требование ЛР4: «Память нужно освобождать в обратном порядке». */
static void free_map(char **m, int h) {
    if (!m) return;
    for (int i = 0; i < h; i++) free(m[i]);
    free(m);
}

/* Поставить символ sym в случайную пустую клетку.
 * Возвращает 1 при успехе, 0 — если не нашлось места (200 попыток). */
static int put_random(char **m, int h, int w, char sym) {
    for (int i = 0; i < 200; i++) {
        int y = rnd(0, h - 1), x = rnd(0, w - 1);
        if (m[y][x] == T_EMPTY) { m[y][x] = sym; return 1; }
    }
    return 0;
}

/* Генерация карты «Лес-кольцо» (вариант 5).
 * ВАЖНО: по варианту 5 карта НЕ имеет сплошных границ из стен —
 * поэтому стены # здесь лишь как случайные препятствия, а не периметр.
 * Границы обрабатываются телепортацией (см. step()). */
static char **gen_map(int h, int w, int *hx, int *hy, int need_portal) {
    char **m = alloc_map(h, w);
    if (!m) return NULL;

    /* Заполняем карту: препятствия с вероятностью OBST_MIN..OBST_MAX % */
    int pct = rnd(OBST_MIN, OBST_MAX);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int r = rnd(1, 100);
            if (r <= pct) {
                /* Среди препятствий: 60% деревья, 30% камни, 10% стены */
                int k = rnd(1, 100);
                m[y][x] = (k <= 60) ? T_TREE : (k <= 90) ? T_ROCK : T_WALL;
            } else {
                m[y][x] = T_EMPTY;
            }
        }

    /* Герой — в центре карты */
    *hx = w / 2;
    *hy = h / 2;
    m[*hy][*hx] = T_HERO;

    /* Если уже «заблудился» — сразу ставим портал (для повторного вызова) */
    if (need_portal) put_random(m, h, w, T_PORTAL);
    return m;
}

/* Шаг героя.
 * ВАРИАНТ 5 «Лес-кольцо»:
 *   - выход за край экрана → телепорт на противоположную сторону
 *     (математика координат по модулю, БЕЗ регенерации массива);
 *   - каждый такой «переход через край» увеличивает счётчик jumps;
 *   - возврат: -1 — препятствие/стена, 0 — обычный шаг, 1 — герой встал на портал P. */
static int step(char **m, int h, int w, int *hx, int *hy,
                int dx, int dy, int *jumps) {
    int nx = *hx + dx, ny = *hy + dy;
    int wrapped = 0;              /* флаг: был ли переход через край */

    /* --- Телепортация через край (вариант 5) --- */
    if (nx < 0)       { nx += w; wrapped = 1; }   /* ушёл влево  → появился справа */
    else if (nx >= w) { nx -= w; wrapped = 1; }   /* ушёл вправо → появился слева  */
    if (ny < 0)       { ny += h; wrapped = 1; }   /* ушёл вверх  → появился снизу  */
    else if (ny >= h) { ny -= h; wrapped = 1; }   /* ушёл вниз   → появился сверху */

    /* Проверка проходимости: сквозь #, T, R ходить нельзя */
    char t = m[ny][nx];
    if (t == T_WALL || t == T_TREE || t == T_ROCK) return -1;

    /* Двигаем героя: старая клетка становится пустой, новая — @ */
    m[*hy][*hx] = T_EMPTY;
    m[ny][nx]   = T_HERO;
    *hx = nx;
    *hy = ny;
    if (wrapped) (*jumps)++;      /* считаем «переходы через край» */

    return (t == T_PORTAL) ? 1 : 0;  /* 1 — если встали на портал */
}

/* ============================================================
 * ПУНКТ 10 МЕНЮ: ПРИКЛЮЧЕНИЕ (вариант 5 «Лес-кольцо»)
 * ============================================================ */
static void adventure(void) {
    srand((unsigned)time(NULL));

    /* Стартовая карта случайного размера 5..30 */
    int h = rnd(MAP_MIN, MAP_MAX), w = rnd(MAP_MIN, MAP_MAX);
    int hx, hy;                   /* координаты героя */
    int jumps = 0;                /* счётчик переходов через край */
    int dist = 0;                 /* «дальность от дома» — пройдено карт */
    int need_portal = 0;          /* флаг: портал уже стоит на карте */

static void print_menu(void) {
    printf("\n===== Меню =====\n");
    printf("[0] Выход\n");
    printf("[1] Создать/пересоздать персонажа\n");
    printf("[2] Карточка персонажа\n");
    printf("[3] Часы\n");
    printf("[4] Промотать время\n");
    printf("[5] Положить предмет\n");
    printf("[6] Выбросить предмет\n");
    printf("[7] Поиск тяжестей\n");
    printf("[8] Поиск по названию\n");
    printf("[9] Записать в дневник\n");
    printf("[10] Логи\n");
    printf("[11] Отправиться в приключение\n");
    printf("Выберите пункт: ");
}

static void adventure(Player *player, int *day, int *hour) {
    if (player == NULL) { printf("Сначала создайте персонажа.\n"); return; }

    srand((unsigned)time(NULL));

    int depth = 1;
    int jumps = 0, dist = 0, need_portal = 0;
    Map *map = map_create(depth);
    if (!map) return;


    player->x = map->width / 2;
    player->y = map->height / 2;
    map->tiles[player->y][player->x] = T_HERO;

    printf("\n=== Приключение: лес-кольцо ===\n");
    printf("W/A/S/D — шаг, Q — домой. Край телепортирует.\n");
    printf("После %d переходов через край появится портал P.\n\n", JUMPS_NEEDED);

    /* Игровой цикл: пока не нажали Q */
    while (1) {

        printf("\nДальность: %d | Переходов: %d\n", dist, jumps);

        /* Отрисовка карты */
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) putchar(m[y][x]);
            putchar('\n');
        }

        printf("\nДальность: %d | Переходов: %d | День %d, %02d:00\n",
               dist, jumps, *day, *hour);
        map_print(map);


        /* Ввод направления */
        printf("Ход (W/A/S/D/Q): ");
        char c;
        if (scanf(" %c", &c) != 1) { clear_input(); continue; }
        clear_input();

        int dx = 0, dy = 0;
        if      (c == 'w' || c == 'W') dy = -1;
        else if (c == 's' || c == 'S') dy =  1;
        else if (c == 'a' || c == 'A') dx = -1;
        else if (c == 'd' || c == 'D') dx =  1;
        else if (c == 'q' || c == 'Q') { printf("Домой.\n"); break; }
        else { printf("Только W/A/S/D/Q.\n"); continue; }


        /* Пытаемся шагнуть. Возможные исходы:
         *  -1 — препятствие (стоим на месте);
         *   0 — обычный шаг;
         *   1 — встали на портал P. */
        int r = step(m, h, w, &hx, &hy, dx, dy, &jumps);

        int r = map_step(map, player, dx, dy, &jumps);

        if (r == -1) { printf("Препятствие.\n"); continue; }

        /* ВАРИАНТ 5: после JUMPS_NEEDED переходов через край
         * на карте появляется портал P в случайном пустом месте. */
        if (jumps >= JUMPS_NEEDED && !need_portal) {
            if (put_random_public(map, T_PORTAL)) {
                need_portal = 1;
                printf("\n>>> Открылся портал P!\n");
            }
        }

        /* Встали на портал → переход на новую карту (вариант 5):
         *   - старая карта освобождается через free_map();
         *   - генерируется новый участок леса;
         *   - счётчик дальности dist увеличивается;
         *   - счётчик переходов и флаг портала сбрасываются. */
        if (r == 1) {
            printf("\n>>> Портал! Новая локация...\n");

            free_map(m, h);       /* ОБЯЗАТЕЛЬНО освобождаем старую карту */
            dist++;               /* «дальность от дома» растёт */
            jumps = 0;            /* новый счётчик для новой карты */
            need_portal = 0;
            h = rnd(MAP_MIN, MAP_MAX);
            w = rnd(MAP_MIN, MAP_MAX);
            m = gen_map(h, w, &hx, &hy, need_portal);
            if (!m) { printf("[!] Нет памяти.\n"); return; }
            printf("=== Новый участок (%dx%d) ===\n", w, h);
        }
    }

    /* Выход из приключения: освобождаем последнюю карту.
     * Требование ЛР4: при выходе память обязана быть освобождена. */
    free_map(m, h);
    printf("Карта освобождена.\n");
}

/* ============================================================
 * main() — циклическое меню (требование ЛР4)
 * ============================================================ */
int main(void) {
    char farmer_name[MAX_NAME_LEN];
    printf("Введите имя фермера: ");
    if (scanf("%31s", farmer_name) != 1) strcpy(farmer_name, "Безымянный");
    clear_input();

    load_item_names();

    int current_day = START_DAY;
    int current_hour = START_HOUR;
    /* Демонстрационный инвентарь: слоты 0..9 заполнены ID 1..9 и 0 */
    int inventory[INVENTORY_SIZE] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 };
    int choice = -1;

    /* Главный цикл: программа продолжает работать после каждого действия
     * и возвращает в меню (требование ЛР4). */

            map_destroy(map);
            dist++; jumps = 0; need_portal = 0;
            depth++;
            map = map_create(depth);
            if (!map) { printf("[!] Нет памяти.\n"); return; }
            player->x = map->width / 2;
            player->y = map->height / 2;
            map->tiles[player->y][player->x] = T_HERO;
            printf("=== Новый участок (глубина %d) ===\n", depth);
        }
    }

    map_destroy(map);
    printf("Карта освобождена.\n");
}

int main(void) {
    Player *player = NULL;
    int day = START_DAY, hour = START_HOUR;
    int choice = -1;

    load_item_names();


    do {
        print_menu();
        if (scanf("%d", &choice) != 1) { clear_input(); choice = -1; continue; }
        clear_input();

        switch (choice) {

            case 0: printf("Выход.\n"); break;
            case 1: show_clock(current_day, current_hour); break;
            case 2: pass_time(&current_day, &current_hour); break;
            case 3: print_inventory(inventory); break;
            case 4: put_item(inventory); break;
            case 5: drop_item(inventory); break;
            case 6: variant_search_heavy(inventory); break;
            case 7: find_by_name(inventory); break;
            case 8: write_diary(farmer_name, current_day, current_hour, inventory); break;
            case 9: variant_process_logs(); break;
            case 10: adventure(); break;   /* ЛР4 — приключение «Лес-кольцо» */

            case 0:
                printf("Выход.\n");
                break;
            case 1: {
                if (player != NULL) {
                    int confirm = 0;
                    if (!read_int("Удалить старого персонажа? (1 — да, 0 — нет): ",
                                  0, 1, &confirm) || !confirm) {
                        printf("Отмена.\n");
                        break;
                    }
                    player_destroy(player);
                }
                player = player_create();
                break;
            }
            case 2: player_print(player); break;
            case 3: show_clock(day, hour); break;
            case 4: pass_time(&day, &hour); break;
            case 5: player_put_item(player); break;
            case 6: player_drop_item(player); break;
            case 7: player_search_heavy(player); break;
            case 8: player_find_by_name(player); break;
            case 9: player_write_diary(player, day, hour); break;
            case 10: variant_process_logs(); break;
            case 11: adventure(player, &day, &hour); break;

            default: printf("Неверный пункт.\n"); break;
        }
    } while (choice != 0);

    if (player != NULL) player_destroy(player);
    return 0;
}