#ifndef SAVE_H
#define SAVE_H

#include "player.h"
#include "stats.h"
#include "utils.h"

#define SAVE_SLOTS      3
#define SAVE_PATH_FMT   "data/slot%d.sav"
#define SAVE_PATH_LEN   64

typedef struct {
    int  exists;
    char name[MAX_NAME_LEN];
    int  day;
    int  gold;
    char saved_at[32];
} SlotInfo;

void save_slot_path(int slot, char *buf, int buf_size);
int  save_player_to_slot(int slot, const struct Player *p,
                         const Stats *st, int day, int hour);
int  load_player_from_slot(int slot, struct Player **p_out,
                           Stats *st_out, int *day_out, int *hour_out);
void save_scan_slots(SlotInfo slots[SAVE_SLOTS]);
void save_print_slots(const SlotInfo slots[SAVE_SLOTS]);

#endif