#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Player *player_create(void) {
    struct Player *p = (struct Player *)malloc(sizeof(struct Player));
    if (!p) { printf("[!] Нет памяти.\n"); return NULL; }

    printf("Введите имя фермера: ");
    if (scanf("%31s", p->name) != 1) strcpy(p->name, "Безымянный");
    clear_input();

    p->max_hp = 100;     p->hp = 100;
    p->max_stamina = 50; p->stamina = 50;
    p->gold = 100;
    p->x = 0; p->y = 0;
    p->profession = PROF_FARMER;
    p->gentle_streak = 0;

    int demo[INVENTORY_SIZE] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 };
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = demo[i];

    stats_init(&p->stats);
    printf("Персонаж '%s' создан. Адрес: %p\n", p->name, (void *)p);
    return p;
}

void player_free(struct Player *p) {
    if (!p) return;
    printf("\n===== ИТОГОВАЯ СТАТИСТИКА: %s =====\n", p->name);
    printf("Шагов: %d | Ресурсов: %d | Кустов: %d | Монстров: %d\n",
           p->stats.total_steps, p->stats.resources_gathered,
           p->stats.bushes_eaten, p->stats.monsters_defeated);
    printf("Макс. этаж: %d | Урон нанесён: %d | Урон получен: %d\n",
           p->stats.max_floor, p->stats.max_damage_dealt,
           p->stats.max_damage_taken);
    printf("Рекорд этажа: %d сек | Всего в игре: %ld сек\n",
           p->stats.min_floor_seconds, p->stats.total_play_seconds);
    printf("=====================================\n");
    printf("Память структуры по адресу %p освобождена\n", (void *)p);
    free(p);
}

void player_print_card(const struct Player *p, int day, int hour,
                       const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Персонаж не создан.\n"); return; }
    printf("\n===== Карточка: %s =====\n", p->name);
    printf("HP: %d/%d | Стамина: %d/%d | Золото: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    printf("Время: День %d, %02d:00 | Бережных этажей подряд: %d\n",
           day, hour, p->gentle_streak);
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
        printf("  Слот %d: [%d] %s\n", i, p->inventory[i], item_names[p->inventory[i]]);
    printf("=========================\n");
}

void player_put_item(struct Player *p, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) return;
    int slot = 0, id = 0;
    if (!read_int("Введите слот (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) return;
    if (!read_int("Введите ID (0-9): ", 0, MAX_ITEMS - 1, &id)) return;
    p->inventory[slot] = id;
    printf("Предмет [%d] (%s) положен в слот %d.\n", id, item_names[id], slot);
}

void player_drop_item(struct Player *p, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) return;
    int slot = 0;
    if (!read_int("Введите слот (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) return;
    if (p->inventory[slot] == SLOT_EMPTY) { printf("Слот пуст.\n"); return; }
    printf("Выброшен [%d] (%s).\n", p->inventory[slot], item_names[p->inventory[slot]]);
    p->inventory[slot] = SLOT_EMPTY;
}

void player_search_heavy(const struct Player *p, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) return;
    int a = 0;
    if (!read_int("Введите ID (0-9): ", 0, MAX_ITEMS - 1, &a)) return;
    int found = 0;
    printf("Слоты с ID > %d:\n", a);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] > a) {
            printf("  Слот %d: [%d] (%s)\n", i, p->inventory[i], item_names[p->inventory[i]]);
            found = 1;
        }
    }
    if (!found) printf("  Нет таких.\n");
}

void player_find_by_name(const struct Player *p, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) return;
    char name[MAX_NAME_LEN];
    if (!read_word("Название: ", name, sizeof(name))) return;
    int target_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++)
        if (strcmp(item_names[i], name) == 0) { target_id = i; break; }
    if (target_id == -1) { printf("Не найдено.\n"); return; }
    printf("ID %d. Слоты: ", target_id);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++)
        if (p->inventory[i] == target_id) { printf("%d ", i); found = 1; }
    if (!found) printf("(нет)");
    printf("\n");
}

void player_rest(struct Player *p, int *day, int *hour) {
    if (!p) return;
    (*day)++; *hour = WAKE_HOUR;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Отдых. День %d, %02d:00. HP и стамина восстановлены.\n", *day, *hour);
}

int player_can_adventure(const struct Player *p, int hour) {
    if (!p) { printf("[!] Персонаж не создан.\n"); return 0; }
    if (p->stamina <= 0) { printf("[!] Нет стамины.\n"); return 0; }
    if (hour == NIGHT_HOUR) { printf("[!] 02:00 — пора спать.\n"); return 0; }
    return 1;
}

void player_print_hud(const struct Player *p, int floor_num, int hour, int anger) {
    printf("HP: %d/%d | Стамина: %d/%d | Золото: %d | Этаж: %d | Гнев: %d | Время: %02d:00\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina,
           p->gold, floor_num, anger, hour);
}