#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* Константы (никаких магических чисел) */
#define MAX_NAME_LEN   32
#define MAX_LINE_LEN   256
#define INVENTORY_SIZE 10
#define MAX_ITEMS      10
#define SLOT_EMPTY     0
#define START_DAY      1
#define START_HOUR     8
#define HOURS_IN_DAY   24
#define NIGHT_HOUR     2
#define WAKE_HOUR      8

#define FILE_ITEMS     "data/items.txt"
#define FILE_INPUT     "data/input.txt"
#define FILE_OUTPUT    "output.txt"
#define FILE_DIARY     "diary.txt"

void clear_input(void);
int read_int(const char *prompt, int min, int max, int *out);
int read_word(const char *prompt, char *buf, int buf_size);
void load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]);
int rnd(int min, int max);
void show_clock(int day, int hour);
void pass_time(int *day, int *hour, int hours);
void process_logs(void);
void write_diary(const char *farmer_name, int day, int hour,
                 const int inv[INVENTORY_SIZE],
                 const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

#endif // UTILS_H