#include "ecology.h"

void ecology_init(EcologyState *es, int total_resources, int gentle_bonus) {
    es->total_resources = total_resources;
    es->cut_resources = 0;
    es->anger = 0;
    es->ents_spawned = 0;
    es->gentle_floor = gentle_bonus;
}

int ecology_on_cut(EcologyState *es) {
    es->cut_resources++;
    es->anger += 10;   /* каждое дерево/зверь +10 гнева */
    /* Если зачищено >50% ресурсов — природа восстаёт */
    if (es->total_resources > 0 &&
        es->cut_resources * 100 / es->total_resources > 50) {
        return 1;   /* пора спавнить энтов */
    }
    return 0;
}

int ecology_is_gentle(const EcologyState *es) {
    if (es->total_resources == 0) return 0;
    return (es->cut_resources * 100 / es->total_resources) < 10;
}

int ecology_cleared_percent(const EcologyState *es) {
    if (es->total_resources == 0) return 0;
    return es->cut_resources * 100 / es->total_resources;
}