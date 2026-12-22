#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>

/* Создаёт каталог data/, если его нет. Возвращает 1 при успехе. */
static int ensure_data_dir(void) {
    if (mkdir("data", 0755) == 0) return 1;      /* создали */
    if (errno == EEXIST) return 1;               /* уже есть — ок */
    return 0;                                    /* иная ошибка */
}

void save_slot_path(int slot, char *buf, int buf_size) {
    snprintf(buf, buf_size, SAVE_PATH_FMT, slot);
}

int save_player_to_slot(int slot, const struct Player *p,
                        const Stats *st, int day, int hour) {
    if (!p || !st || slot < 1 || slot > SAVE_SLOTS) return 0;

    if (!ensure_data_dir()) {
        printf("[!] Не удалось создать папку data/.\n");
        return 0;
    }

    char path[SAVE_PATH_LEN];
    save_slot_path(slot, path, sizeof(path));

    FILE *f = fopen(path, "w");
    if (!f) {
        printf("[!] Не удалось открыть %s для записи.\n", path);
        return 0;
    }
    

    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", lt);

    fprintf(f, "SAVE_V1\n");
    fprintf(f, "saved_at %s\n", stamp);
    fprintf(f, "epoch %ld\n", (long)now);
    fprintf(f, "day %d\n", day);
    fprintf(f, "hour %d\n", hour);
    fprintf(f, "name %s\n", p->name);
    fprintf(f, "hp %d %d\n", p->hp, p->max_hp);
    fprintf(f, "stamina %d %d\n", p->stamina, p->max_stamina);
    fprintf(f, "gold %d\n", p->gold);
    fprintf(f, "pos %d %d\n", p->x, p->y);
    fprintf(f, "profession %d\n", (int)p->profession);
    fprintf(f, "gentle_streak %d\n", p->gentle_streak);
    fprintf(f, "inventory");
    for (int i = 0; i < INVENTORY_SIZE; i++) fprintf(f, " %d", p->inventory[i]);
    fprintf(f, "\n");
    fprintf(f, "stats %d %d %d %d %d %d %d %d %ld\n",
            st->total_steps, st->resources_gathered, st->bushes_eaten,
            st->monsters_defeated, st->max_floor, st->max_damage_dealt,
            st->max_damage_taken, st->min_floor_seconds, st->total_play_seconds);
    fprintf(f, "END\n");
    fclose(f);
    printf("[OK] Персонаж '%s' сохранён в слот %d (%s)\n", p->name, slot, path);
    return 1;
}

