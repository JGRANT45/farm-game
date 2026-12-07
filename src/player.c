#include "player.h"

=======
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Создание персонажа.
 * Выделяем память динамически (требование ЛР5), заполняем поля. */
struct Player *player_create(void) {
    struct Player *p = (struct Player *)malloc(sizeof(struct Player));
    if (!p) { printf("[!] Нет памяти под персонажа.\n"); return NULL; }

    /* Спрашиваем имя (защита от дурака: если не ввели — «Безымянный») */
    printf("Введите имя фермера: ");
    if (scanf("%31s", p->name) != 1) strcpy(p->name, "Безымянный");
    clear_input();

    /* Стартовые характеристики */
    p->max_hp = 100;     p->hp = 100;
    p->max_stamina = 50; p->stamina = 50;
    p->gold = 100;
    p->x = 0; p->y = 0;
    p->profession = PROF_FARMER;
    p->maps_drawn = 0;   /* вариант 6: карт ещё нет */

    /* Демонстрационный инвентарь (как в ЛР2-3) */
    int demo[INVENTORY_SIZE] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 };
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = demo[i];

    printf("Персонаж '%s' создан. Адрес структуры: %p\n", p->name, (void *)p);
    return p;
}

/* Освобождение памяти персонажа.
 * Печатаем адрес — требование ЛР5: «Память структуры по адресу %p освобождена». */
void player_free(struct Player *p) {
    if (!p) return;

Player *player_create(void) {
    Player *p = (Player *)malloc(sizeof(Player));
    if (p == NULL) { printf("[!] Нет памяти под игрока.\n"); return NULL; }
    printf("Введите имя фермера: ");
    if (scanf("%31s", p->name) != 1) strcpy(p->name, "Безымянный");
    clear_input();
    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = SLOT_EMPTY;
    return p;
}

void player_destroy(Player *p) {
    if (p == NULL) return;

    printf("Память структуры по адресу %p освобождена\n", (void *)p);
    free(p);
}


/* Карточка персонажа */
void player_print_card(const struct Player *p,
                       int day, int hour,
                       const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Персонаж ещё не создан.\n"); return; }
    printf("\n===== Карточка: %s =====\n", p->name);
    printf("HP: %d/%d | Стамина: %d/%d | Золото: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    printf("Время: День %d, %02d:00\n", day, hour);
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("  Слот %d: [%d] %s\n", i, p->inventory[i], item_names[p->inventory[i]]);
    }
    printf("=========================\n");
}

/* Положить предмет в слот */
void player_put_item(struct Player *p,
                     const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Сначала создайте персонажа.\n"); return; }
    int slot = 0, id = 0;
    if (!read_int("Введите индекс слота (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) return;
    if (!read_int("Введите ID предмета (0-9): ", 0, MAX_ITEMS - 1, &id)) return;
    p->inventory[slot] = id;
    printf("Предмет [%d] (%s) положен в слот %d.\n", id, item_names[id], slot);
}

/* Выбросить предмет из слота */
void player_drop_item(struct Player *p,
                      const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Сначала создайте персонажа.\n"); return; }
    int slot = 0;
    if (!read_int("Введите индекс слота (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) return;
    if (p->inventory[slot] == SLOT_EMPTY) { printf("Слот %d уже пуст.\n", slot); return; }
    printf("Из слота %d выброшен [%d] (%s).\n",
           slot, p->inventory[slot], item_names[p->inventory[slot]]);
    p->inventory[slot] = SLOT_EMPTY;
}

/* Поиск тяжестей (вариант ЛР2): слоты с ID > a */
void player_search_heavy(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Сначала создайте персонажа.\n"); return; }
    int a = 0;
    if (!read_int("Введите ID предмета a (0-9): ", 0, MAX_ITEMS - 1, &a)) return;
    printf("Слоты с предметами, чей ID строго больше %d:\n", a);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] > a) {
            printf("  Слот %d: [%d] (%s)\n", i, p->inventory[i], item_names[p->inventory[i]]);

void player_print(const Player *p) {
    if (p == NULL) { printf("Персонаж не создан.\n"); return; }
    printf("\n=== Карточка: %s ===\n", p->name);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, p->inventory[i], get_item_name(p->inventory[i]));
    }
}

void player_put_item(Player *p) {
    if (p == NULL) { printf("Сначала создайте персонажа.\n"); return; }
    int slot = 0, id = 0;
    if (!read_int("Введите индекс слота (0-9): ", MIN_SLOT, MAX_SLOT, &slot)) return;
    if (!read_int("Введите ID предмета (0-9): ", MIN_ITEM_ID, MAX_ITEM_ID, &id)) return;
    p->inventory[slot] = id;
    printf("Предмет [%d] (%s) положен в слот %d.\n", id, get_item_name(id), slot);
}

void player_drop_item(Player *p) {
    if (p == NULL) { printf("Сначала создайте персонажа.\n"); return; }
    int slot = 0;
    if (!read_int("Введите индекс слота (0-9): ", MIN_SLOT, MAX_SLOT, &slot)) return;
    if (p->inventory[slot] == SLOT_EMPTY) {
        printf("Слот %d уже пуст.\n", slot);
        return;
    }
    printf("Из слота %d выброшен [%d] (%s).\n",
           slot, p->inventory[slot], get_item_name(p->inventory[slot]));
    p->inventory[slot] = SLOT_EMPTY;
}

void player_search_heavy(const Player *p) {
    if (p == NULL) { printf("Сначала создайте персонажа.\n"); return; }
    int a = 0;
    if (!read_int("Введите ID предмета a (0-9): ", MIN_ITEM_ID, MAX_ITEM_ID, &a)) return;
    printf("Слоты с ID строго больше %d:\n", a);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] > a) {
            printf("  Слот %d: [%d] (%s)\n", i, p->inventory[i], get_item_name(p->inventory[i]));

            found = 1;
        }
    }
    if (!found) printf("  Таких предметов нет.\n");
}


