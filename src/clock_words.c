#include "clock_words.h"

#include <stdio.h>
#include <string.h>

static const char *const ones[3][20] = {
    {"ноль", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять", "десять",
     "одиннадцать", "двенадцать", "тринадцать", "четырнадцать", "пятнадцать", "шестнадцать",
     "семнадцать", "восемнадцать", "девятнадцать"},
    {"нуль", "один", "два", "три", "чотири", "п'ять", "шість", "сім", "вісім", "дев'ять", "десять",
     "одинадцять", "дванадцять", "тринадцять", "чотирнадцять", "п'ятнадцять", "шістнадцять",
     "сімнадцять", "вісімнадцять", "дев'ятнадцять"},
    {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
     "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen",
     "nineteen"},
};
static const char *const tens[3][6] = {
    {"", "", "двадцать", "тридцать", "сорок", "пятьдесят"},
    {"", "", "двадцять", "тридцять", "сорок", "п'ятдесят"},
    {"", "", "twenty", "thirty", "forty", "fifty"},
};
static const char *const units[3][3][3] = {
    {{"час", "часа", "часов"}, {"минута", "минуты", "минут"}, {"секунда", "секунды", "секунд"}},
    {{"година", "години", "годин"}, {"хвилина", "хвилини", "хвилин"}, {"секунда", "секунди", "секунд"}},
    {{"hour", "hours", "hours"}, {"minute", "minutes", "minutes"}, {"second", "seconds", "seconds"}},
};

clock_lang_t clock_lang_from_locale(const char *locale)
{
    if (strcmp(locale, "ru_RU") == 0) return CLOCK_LANG_RU;
    if (strcmp(locale, "uk_UA") == 0) return CLOCK_LANG_UK;
    return CLOCK_LANG_EN;
}

static const char *digit(int value, bool feminine, clock_lang_t lang)
{
    if (feminine && lang == CLOCK_LANG_RU && value == 1) return "одна";
    if (feminine && lang == CLOCK_LANG_RU && value == 2) return "две";
    if (feminine && lang == CLOCK_LANG_UK && value == 1) return "одна";
    if (feminine && lang == CLOCK_LANG_UK && value == 2) return "дві";
    return ones[lang][value];
}

static void number(char *out, size_t size, int value, bool feminine, clock_lang_t lang)
{
    if (value < 20) {
        snprintf(out, size, "%s", digit(value, feminine, lang));
    } else if (value % 10 == 0) {
        snprintf(out, size, "%s", tens[lang][value / 10]);
    } else {
        snprintf(out, size, "%s%s%s", tens[lang][value / 10], lang == CLOCK_LANG_EN ? "-" : " ",
                 digit(value % 10, feminine, lang));
    }
}

void clock_words_count(char *out, size_t size, int value, clock_unit_t unit, clock_lang_t lang)
{
    bool feminine = unit != CLOCK_UNIT_HOUR || lang == CLOCK_LANG_UK;
    number(out, size, value, feminine, lang);
}

const char *clock_words_unit(int value, clock_unit_t unit, clock_lang_t lang)
{
    if (lang == CLOCK_LANG_EN) return units[lang][unit][value == 1 ? 0 : 2];
    int tail = value % 100, last = value % 10;
    if (tail >= 11 && tail <= 14) return units[lang][unit][2];
    if (last == 1) return units[lang][unit][0];
    if (last >= 2 && last <= 4) return units[lang][unit][1];
    return units[lang][unit][2];
}

static void phrase_ru(char *out, size_t size, int hour, int minute)
{
    static const char *const ord[13] = {"", "первого", "второго", "третьего", "четвёртого", "пятого",
        "шестого", "седьмого", "восьмого", "девятого", "десятого", "одиннадцатого", "двенадцатого"};
    static const char *const nom[13] = {"", "час", "два", "три", "четыре", "пять", "шесть", "семь",
        "восемь", "девять", "десять", "одиннадцать", "двенадцать"};
    static const char *const gen[21] = {"", "одной", "двух", "трёх", "четырёх", "пяти", "шести",
        "семи", "восьми", "девяти", "десяти", "одиннадцати", "двенадцати", "тринадцати",
        "четырнадцати", "пятнадцати", "шестнадцати", "семнадцати", "восемнадцати",
        "девятнадцати", "двадцати"};
    int h = hour % 12 ? hour % 12 : 12, next = (hour + 1) % 12 ? (hour + 1) % 12 : 12;
    char count[64];
    if (minute == 0) {
        if (hour == 0) snprintf(out, size, "полночь");
        else if (hour == 12) snprintf(out, size, "полдень");
        else if (h == 1) snprintf(out, size, "ровно час");
        else snprintf(out, size, "ровно %s %s", nom[h], clock_words_unit(h, CLOCK_UNIT_HOUR, CLOCK_LANG_RU));
    } else if (minute == 15) {
        snprintf(out, size, "четверть %s", ord[next]);
    } else if (minute == 30) {
        snprintf(out, size, "половина %s", ord[next]);
    } else if (minute == 45) {
        snprintf(out, size, "без четверти %s", nom[next]);
    } else if (minute < 30) {
        clock_words_count(count, sizeof(count), minute, CLOCK_UNIT_MINUTE, CLOCK_LANG_RU);
        snprintf(out, size, "%s %s %s", count, clock_words_unit(minute, CLOCK_UNIT_MINUTE, CLOCK_LANG_RU), ord[next]);
    } else {
        int rest = 60 - minute;
        if (rest == 1) snprintf(out, size, "без одной минуты %s", nom[next]);
        else if (rest <= 20) snprintf(out, size, "без %s %s", gen[rest], nom[next]);
        else snprintf(out, size, "без двадцати %s %s", gen[rest - 20], nom[next]);
    }
}

