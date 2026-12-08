#include "biome.h"
#include "utils.h"

/* Таблица биомов (вариант 6) */
static const BiomeParams g_biomes[BIOME_COUNT] = {
    { "Редколесье",         15, 25, 1, 1 },
    { "Топь",               25, 35, 1, 2 },
    { "Каменные руины",     25, 35, 2, 1 },
    { "Кристальная пещера", 20, 30, 3, 1 }
};

const BiomeParams *biome_get_params(enum Biome b) {
    if (b < 0 || b >= BIOME_COUNT) return &g_biomes[BIOME_LIGHT_FOREST];
    return &g_biomes[b];
}

enum Biome biome_random(void) {
    return (enum Biome)rnd(0, BIOME_COUNT - 1);
}