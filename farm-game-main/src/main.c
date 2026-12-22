#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "ecology.h"
#include "save.h"
#include "stats.h"

typedef struct {
    struct Player *player;
    int day;
    int hour;
} GameState;

enum MenuItem {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER, MENU_CARD, MENU_CLOCK, MENU_WAIT, MENU_REST,
    MENU_PUT_ITEM, MENU_DROP_ITEM, MENU_SEARCH_HEAVY, MENU_FIND_BY_NAME,
    MENU_DIARY, MENU_LOGS, MENU_ADVENTURE,
    MENU_SAVE, MENU_LOAD, MENU_STATS
};

static void print_menu(void) {
    printf("\n===== Весёлый фермер — ЛР7 (слоты сохранений) =====\n");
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
    printf("[S] Сохранить персонажа\n");
    printf("[L] Загрузить персонажа\n");
    printf("[P] Показать статистику\n");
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

static void adventure(GameState *gs,
                      const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!player_can_adventure(gs->player, gs->hour)) return;

    int floor_num = 1;
    int gentle_bonus = 0;
    struct Map *m = map_create(floor_num, gentle_bonus);
    if (!m) return;

    time_t floor_start = time(NULL);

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
        gs->player->stats.total_steps++;

        if (r == 1) {
            gs->player->gold += 5;
            gs->player->stats.resources_gathered++;
            printf("+5 золота за ресурс.\n");
        } else if (r == 2) {
            gs->player->hp += 10;
            if (gs->player->hp > gs->player->max_hp)
                gs->player->hp = gs->player->max_hp;
            gs->player->stats.bushes_eaten++;
            printf(">>> Куст: +10 HP.\n");
        } else if (r == 3) {
            int dmg = 10;
            gs->player->hp -= dmg;
            gs->player->stamina -= 2;
            if (dmg > gs->player->stats.max_damage_taken)
                gs->player->stats.max_damage_taken = dmg;
            gs->player->stats.monsters_defeated++;
            if (15 > gs->player->stats.max_damage_dealt)
                gs->player->stats.max_damage_dealt = 15;
            printf(">>> Энт атакует! -10 HP, -2 стамины.\n");
        } else if (r == 4) {
            time_t now = time(NULL);
            int sec = (int)difftime(now, floor_start);
            printf("\n>>> Этаж %d пройден за %d сек.\n", floor_num, sec);
            if (gs->player->stats.min_floor_seconds == -1 ||
                sec < gs->player->stats.min_floor_seconds)
                gs->player->stats.min_floor_seconds = sec;

            int was_gentle = ecology_is_gentle(&m->eco);
            if (was_gentle) gs->player->gentle_streak++;
            else gs->player->gentle_streak = 0;

            int reward = 20 * floor_num;
            gs->player->gold += reward;
            printf("Этаж %d пройден! +%d золота. Бережно: %s\n",
                   floor_num, reward, was_gentle ? "ДА" : "нет");

            map_free(m);
            floor_num++;
            if (floor_num > gs->player->stats.max_floor)
                gs->player->stats.max_floor = floor_num;
            gentle_bonus = was_gentle ? 1 : 0;
            m = map_create(floor_num, gentle_bonus);
            if (!m) return;
            floor_start = time(NULL);
            printf("=== Новый этаж %d ===\n", floor_num);
        } else if (r == 5) {
            m->camp_x = m->hero_x;
            m->camp_y = m->hero_y;
            printf(">>> Вы в лагере ^. Можно нажать Q, чтобы вернуться домой.\n");
        }

        if (m->jumps >= JUMPS_NEEDED && !m->portal_active) {
            if (map_put_random(m, T_PORTAL)) {
                m->portal_active = 1;
                printf("\n>>> Открылся портал P! Найдите его на карте.\n");
            }
        }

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

    if (floor_num > gs->player->stats.max_floor)
        gs->player->stats.max_floor = floor_num;
    map_free(m);
}

static int choose_slot(void) {
    int s = 0;
    if (!read_int("Номер слота (1-3): ", 1, SAVE_SLOTS, &s)) return -1;
    return s;
}