/* Поиск по названию */
void player_find_by_name(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!p) { printf("[!] Сначала создайте персонажа.\n"); return; }
    char name[MAX_NAME_LEN];
    if (!read_word("Введите название предмета: ", name, sizeof(name))) return;
    int target_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(item_names[i], name) == 0) { target_id = i; break; }
    }
    if (target_id == -1) { printf("Название '%s' не найдено.\n", name); return; }

void player_find_by_name(const Player *p) {
    if (p == NULL) { printf("Сначала создайте персонажа.\n"); return; }
    char name[MAX_NAME_LEN];
    printf("Введите название предмета: ");
    if (scanf("%31s", name) != 1) { clear_input(); return; }
    clear_input();

    int target_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(get_item_name(i), name) == 0) { target_id = i; break; }
    }
    if (target_id == -1) { printf("Название '%s' не найдено.\n", name); return; }


    printf("Предмет '%s' (ID %d). Слоты: ", name, target_id);
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == target_id) { printf("%d ", i); found = 1; }
    }

    if (!found) printf("(нет)");
    printf("\n");
}

/* Отдых: время = утро следующего дня, HP и стамина = max */
void player_rest(struct Player *p, int *day, int *hour) {
    if (!p) return;
    (*day)++;
    *hour = WAKE_HOUR;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Вы отдохнули. День %d, %02d:00. HP и стамина восстановлены.\n", *day, *hour);
}

/* Допуск к приключению (ЛР5, п.4) */
int player_can_adventure(const struct Player *p, int hour) {
    if (!p) { printf("[!] Персонаж не создан.\n"); return 0; }
    if (p->stamina <= 0) { printf("[!] Нет выносливости — надо отдохнуть.\n"); return 0; }
    if (hour == NIGHT_HOUR) { printf("[!] 02:00 ночи — пора спать.\n"); return 0; }
    return 1;
}

/* HUD: строка состояния над картой (ЛР5, п.4) */
void player_print_hud(const struct Player *p, int floor_num, int hour) {
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina,
           p->gold, floor_num, hour);

    if (!found) printf("(в рюкзаке нет)");
    printf("\n");
}

void player_write_diary(const Player *p, int day, int hour) {
    if (p == NULL) { printf("Сначала создайте персонажа.\n"); return; }
    FILE *f = fopen(FILE_DIARY, "a");
    if (f == NULL) { printf("[!] Не удалось открыть %s\n", FILE_DIARY); return; }

    fprintf(f, "=== Дневник: %s ===\n", p->name);
    fprintf(f, "Время: День %d, %02d:00\n", day, hour);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] != SLOT_EMPTY)
            fprintf(f, "  Слот %d: %s\n", i, get_item_name(p->inventory[i]));
    }
    fprintf(f, "====================\n\n");
    fclose(f);
    printf("Сохранено в %s\n", FILE_DIARY);

}