#ifndef BIOME_H
#define BIOME_H

/* Вариант 6: типы биомов */
enum Biome {
    BIOME_LIGHT_FOREST = 0,  /* Редколесье */
    BIOME_SWAMP,             /* Топь */
    BIOME_STONE_RUINS,       /* Каменные руины */
    BIOME_CRYSTAL_CAVE,      /* Кристальная пещера */
    BIOME_COUNT
};

/* Параметры биома */
typedef struct {
    const char *name;
    int   obstacle_pct_min;
    int   obstacle_pct_max;
    int   gold_multiplier;      /* множитель золота (Кристальная = 3) */
    int   stamina_per_step;     /* стоимость шага (Топь = 2) */
} BiomeParams;

const BiomeParams *biome_get_params(enum Biome b);
enum Biome biome_random(void);

#endif // BIOME_H