static void phrase_uk(char *out, size_t size, int hour, int minute)
{
    static const char *const nom[13] = {"", "перша", "друга", "третя", "четверта", "п'ята", "шоста",
        "сьома", "восьма", "дев'ята", "десята", "одинадцята", "дванадцята"};
    static const char *const acc[13] = {"", "першу", "другу", "третю", "четверту", "п'яту", "шосту",
        "сьому", "восьму", "дев'яту", "десяту", "одинадцяту", "дванадцяту"};
    int h = hour % 12 ? hour % 12 : 12, next = (hour + 1) % 12 ? (hour + 1) % 12 : 12;
    char count[64];
    if (minute == 0) {
        if (hour == 0) snprintf(out, size, "північ");
        else if (hour == 12) snprintf(out, size, "полудень");
        else snprintf(out, size, "рівно %s", nom[h]);
    } else if (minute == 15) {
        snprintf(out, size, "чверть на %s", acc[next]);
    } else if (minute == 30) {
        snprintf(out, size, "пів на %s", acc[next]);
    } else if (minute == 45) {
        snprintf(out, size, "за чверть %s", nom[next]);
    } else if (minute < 30) {
        clock_words_count(count, sizeof(count), minute, CLOCK_UNIT_MINUTE, CLOCK_LANG_UK);
        snprintf(out, size, "%s %s на %s", count, clock_words_unit(minute, CLOCK_UNIT_MINUTE, CLOCK_LANG_UK), acc[next]);
    } else if (minute == 59) {
        snprintf(out, size, "за хвилину %s", nom[next]);
    } else {
        clock_words_count(count, sizeof(count), 60 - minute, CLOCK_UNIT_MINUTE, CLOCK_LANG_UK);
        snprintf(out, size, "за %s %s", count, nom[next]);
    }
}

static void phrase_en(char *out, size_t size, int hour, int minute)
{
    int h = hour % 12 ? hour % 12 : 12, next = (hour + 1) % 12 ? (hour + 1) % 12 : 12;
    char count[64];
    if (minute == 0) {
        if (hour == 0) snprintf(out, size, "midnight");
        else if (hour == 12) snprintf(out, size, "noon");
        else snprintf(out, size, "%s o'clock", ones[CLOCK_LANG_EN][h]);
    } else if (minute == 15) {
        snprintf(out, size, "quarter past %s", ones[CLOCK_LANG_EN][h]);
    } else if (minute == 30) {
        snprintf(out, size, "half past %s", ones[CLOCK_LANG_EN][h]);
    } else if (minute == 45) {
        snprintf(out, size, "quarter to %s", ones[CLOCK_LANG_EN][next]);
    } else {
        int value = minute < 30 ? minute : 60 - minute;
        clock_words_count(count, sizeof(count), value, CLOCK_UNIT_MINUTE, CLOCK_LANG_EN);
        snprintf(out, size, "%s %s %s %s", count, clock_words_unit(value, CLOCK_UNIT_MINUTE, CLOCK_LANG_EN),
                 minute < 30 ? "past" : "to", ones[CLOCK_LANG_EN][minute < 30 ? h : next]);
    }
}

void clock_words_phrase(char *out, size_t size, int hour, int minute, clock_lang_t lang)
{
    if (lang == CLOCK_LANG_RU) phrase_ru(out, size, hour, minute);
    else if (lang == CLOCK_LANG_UK) phrase_uk(out, size, hour, minute);
    else phrase_en(out, size, hour, minute);
}

void clock_words_upper(char *text)
{
    unsigned char *p = (unsigned char *)text;
    while (*p) {
        if (*p >= 'a' && *p <= 'z') {
            *p -= 32;
            p++;
        } else if ((p[0] == 0xD0 || p[0] == 0xD1 || p[0] == 0xD2) && p[1]) {
            unsigned code = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
            if (code >= 0x430 && code <= 0x44F) code -= 0x20;        /* а..я */
            else if (code >= 0x450 && code <= 0x45F) code -= 0x50;   /* ѐ..џ, incl. ё, є, і, ї */
            else if (code == 0x491) code = 0x490;                    /* ґ */
            p[0] = (unsigned char)(0xC0 | (code >> 6));
            p[1] = (unsigned char)(0x80 | (code & 0x3F));
            p += 2;
        } else {
            p++;
        }
    }
}
