#pragma once

#include <stdbool.h>
#include <stddef.h>

typedef enum { CLOCK_LANG_RU, CLOCK_LANG_UK, CLOCK_LANG_EN } clock_lang_t;
typedef enum { CLOCK_UNIT_HOUR, CLOCK_UNIT_MINUTE, CLOCK_UNIT_SECOND } clock_unit_t;

clock_lang_t clock_lang_from_locale(const char *locale);

/* Lower-case words for value (0..59) counting the given unit, in the gender
 * that unit needs: "двадцять одна" (година), "двадцать один" (час). */
void clock_words_count(char *out, size_t size, int value, clock_unit_t unit, clock_lang_t lang);

/* Lower-case unit noun agreeing with value: "часа", "хвилин", "minutes". */
const char *clock_words_unit(int value, clock_unit_t unit, clock_lang_t lang);

/* Colloquial lower-case time: "двадцать четыре минуты двенадцатого",
 * "пів на другу", "quarter to nine". hour is 0..23. */
void clock_words_phrase(char *out, size_t size, int hour, int minute, clock_lang_t lang);

/* Upper-case ASCII and Cyrillic letters of a UTF-8 string in place. */
void clock_words_upper(char *text);
