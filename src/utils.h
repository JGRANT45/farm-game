#ifndef UTILS_H
#define UTILS_H


/* ============================================================
 * МОДУЛЬ UTILS (ЛР5)
 * Назначение: работа с файлами, строками, временем, вводом пользователя.
 * Здесь НЕТ глобальных переменных — всё передаётся через параметры.
 * ============================================================ */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ---------- Константы (никаких «магических чисел») ---------- */
#define MAX_NAME_LEN   32      /* максимальная длина имени/названия предмета */
#define MAX_LINE_LEN   256     /* максимальная длина строки при чтении файла */
#define INVENTORY_SIZE 10      /* количество слотов в инвентаре */
#define MAX_ITEMS      10      /* количество видов предметов в каталоге */
#define SLOT_EMPTY     0       /* ID «пустого» предмета */
#define START_DAY      1       /* стартовый день игры */
#define START_HOUR     8       /* стартовый час игры */
#define HOURS_IN_DAY   24      /* часов в сутках */
#define NIGHT_HOUR     2       /* 02:00 — граница ночи (ЛР5) */
#define WAKE_HOUR      8       /* час подъёма после сна */

/* ---------- Имена файлов ---------- */

#include <stdio.h>

/* ==== Общие константы ==== */
#define MAX_NAME_LEN   32
#define MAX_LINE_LEN   256
#define MAX_ITEMS      10
#define INVENTORY_SIZE 10

#define START_DAY      1
#define START_HOUR     8
#define HOURS_IN_DAY   24

#define SLOT_EMPTY     0
#define MIN_ITEM_ID    0
#define MAX_ITEM_ID    9
#define MIN_SLOT       0
#define MAX_SLOT       (INVENTORY_SIZE - 1)

/* ==== Файлы ==== */

#define FILE_ITEMS     "data/items.txt"
#define FILE_INPUT     "data/input.txt"
#define FILE_OUTPUT    "output.txt"
#define FILE_DIARY     "diary.txt"


/* ---------- Прототипы функций модуля utils ---------- */

/* Очистка буфера stdin после scanf, чтобы «мусор» не ломал следующий ввод */
void clear_input(void);

/* Безопасное чтение целого числа в диапазоне [min; max].
 * Возвращает 1 при успехе, 0 при ошибке (не число / вне диапазона).
 * Реализует «защиту от дурака» (требование ЛР5). */
int read_int(const char *prompt, int min, int max, int *out);

/* Безопасное чтение строки без пробелов. Возвращает 1 при успехе. */
int read_word(const char *prompt, char *buf, int buf_size);

/* Загрузка названий предметов из items.txt.
 * Если файла нет — используются стандартные названия (защита от отсутствия файла). */
void load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]);

/* Случайное число в [min; max] включительно */
int rnd(int min, int max);

/* Показать текущее время */
void show_clock(int day, int hour);

/* Промотать время на N часов с переносом через сутки */
void pass_time(int *day, int *hour, int hours);

/* Обработка логов input.txt → output.txt (вариант ЛР3) */
void process_logs(void);

/* Запись дневника (append в diary.txt) */
void write_diary(const char *farmer_name, int day, int hour,
                 const int inv[INVENTORY_SIZE],
                 const char item_names[MAX_ITEMS][MAX_NAME_LEN]);

#endif

/* ==== Ввод ==== */
void clear_input(void);
int  read_int(const char *prompt, int min, int max, int *out);

/* ==== Время ==== */
void show_clock(int day, int hour);
void pass_time(int *day, int *hour);

/* ==== Файлы и строки ==== */
void load_item_names(void);
const char *get_item_name(int id);
void variant_process_logs(void);

#endif /* UTILS_H */

