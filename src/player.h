#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"


/* ============================================================
 * МОДУЛЬ PLAYER (ЛР5)
 * Назначение: структура игрока, управление статами и инвентарём.
 * ============================================================ */

/* Профессия (демонстрация enum; вариант 6 её не требует, но пусть будет) */
enum Profession {
    PROF_FARMER = 0,
    PROF_LUMBERJACK,
    PROF_MINER,
    PROF_SCOUT
};

/* Структура игрока (требование ЛР5, п.1):
 * все данные о персонаже в одном месте. */
struct Player {
    char name[MAX_NAME_LEN];           /* имя */
    int  hp;                           /* текущее здоровье */
    int  max_hp;                       /* максимальное здоровье */
    int  stamina;                      /* текущая выносливость */
    int  max_stamina;                  /* максимальная выносливость */
    int  gold;                         /* золото */
    int  x, y;                         /* координаты на карте */
    int  inventory[INVENTORY_SIZE];    /* массив слотов */
    enum Profession profession;        /* профессия */
    int  maps_drawn;                   /* вариант 6: сколько карт зарисовано */
};

/* ---------- Прототипы ---------- */

/* Создать/пересоздать персонажа (выделяет память, спрашивает имя) */
struct Player *player_create(void);

/* Освободить память персонажа с отладочным сообщением (требование ЛР5) */
void player_free(struct Player *p);

/* Карточка персонажа */
void player_print_card(const struct Player *p,
                       int day, int hour,
                       const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Положить предмет в слот */
void player_put_item(struct Player *p,
                     const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Выбросить предмет */
void player_drop_item(struct Player *p,
                      const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Поиск тяжестей (вариант ЛР2) */
void player_search_heavy(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Поиск по названию */
void player_find_by_name(const struct Player *p,
                         const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Отдых: HP и стамина = max, время = утро следующего дня */
void player_rest(struct Player *p, int *day, int *hour);

/* Допуск к приключению (ЛР5, п.4):
 * нельзя, если персонаж не создан, стамина == 0 или время == 02:00. */
int player_can_adventure(const struct Player *p, int hour);

/* HUD в приключении (ЛР5, п.4) */
void player_print_hud(const struct Player *p, int floor_num, int hour);

#endif

typedef struct Player {
    char name[MAX_NAME_LEN];
    int  inventory[INVENTORY_SIZE];
} Player;

/* Жизненный цикл */
Player *player_create(void);
void    player_destroy(Player *p);
void    player_print(const Player *p);

/* Инвентарь */
void player_put_item(Player *p);
void player_drop_item(Player *p);
void player_search_heavy(const Player *p);
void player_find_by_name(const Player *p);

/* Дневник */
void player_write_diary(const Player *p, int day, int hour);

#endif /* PLAYER_H */

