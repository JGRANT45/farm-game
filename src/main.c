#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "ecology.h"

typedef struct {
    struct Player *player;
    int day;
    int hour;
} GameState;

enum MenuItem {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER, MENU_CARD, MENU_CLOCK, MENU_WAIT, MENU_REST,
    MENU_PUT_ITEM, MENU_DROP_ITEM, MENU_SEARCH_HEAVY, MENU_FIND_BY_NAME,
    MENU_DIARY, MENU_LOGS, MENU_ADVENTURE
};

static void print_menu(void) {
    printf("\n===== Весёлый фермер — Лес-кольцо + Экология (ЛР5) =====\n");
    printf("[1] Создать / пересоздать персонажа\n");
    printf("[2] Карточка персонажа\n");
    printf("[3] Часы\n");
    printf("[4] Ждать\n");
    printf("[5] Отдых\n");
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

static int require_player(struct Player *p) {
    if (p == NULL) {
        printf("[!] Сначала создайте персонажа (пункт 1).\n");
        return 0;
    }
    return 1;
}

static void adventure(GameState *gs, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!player_can_adventure(gs->player, gs->hour)) return;

    int floor_num = 1;
    int gentle_bonus = 0;
    struct Map *m = map_create(floor_num, gentle_bonus);
    if (!m) return;

    printf("\n=== Приключение! Этаж %d ===\n", floor_num);
    printf("Лес-кольцо: край телепортирует, после %d переходов откроется портал P.\n",
           JUMPS_NEEDED);
    printf("Экология: <10%% ресурсов — больше кустов; >50%% — энты.\n");
    printf("Q — домой (только стоя на лагере ^).\n");

    int running = 1;
    while (running) {
        player_print_hud(gs->player, floor_num, gs->hour, m->eco.anger);
        map_render(m);

        printf("Ход (W/A/S/D/Q): ");
        char c;
        if (scanf(" %c", &c) != 1) { clear_input(); continue; }
        clear_input();

        int dx = 0, dy = 0;
        if      (c == 'w' || c == 'W') dy = -1;
        else if (c == 's' || c == 'S') dy =  1;
        else if (c == 'a' || c == 'A') dx = -1;
        else if (c == 'd' || c == 'D') dx =  1;
        else if (c == 'q' || c == 'Q') {
            /* ЛР4: выход только из лагеря */
            if (m->camp_x == m->hero_x && m->camp_y == m->hero_y) {
                printf("Штатное возвращение домой. Золото сохранено.\n");
                running = 0;
            } else {
                printf("Выход только из лагеря ^.\n");
            }
            continue;
        } else {
            printf("Только W/A/S/D/Q.\n");
            continue;
        }

        int r = map_step(m, dx, dy);
        if (r == -1) { printf("Стена.\n"); continue; }

        gs->player->stamina -= 1;

        if (r == 1) {
            gs->player->gold += 5;
            printf("+5 золота за ресурс.\n");
        } else if (r == 2) {
            gs->player->hp += 10;
            if (gs->player->hp > gs->player->max_hp)
                gs->player->hp = gs->player->max_hp;
            printf(">>> Куст: +10 HP.\n");
        } else if (r == 3) {
            gs->player->hp -= 10;
            gs->player->stamina -= 2;
            printf(">>> Энт атакует! -10 HP, -2 стамины.\n");
        } else if (r == 4) {
            /* ЛР4: встали на портал — переход на новый этаж */
            printf("\n>>> Портал! Переход на новый этаж...\n");
            int was_gentle = ecology_is_gentle(&m->eco);
            if (was_gentle) gs->player->gentle_streak++;
            else gs->player->gentle_streak = 0;
            int reward = 20 * floor_num;
            gs->player->gold += reward;
            printf("Этаж %d пройден! +%d золота. Бережно: %s\n",
                   floor_num, reward, was_gentle ? "ДА" : "нет");

            map_free(m);
            floor_num++;
            gentle_bonus = was_gentle ? 1 : 0;
            m = map_create(floor_num, gentle_bonus);
            if (!m) return;
            printf("=== Новый этаж %d ===\n", floor_num);
        } else if (r == 5) {
            /* ЛР4: встали на лагерь — запоминаем координаты героя как лагерь */
            m->camp_x = m->hero_x;
            m->camp_y = m->hero_y;
            printf(">>> Вы в лагере ^. Можно нажать Q, чтобы вернуться домой.\n");
        }

        /* ЛР4: после JUMPS_NEEDED переходов через край появляется портал P */
        if (m->jumps >= JUMPS_NEEDED && !m->portal_active) {
            if (map_put_random(m, T_PORTAL)) {
                m->portal_active = 1;
                printf("\n>>> Открылся портал P! Найдите его на карте.\n");
            }
        }

        /* Экстренная эвакуация (ЛР5) */
        if (gs->player->stamina <= 0 || gs->player->hp <= 0 ||
            gs->hour == NIGHT_HOUR) {
            printf("\n[!] Экстренная эвакуация!\n");
            int lost = gs->player->gold / 2;
            gs->player->gold -= lost;
            printf("Спасатели забрали %d золота. Осталось: %d\n", lost, gs->player->gold);
            gs->player->stamina = 0;
            running = 0;
        }
    }

    map_free(m);
}

int main(void) {
    srand((unsigned)time(NULL));
    GameState gs = { NULL, START_DAY, START_HOUR };
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    load_item_names(item_names);

    int choice = -1;
    do {
        print_menu();
        if (scanf("%d", &choice) != 1) { clear_input(); choice = -1; continue; }
        clear_input();

        switch ((enum MenuItem)choice) {
            case MENU_EXIT: printf("Выход.\n"); break;
            case MENU_CREATE_PLAYER:
                if (gs.player != NULL) {
                    int confirm = 0;
                    if (!read_int("Удалить старого? (1-да,0-нет): ", 0, 1, &confirm)) break;
                    if (!confirm) break;
                    player_free(gs.player);
                    gs.player = NULL;
                }
                gs.player = player_create();
                break;
            case MENU_CARD:
                if (!require_player(gs.player)) break;
                player_print_card(gs.player, gs.day, gs.hour, item_names);
                break;
            case MENU_CLOCK: show_clock(gs.day, gs.hour); break;
            case MENU_WAIT: {
                if (!require_player(gs.player)) break;
                int hours = 0;
                if (!read_int("Часов (>=1): ", 1, 100000, &hours)) break;
                int new_total = gs.day * 24 + gs.hour + hours;
                int night_total = gs.day * 24 + NIGHT_HOUR;
                if (gs.hour >= NIGHT_HOUR) night_total += 24;
                if (new_total >= night_total) { printf("[!] Нельзя через 02:00.\n"); break; }
                pass_time(&gs.day, &gs.hour, hours);
                printf("Время: День %d, %02d:00\n", gs.day, gs.hour);
                break;
            }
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
                write_diary(gs.player->name, gs.day, gs.hour, gs.player->inventory, item_names);
                break;
            case MENU_LOGS: process_logs(); break;
            case MENU_ADVENTURE:
                if (!require_player(gs.player)) break;
                adventure(&gs, item_names);
                break;
            default: printf("Неверный пункт.\n"); break;
        }
    } while (choice != MENU_EXIT);

    if (gs.player) player_free(gs.player);
    return 0;
}