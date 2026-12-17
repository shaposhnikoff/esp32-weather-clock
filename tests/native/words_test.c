#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "clock_sun.h"
#include "clock_words.h"

static void phrase(int hour, int minute, clock_lang_t lang, const char *expected)
{
    char out[128];
    clock_words_phrase(out, sizeof(out), hour, minute, lang);
    if (strcmp(out, expected) != 0) {
        fprintf(stderr, "%02d:%02d lang %d: \"%s\" != \"%s\"\n", hour, minute, lang, out, expected);
        assert(0);
    }
}

static void count(int value, clock_unit_t unit, clock_lang_t lang, const char *expected)
{
    char out[64];
    clock_words_count(out, sizeof(out), value, unit, lang);
    snprintf(out + strlen(out), sizeof(out) - strlen(out), " %s", clock_words_unit(value, unit, lang));
    if (strcmp(out, expected) != 0) {
        fprintf(stderr, "%d unit %d lang %d: \"%s\" != \"%s\"\n", value, unit, lang, out, expected);
        assert(0);
    }
}

int main(void)
{
    count(21, CLOCK_UNIT_HOUR, CLOCK_LANG_RU, "двадцать один час");
    count(23, CLOCK_UNIT_HOUR, CLOCK_LANG_RU, "двадцать три часа");
    count(11, CLOCK_UNIT_HOUR, CLOCK_LANG_RU, "одиннадцать часов");
    count(0, CLOCK_UNIT_HOUR, CLOCK_LANG_RU, "ноль часов");
    count(21, CLOCK_UNIT_HOUR, CLOCK_LANG_UK, "двадцять одна година");
    count(22, CLOCK_UNIT_HOUR, CLOCK_LANG_UK, "двадцять дві години");
    count(1, CLOCK_UNIT_MINUTE, CLOCK_LANG_RU, "одна минута");
    count(42, CLOCK_UNIT_SECOND, CLOCK_LANG_RU, "сорок две секунды");
    count(14, CLOCK_UNIT_MINUTE, CLOCK_LANG_UK, "чотирнадцять хвилин");
    count(55, CLOCK_UNIT_MINUTE, CLOCK_LANG_UK, "п'ятдесят п'ять хвилин");
    count(1, CLOCK_UNIT_MINUTE, CLOCK_LANG_EN, "one minute");
    count(24, CLOCK_UNIT_MINUTE, CLOCK_LANG_EN, "twenty-four minutes");
    printf("PASS: number words and unit agreement in ru, uk and en\n");

    phrase(11, 24, CLOCK_LANG_RU, "двадцать четыре минуты двенадцатого");
    phrase(13, 25, CLOCK_LANG_RU, "двадцать пять минут второго");
    phrase(13, 1, CLOCK_LANG_RU, "одна минута второго");
    phrase(8, 15, CLOCK_LANG_RU, "четверть девятого");
    phrase(1, 30, CLOCK_LANG_RU, "половина второго");
    phrase(8, 45, CLOCK_LANG_RU, "без четверти девять");
    phrase(12, 45, CLOCK_LANG_RU, "без четверти час");
    phrase(10, 38, CLOCK_LANG_RU, "без двадцати двух одиннадцать");
    phrase(10, 40, CLOCK_LANG_RU, "без двадцати одиннадцать");
    phrase(10, 59, CLOCK_LANG_RU, "без одной минуты одиннадцать");
    phrase(0, 0, CLOCK_LANG_RU, "полночь");
    phrase(12, 0, CLOCK_LANG_RU, "полдень");
    phrase(13, 0, CLOCK_LANG_RU, "ровно час");
    phrase(21, 0, CLOCK_LANG_RU, "ровно девять часов");
    phrase(11, 24, CLOCK_LANG_UK, "двадцять чотири хвилини на дванадцяту");
    phrase(13, 30, CLOCK_LANG_UK, "пів на другу");
    phrase(8, 45, CLOCK_LANG_UK, "за чверть дев'ята");
    phrase(10, 40, CLOCK_LANG_UK, "за двадцять одинадцята");
    phrase(10, 59, CLOCK_LANG_UK, "за хвилину одинадцята");
    phrase(14, 0, CLOCK_LANG_UK, "рівно друга");
    phrase(0, 0, CLOCK_LANG_UK, "північ");
    phrase(11, 24, CLOCK_LANG_EN, "twenty-four minutes past eleven");
    phrase(8, 45, CLOCK_LANG_EN, "quarter to nine");
    phrase(23, 59, CLOCK_LANG_EN, "one minute to twelve");
    phrase(15, 0, CLOCK_LANG_EN, "three o'clock");
    printf("PASS: colloquial phrases in ru, uk and en\n");

    char text[] = "двадцять п'ять ґанок їжак є ёж abc";
    clock_words_upper(text);
    assert(strcmp(text, "ДВАДЦЯТЬ П'ЯТЬ ҐАНОК ЇЖАК Є ЁЖ ABC") == 0);
    printf("PASS: UTF-8 upper case for Latin and Cyrillic\n");

    int rise, set;
    /* Kyiv, 17 December, UTC+2: published times are about 07:52 and 15:55. */
    assert(clock_sun_times(2026, 12, 17, 50.45, 30.523, 120, &rise, &set));
    assert(rise >= 7 * 60 + 49 && rise <= 7 * 60 + 55);
    assert(set >= 15 * 60 + 52 && set <= 15 * 60 + 58);
    /* Kyiv, 21 June, UTC+3: about 04:47 and 21:13. */
    assert(clock_sun_times(2026, 6, 21, 50.45, 30.523, 180, &rise, &set));
    assert(rise >= 4 * 60 + 44 && rise <= 4 * 60 + 50);
    assert(set >= 21 * 60 + 10 && set <= 21 * 60 + 16);
    /* Polar night in Tromsø. */
    assert(!clock_sun_times(2026, 12, 17, 69.65, 18.96, 60, &rise, &set));
    printf("PASS: sunrise and sunset within a few minutes of published times\n");
    return 0;
}
