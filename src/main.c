#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "biome.h"

/* ============================================================
 * Игровое состояние (ЛР5: вместо глобальных переменных).
 * Все данные о мире хранятся здесь и передаются по указателю.
 * ============================================================ */
typedef struct {
    struct Player *player;   /* указатель на персонажа, изначально NULL */
    int day;                 /* текущий день */
    int hour;                /* текущий час */
} GameState;

/* Пункты меню — enum (требование ЛР5) */
enum MenuItem {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER,   /* 1 */
    MENU_CARD,            /* 2 */
    MENU_CLOCK,           /* 3 */
    MENU_WAIT,            /* 4 */
    MENU_REST,            /* 5 */
    MENU_PUT_ITEM,        /* 6 */
    MENU_DROP_ITEM,       /* 7 */
    MENU_SEARCH_HEAVY,    /* 8 */
    MENU_FIND_BY_NAME,    /* 9 */
    MENU_DIARY,           /* 10 */
    MENU_LOGS,            /* 11 */
    MENU_ADVENTURE        /* 12 */
};

/* Печать меню */
static void print_menu(void) {
    printf("\n===== Весёлый фермер (ЛР5) =====\n");
    printf("[1] Создать / пересоздать персонажа\n");
    printf("[2] Карточка персонажа\n");
    printf("[3] Часы\n");
    printf("[4] Ждать (промотать время)\n");
    printf("[5] Отдых (лечь спать)\n");
    printf("[6] Положить предмет\n");
    printf("[7] Выбросить предмет\n");
    printf("[8] Поиск тяжестей\n");
    printf("[9] Поиск по названию\n");
    printf("[10] Записать в дневник\n");
    printf("[11] Логи\n");
    printf("[12] Приключение\n");
    printf("[0] Выход\n");
    printf("Выберите пункт: ");
}

/* Проверка на существование героя (требование ЛР5):
 * используется во всех пунктах, где логически нужен персонаж. */
static int require_player(struct Player *p) {
    if (p == NULL) {
        printf("[!] Сначала создайте персонажа (пункт 1).\n");
        return 0;
    }
    return 1;
}

int main(void) {
    srand((unsigned)time(NULL));

    GameState gs;
    gs.player = NULL;        /* ЛР5: персонаж не создаётся автоматически */
    gs.day = START_DAY;
    gs.hour = START_HOUR;

    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    load_item_names(item_names);

    int choice = -1;
    do {
        print_menu();
        if (scanf("%d", &choice) != 1) { clear_input(); choice = -1; continue; }
        clear_input();

        switch ((enum MenuItem)choice) {
            case MENU_EXIT:
                printf("Выход.\n");
                break;

            case MENU_CREATE_PLAYER:
                /* Если персонаж уже есть — переспрашиваем и освобождаем старую память */
                if (gs.player != NULL) {
                    int confirm = 0;
                    if (!read_int("Персонаж уже есть. Удалить? (1-да,0-нет): ", 0, 1, &confirm)) break;
                    if (!confirm) { printf("Отмена.\n"); break; }
                    player_free(gs.player);
                    gs.player = NULL;
                }
                gs.player = player_create();
                break;

            case MENU_CARD:
                if (!require_player(gs.player)) break;
                player_print_card(gs.player, gs.day, gs.hour, item_names);
                break;

            case MENU_CLOCK:
                show_clock(gs.day, gs.hour);
                break;

            case MENU_WAIT:
                {
                    /* ЛР5: ждать можно не дальше ближайших 02:00 */
                    if (!require_player(gs.player)) break;
                    int hours = 0;
                    if (!read_int("Сколько часов ждать? (>=1): ", 1, 100000, &hours)) break;
                    int new_total = gs.day * 24 + gs.hour + hours;
                    int night_total = gs.day * 24 + NIGHT_HOUR;
                    if (gs.hour >= NIGHT_HOUR) night_total += 24;
                    if (new_total >= night_total) {
                        printf("[!] Нельзя ждать через 02:00 — надо спать.\n");
                        break;
                    }
                    pass_time(&gs.day, &gs.hour, hours);
                    printf("Новое время: День %d, %02d:00\n", gs.day, gs.hour);
                }
                break;

            case MENU_REST:
                if (!require_player(gs.player)) break;
                player_rest(gs.player, &gs.day, &gs.hour);
                break;

            case MENU_PUT_ITEM:
                if (!require_player(gs.player)) break;
                player_put_item(gs.player, item_names);
                break;

            case MENU_DROP_ITEM:
                if (!require_player(gs.player)) break;
                player_drop_item(gs.player, item_names);
                break;

            case MENU_SEARCH_HEAVY:
                if (!require_player(gs.player)) break;
                player_search_heavy(gs.player, item_names);
                break;

            case MENU_FIND_BY_NAME:
                if (!require_player(gs.player)) break;
                player_find_by_name(gs.player, item_names);
                break;

            case MENU_DIARY:
                if (!require_player(gs.player)) break;
                write_diary(gs.player->name, gs.day, gs.hour,
                            gs.player->inventory, item_names);
                break;

            case MENU_LOGS:
                process_logs();
                break;

            case MENU_ADVENTURE:
                /* Заглушка: реализация в коммите 3 */
                if (!require_player(gs.player)) break;
                printf("[!] Приключение появится в коммите 3.\n");
                break;

            default:
                printf("Неверный пункт.\n");
                break;
        }
    } while (choice != MENU_EXIT);

    /* Освобождение памяти при выходе (требование ЛР5) */
    if (gs.player) player_free(gs.player);
    return 0;
}