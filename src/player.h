#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

/* Профессии (enum) */
enum Profession {
    PROF_FARMER = 0,
    PROF_LUMBERJACK,
    PROF_MINER,
    PROF_SCOUT
};

/* Структура игрока (ЛР5, п.1) */
struct Player {
    char name[MAX_NAME_LEN];
    int  hp;
    int  max_hp;
    int  stamina;
    int  max_stamina;
    int  gold;
    int  x, y;
    int  inventory[INVENTORY_SIZE];
    enum Profession profession;
    int  maps_drawn;   /* вариант 6: количество зарисованных карт */
};

struct Player *player_create(void);
void player_free(struct Player *p);
void player_print_card(const struct Player *p, int day, int hour,
                       const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void player_put_item(struct Player *p,
                     const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void player_drop_item(struct Player *p,
                      const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void player_search_heavy(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void player_find_by_name(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void player_rest(struct Player *p, int *day, int *hour);
int  player_can_adventure(const struct Player *p, int hour);
void player_print_hud(const struct Player *p, int floor_num, int hour);

#endif // PLAYER_H