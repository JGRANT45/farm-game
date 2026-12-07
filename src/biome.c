#include "biome.h"
#include "utils.h"
#include <stdlib.h>

/* ============================================================
 * Таблица параметров биомов (вариант 6).
 * ВАЖНО:
 *  - Топь: шаг стоит 2 стамины (stamina_per_step = 2).
 *  - Кристальная пещера: x3 золото за этаж (gold_multiplier = 3).
 *  - Каменные руины: x2 золото.
 *  - Редколесье: обычный лес без бонусов.
 * ============================================================ */
static const BiomeParams g_biomes[BIOME_COUNT] = {
    { "Редколесье",         15, 25, 1, 1 },
    { "Топь",               25, 35, 1, 2 },
    { "Каменные руины",     25, 35, 2, 1 },
    { "Кристальная пещера", 20, 30, 3, 1 }
};

/* Вернуть параметры биома. Если b некорректный — возвращаем Редколесье. */
const BiomeParams *biome_get_params(enum Biome b) {
    if (b < 0 || b >= BIOME_COUNT) return &g_biomes[BIOME_LIGHT_FOREST];
    return &g_biomes[b];
}

/* Случайный биом */
enum Biome biome_random(void) {
    return (enum Biome)rnd(0, BIOME_COUNT - 1);
}