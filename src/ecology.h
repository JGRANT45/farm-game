#ifndef ECOLOGY_H
#define ECOLOGY_H

/* ============================================================
 * МОДУЛЬ ECOLOGY (ЛР5, вариант «Экологический баланс»)
 * Считает «Гнев Природы» на этаже, спавнит энтов и целебные кусты.
 * ============================================================ */

/* Тип клетки-живности (враги) */
enum Creature {
    CREATURE_NONE = 0,
    CREATURE_TREE,     /* обычное дерево (T) */
    CREATURE_ENT       /* ожившее дерево — энт (E) */
};

/* Параметры этажа для экологического баланса */
typedef struct {
    int total_resources;   /* сколько всего деревьев/зверей на этаже */
    int cut_resources;     /* сколько уже срублено/убито */
    int anger;             /* счётчик «Гнева Природы» */
    int ents_spawned;      /* сколько энтов уже заспавнено */
    int gentle_floor;      /* 1, если прошлый этаж пройден бережно (<10%) */
} EcologyState;

/* Инициализация состояния экологии для этажа */
void ecology_init(EcologyState *es, int total_resources, int gentle_bonus);

/* Срубить ресурс: увеличивает гнев. Возвращает 1, если пора звать энтов. */
int ecology_on_cut(EcologyState *es);

/* Проверка: прошёл ли этаж бережно (<10% ресурсов) */
int ecology_is_gentle(const EcologyState *es);

/* Процент зачищенных ресурсов (0..100) */
int ecology_cleared_percent(const EcologyState *es);

#endif