static int do_load_slot(GameState *gs, int slot) {
    struct Player *np = NULL;
    Stats nst;
    int nday = START_DAY, nhour = START_HOUR;

    if (!load_player_from_slot(slot, &np, &nst, &nday, &nhour)) return 0;

    if (gs->player != NULL) {
        printf("[i] Освобождаем текущего персонажа перед загрузкой...\n");
        player_free(gs->player);
    }
    gs->player = np;
    gs->player->stats = nst;
    gs->day = nday;
    gs->hour = nhour;
    printf("[OK] Слот %d загружен. День %d, %02d:00.\n", slot, nday, nhour);
    return 1;
}

int main(int argc, char *argv[]) {
    srand((unsigned)time(NULL));

    GameState gs = { NULL, START_DAY, START_HOUR };
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    load_item_names(item_names);

    if (argc > 1) {
        if (strcmp(argv[1], "--slot") == 0 && argc > 2) {
            int s = atoi(argv[2]);
            if (s >= 1 && s <= SAVE_SLOTS) {
                printf("[i] Быстрая загрузка слота %d через argv...\n", s);
                do_load_slot(&gs, s);
            } else {
                printf("[!] Неверный номер слота: %s\n", argv[2]);
            }
        } else if (strstr(argv[1], "slot") != NULL) {
            int s = 0;
            const char *p = strstr(argv[1], "slot");
            if (p && sscanf(p, "slot%d", &s) == 1 && s >= 1 && s <= SAVE_SLOTS) {
                printf("[i] Быстрая загрузка слота %d через argv...\n", s);
                do_load_slot(&gs, s);
            } else {
                printf("[!] Не удалось распознать слот из '%s'\n", argv[1]);
            }
        } else {
            printf("[!] Неизвестный аргумент: %s\n", argv[1]);
            printf("Использование: %s [slot1.sav | slot2.sav | slot3.sav]\n", argv[0]);
        }
    }

    int choice = -1;
    do {
        print_menu();
        char buf[32];
        if (scanf("%31s", buf) != 1) { clear_input(); continue; }
        clear_input();

        if (strcmp(buf, "S") == 0 || strcmp(buf, "s") == 0) choice = MENU_SAVE;
        else if (strcmp(buf, "L") == 0 || strcmp(buf, "l") == 0) choice = MENU_LOAD;
        else if (strcmp(buf, "P") == 0 || strcmp(buf, "p") == 0) choice = MENU_STATS;
        else choice = atoi(buf);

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
                write_diary(gs.player->name, gs.day, gs.hour,
                            gs.player->inventory, item_names);
                break;
            case MENU_LOGS: process_logs(); break;
            case MENU_ADVENTURE:
                if (!require_player(gs.player)) break;
                adventure(&gs, item_names);
                break;
            case MENU_SAVE: {
                if (!require_player(gs.player)) break;
                SlotInfo sinfo[SAVE_SLOTS];
                save_scan_slots(sinfo);
                save_print_slots(sinfo);
                int s = choose_slot();
                if (s < 0) break;
                save_player_to_slot(s, gs.player, &gs.player->stats, gs.day, gs.hour);
                break;
            }
            case MENU_LOAD: {
                SlotInfo sinfo[SAVE_SLOTS];
                save_scan_slots(sinfo);
                save_print_slots(sinfo);
                int s = choose_slot();
                if (s < 0) break;
                do_load_slot(&gs, s);
                break;
            }
            case MENU_STATS: {
                if (!require_player(gs.player)) break;
                Stats *st = &gs.player->stats;
                printf("\n===== СТАТИСТИКА: %s =====\n", gs.player->name);
                printf("Всего шагов в походах:      %d\n", st->total_steps);
                printf("Добыто ресурсов:            %d\n", st->resources_gathered);
                printf("Собрано аптечек (+):        %d\n", st->bushes_eaten);
                printf("Побеждено противников:      %d\n", st->monsters_defeated);
                printf("Максимальный этаж:          %d\n", st->max_floor);
                printf("Макс. нанесённый урон:      %d\n", st->max_damage_dealt);
                printf("Макс. полученный урон:      %d\n", st->max_damage_taken);
                printf("Рекорд скорости этажа:      %d сек\n", st->min_floor_seconds);
                printf("Суммарное время в игре:     %ld сек (%ld мин)\n",
                       st->total_play_seconds, st->total_play_seconds / 60);
                printf("===============================\n");
                break;
            }
            default: printf("Неверный пункт.\n"); break;
        }
    } while (choice != MENU_EXIT);

    if (gs.player) player_free(gs.player);
    return 0;
}