int load_player_from_slot(int slot, struct Player **p_out,
                          Stats *st_out, int *day_out, int *hour_out) {
    if (slot < 1 || slot > SAVE_SLOTS) return 0;

    char path[SAVE_PATH_LEN];
    save_slot_path(slot, path, sizeof(path));

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("[!] Слот %d пуст (файл %s не найден).\n", slot, path);
        return 0;
    }

    char header[MAX_LINE_LEN];
    if (!fgets(header, sizeof(header), f) || strncmp(header, "SAVE_V1", 7) != 0) {
        printf("[!] Файл %s повреждён (неверный заголовок).\n", path);
        fclose(f);
        return 0;
    }

    struct Player *p = (struct Player *)calloc(1, sizeof(struct Player));
    if (!p) { fclose(f); return 0; }

    Stats st;
    stats_init(&st);
    int day = START_DAY, hour = START_HOUR;
    int got_name = 0, got_hp = 0, got_stam = 0, got_gold = 0,
        got_inv = 0, got_stats = 0, got_end = 0;
    int parse_ok = 1;
    char line[MAX_LINE_LEN];

    while (parse_ok && fgets(line, sizeof(line), f)) {
        char key[32];
        if (sscanf(line, "%31s", key) != 1) continue;

        if (strcmp(key, "saved_at") == 0 || strcmp(key, "epoch") == 0) {
            /* служебные поля — пропускаем */
        } else if (strcmp(key, "day") == 0) {
            if (sscanf(line, "day %d", &day) != 1) parse_ok = 0;
        } else if (strcmp(key, "hour") == 0) {
            if (sscanf(line, "hour %d", &hour) != 1) parse_ok = 0;
        } else if (strcmp(key, "name") == 0) {
            if (sscanf(line, "name %31s", p->name) != 1) parse_ok = 0;
            else got_name = 1;
        } else if (strcmp(key, "hp") == 0) {
            if (sscanf(line, "hp %d %d", &p->hp, &p->max_hp) != 2) parse_ok = 0;
            else got_hp = 1;
        } else if (strcmp(key, "stamina") == 0) {
            if (sscanf(line, "stamina %d %d", &p->stamina, &p->max_stamina) != 2) parse_ok = 0;
            else got_stam = 1;
        } else if (strcmp(key, "gold") == 0) {
            if (sscanf(line, "gold %d", &p->gold) != 1) parse_ok = 0;
            else got_gold = 1;
        } else if (strcmp(key, "pos") == 0) {
            if (sscanf(line, "pos %d %d", &p->x, &p->y) != 2) parse_ok = 0;
        } else if (strcmp(key, "profession") == 0) {
            int prof = 0;
            if (sscanf(line, "profession %d", &prof) != 1) parse_ok = 0;
            else p->profession = (enum Profession)prof;
        } else if (strcmp(key, "gentle_streak") == 0) {
            if (sscanf(line, "gentle_streak %d", &p->gentle_streak) != 1) parse_ok = 0;
        } else if (strcmp(key, "inventory") == 0) {
            char *ptr = strstr(line, "inventory");
            ptr += strlen("inventory");
            int ok = 1;
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                int v = 0;
                if (sscanf(ptr, "%d", &v) != 1) { ok = 0; break; }
                p->inventory[i] = v;
                while (*ptr == ' ' || *ptr == '\t') ptr++;
                while (*ptr && *ptr != ' ' && *ptr != '\t' && *ptr != '\n') ptr++;
            }
            if (!ok) parse_ok = 0;
            else got_inv = 1;
        } else if (strcmp(key, "stats") == 0) {
            if (sscanf(line, "stats %d %d %d %d %d %d %d %d %ld",
                       &st.total_steps, &st.resources_gathered, &st.bushes_eaten,
                       &st.monsters_defeated, &st.max_floor, &st.max_damage_dealt,
                       &st.max_damage_taken, &st.min_floor_seconds,
                       &st.total_play_seconds) != 9) parse_ok = 0;
            else got_stats = 1;
        } else if (strcmp(key, "END") == 0) {
            got_end = 1;
            break;
        }
    }

    fclose(f);

    if (!parse_ok) {
        printf("[!] Файл %s повреждён (ошибка формата).\n", path);
        free(p);
        return 0;
    }

    if (!got_name || !got_hp || !got_stam || !got_gold || !got_inv ||
        !got_stats || !got_end) {
        printf("[!] Файл %s повреждён (не хватает обязательных полей).\n", path);
        free(p);
        return 0;
    }

    *p_out = p;
    if (st_out) *st_out = st;
    if (day_out) *day_out = day;
    if (hour_out) *hour_out = hour;
    printf("[OK] Персонаж '%s' загружен из слота %d.\n", p->name, slot);
    return 1;
}

void save_scan_slots(SlotInfo slots[SAVE_SLOTS]) {
    for (int i = 0; i < SAVE_SLOTS; i++) {
        slots[i].exists = 0;
        slots[i].name[0] = '\0';
        slots[i].day = 0;
        slots[i].gold = 0;
        slots[i].saved_at[0] = '\0';

        char path[SAVE_PATH_LEN];
        save_slot_path(i + 1, path, sizeof(path));

        FILE *f = fopen(path, "r");
        if (!f) continue;

        char line[MAX_LINE_LEN];
        int got_name = 0, got_day = 0, got_gold = 0;

        while (fgets(line, sizeof(line), f)) {
            char key[32];
            if (sscanf(line, "%31s", key) != 1) continue;

            if (strcmp(key, "saved_at") == 0) {
                sscanf(line, "saved_at %31[^\n]", slots[i].saved_at);
            } else if (strcmp(key, "day") == 0) {
                if (sscanf(line, "day %d", &slots[i].day) == 1) got_day = 1;
            } else if (strcmp(key, "gold") == 0) {
                if (sscanf(line, "gold %d", &slots[i].gold) == 1) got_gold = 1;
            } else if (strcmp(key, "name") == 0) {
                if (sscanf(line, "name %31s", slots[i].name) == 1) got_name = 1;
            } else if (strcmp(key, "END") == 0) {
                break;
            }
        }
        fclose(f);

        if (got_name && got_day && got_gold) slots[i].exists = 1;
    }
}

void save_print_slots(const SlotInfo slots[SAVE_SLOTS]) {
    printf("\n===== СЛОТЫ СОХРАНЕНИЙ =====\n");
    for (int i = 0; i < SAVE_SLOTS; i++) {
        if (slots[i].exists) {
            printf("[Слот %d]: %s | День %d | Золото: %d | Сохранено: %s\n",
                   i + 1, slots[i].name, slots[i].day, slots[i].gold,
                   slots[i].saved_at[0] ? slots[i].saved_at : "неизвестно");
        } else {
            printf("[Слот %d]: ПУСТО\n", i + 1);
        }
    }
    printf("=============================\n");
}