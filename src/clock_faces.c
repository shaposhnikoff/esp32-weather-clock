/* Calendar, poster and terminal faces. Layout follows the 1024 x 600 designs
 * in docs/ui-design.md; every label is only rewritten when its text changes. */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "clock_sun.h"
#include "clock_ui_internal.h"
#include "fonts/clock_fonts.h"

#define PAPER 0xECE8E0
#define PAPER_INK 0x0B0B0C
#define PAPER_MUTED 0x5A5853
#define PAPER_RULE 0xB6B3AB
#define PAPER_ACCENT 0xB8431A

/* ---------------------------------------------------------------- calendar */

static const char *const month_names[3][12] = {
    {"ЯНВАРЬ", "ФЕВРАЛЬ", "МАРТ", "АПРЕЛЬ", "МАЙ", "ИЮНЬ", "ИЮЛЬ", "АВГУСТ", "СЕНТЯБРЬ", "ОКТЯБРЬ",
     "НОЯБРЬ", "ДЕКАБРЬ"},
    {"СІЧЕНЬ", "ЛЮТИЙ", "БЕРЕЗЕНЬ", "КВІТЕНЬ", "ТРАВЕНЬ", "ЧЕРВЕНЬ", "ЛИПЕНЬ", "СЕРПЕНЬ", "ВЕРЕСЕНЬ",
     "ЖОВТЕНЬ", "ЛИСТОПАД", "ГРУДЕНЬ"},
    {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY", "AUGUST", "SEPTEMBER", "OCTOBER",
     "NOVEMBER", "DECEMBER"},
};
static const char *const sun_words[3][3] = {
    {"ВОСХОД", "ЗАКАТ", "ДОЛГОТА ДНЯ"},
    {"СХІД", "ЗАХІД", "ТРИВАЛІСТЬ ДНЯ"},
    {"SUNRISE", "SUNSET", "DAY LENGTH"},
};

static struct {
    double latitude, longitude;
    lv_obj_t *month, *day, *weekday, *rise, *set, *length;
    lv_obj_t *hours, *minutes, *colon[2], *phrase, *weather;
    int sun_key;
} cal = {.sun_key = -1};

static lv_obj_t *centered(lv_obj_t *parent, int y, const lv_font_t *font, unsigned color, int letter_space)
{
    lv_obj_t *object = clock_ui_text(parent, 40, y, font, color);
    lv_obj_set_width(object, 420);
    lv_obj_set_style_text_align(object, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_letter_space(object, letter_space, 0);
    return object;
}

void calendar_face_init(lv_obj_t *screen, double latitude, double longitude)
{
    cal.latitude = latitude;
    cal.longitude = longitude;
    lv_obj_t *page = clock_ui_rect(screen, 40, 32, 420, 536, PAPER);
    lv_obj_set_style_radius(page, 6, 0);
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *hole = clock_ui_rect(screen, i ? 296 : 190, 46, 14, 14, CLOCK_COLOR_BG);
        lv_obj_set_style_radius(hole, LV_RADIUS_CIRCLE, 0);
    }
    cal.month = centered(screen, 74, &clock_date_32, PAPER_ACCENT, 7);
    cal.day = centered(screen, 130, &clock_serif_250, PAPER_INK, 0);
    cal.weekday = centered(screen, 378, &clock_date_32, PAPER_INK, 5);
    clock_ui_rect(screen, 80, 434, 340, 1, PAPER_RULE);
    cal.rise = clock_ui_text(screen, 80, 450, &clock_label_20, PAPER_MUTED);
    cal.set = clock_ui_text(screen, 80, 450, &clock_label_20, PAPER_MUTED);
    lv_obj_set_width(cal.set, 340);
    lv_obj_set_style_text_align(cal.set, LV_TEXT_ALIGN_RIGHT, 0);
    cal.length = centered(screen, 480, &clock_label_20, PAPER_MUTED, 1);
    lv_obj_set_style_text_letter_space(cal.rise, 1, 0);
    lv_obj_set_style_text_letter_space(cal.set, 1, 0);

    cal.hours = clock_ui_text(screen, 516, 112, &clock_digits_200, CLOCK_COLOR_FG);
    cal.minutes = clock_ui_text(screen, 640, 112, &clock_digits_200, CLOCK_COLOR_FG);
    for (int i = 0; i < 2; ++i) {
        cal.colon[i] = clock_ui_rect(screen, 0, 0, 20, 20, CLOCK_COLOR_ACCENT);
        lv_obj_set_style_radius(cal.colon[i], LV_RADIUS_CIRCLE, 0);
    }
    cal.phrase = clock_ui_text(screen, 520, 356, &clock_words_36, CLOCK_COLOR_DIM);
    lv_label_set_long_mode(cal.phrase, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(cal.phrase, 450);
    lv_obj_set_style_text_line_space(cal.phrase, 2, 0);
    cal.weather = clock_ui_text(screen, 520, 490, &clock_date_32, CLOCK_COLOR_DIM);
    lv_obj_set_style_text_letter_space(cal.weather, 1, 0);
}

static void show(lv_obj_t *object, bool visible)
{
    if (visible == lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) {
        if (visible) lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

static void calendar_time(const char *hours, const char *minutes)
{
    clock_ui_set_text(cal.hours, hours);
    clock_ui_set_text(cal.minutes, minutes);
    int x = 516 + clock_ui_text_width(hours, &clock_digits_200, 0) + 14;
    clock_ui_place(cal.colon[0], x, 176);
    clock_ui_place(cal.colon[1], x, 248);
    clock_ui_place(cal.minutes, x + 20 + 14, 112);
}

void calendar_face_update(const struct tm *local_time, bool valid, clock_lang_t lang)
{
    char text[96], other[48];
    if (!valid) {
        clock_ui_set_text(cal.month, "");
        clock_ui_set_text(cal.day, "");
        clock_ui_set_text(cal.weekday, "");
        clock_ui_set_text(cal.rise, "");
        clock_ui_set_text(cal.set, "");
        clock_ui_set_text(cal.length, "");
        clock_ui_set_text(cal.phrase, "");
        calendar_time("--", "--");
        return;
    }
    clock_ui_set_text(cal.month, month_names[lang][local_time->tm_mon]);
    snprintf(text, sizeof(text), "%d", local_time->tm_mday);
    clock_ui_set_text(cal.day, text);
    clock_ui_set_text(cal.weekday, clock_ui_weekdays[lang][local_time->tm_wday]);

    int key = ((local_time->tm_year * 12 + local_time->tm_mon) * 32 + local_time->tm_mday) * 4 + (int)lang;
    if (key != cal.sun_key) {
        int rise, set;
        bool known = clock_sun_times(local_time->tm_year + 1900, local_time->tm_mon + 1, local_time->tm_mday,
                                     cal.latitude, cal.longitude, clock_ui_utc_offset(local_time), &rise, &set);
        if (known) {
            snprintf(text, sizeof(text), "%s %02d:%02d", sun_words[lang][0], rise / 60, rise % 60);
            snprintf(other, sizeof(other), "%s %02d:%02d", sun_words[lang][1], set / 60, set % 60);
        } else {
            snprintf(text, sizeof(text), "%s --:--", sun_words[lang][0]);
            snprintf(other, sizeof(other), "%s --:--", sun_words[lang][1]);
        }
        clock_ui_set_text(cal.rise, text);
        clock_ui_set_text(cal.set, other);
        if (known) {
            int length = (set - rise + 1440) % 1440;
            snprintf(text, sizeof(text), "%s %d:%02d", sun_words[lang][2], length / 60, length % 60);
        } else {
            snprintf(text, sizeof(text), "%s --:--", sun_words[lang][2]);
        }
        clock_ui_set_text(cal.length, text);
        cal.sun_key = key;
    }

    char hours[4], minutes[4];
    snprintf(hours, sizeof(hours), "%02d", local_time->tm_hour);
    snprintf(minutes, sizeof(minutes), "%02d", local_time->tm_min);
    calendar_time(hours, minutes);
    clock_words_phrase(text, sizeof(text), local_time->tm_hour, local_time->tm_min, lang);
    clock_ui_set_text(cal.phrase, text);
}

void calendar_face_status(int temperature, const char *condition)
{
    char text[80];
    if (condition != NULL) snprintf(text, sizeof(text), "%d° %s", temperature, condition);
    else snprintf(text, sizeof(text), "--°");
    clock_ui_set_text(cal.weather, text);
}

/* ------------------------------------------------------------------ poster */

static lv_obj_t *poster_lines[5];

void poster_face_init(lv_obj_t *screen)
{
    static const unsigned colors[5] = {CLOCK_COLOR_FG, CLOCK_COLOR_ACCENT, CLOCK_COLOR_FG, CLOCK_COLOR_ACCENT, 0x5A5853};
    for (int i = 0; i < 5; ++i) {
        const lv_font_t *font = i == 4 ? &clock_date_32 : i % 2 ? &clock_poster_light_72 : &clock_poster_120;
        poster_lines[i] = clock_ui_text(screen, 50, 108, font, colors[i]);
    }
    lv_obj_set_style_text_letter_space(poster_lines[4], 4, 0);
}

static const lv_font_t *poster_font(const char *text)
{
    static const lv_font_t *const sizes[] = {&clock_poster_120, &clock_poster_92, &clock_poster_72};
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
        if (clock_ui_text_width(text, sizes[i], -2) <= 924) return sizes[i];
    return &clock_poster_72;
}

void poster_face_update(const struct tm *local_time, bool valid, clock_lang_t lang)
{
    char lines[5][96];
    if (valid) {
        clock_words_count(lines[0], sizeof(lines[0]), local_time->tm_hour, CLOCK_UNIT_HOUR, lang);
        snprintf(lines[1], sizeof(lines[1]), "%s", clock_words_unit(local_time->tm_hour, CLOCK_UNIT_HOUR, lang));
        clock_words_count(lines[2], sizeof(lines[2]), local_time->tm_min, CLOCK_UNIT_MINUTE, lang);
        snprintf(lines[3], sizeof(lines[3]), "%s", clock_words_unit(local_time->tm_min, CLOCK_UNIT_MINUTE, lang));
        char seconds[64];
        clock_words_count(seconds, sizeof(seconds), local_time->tm_sec, CLOCK_UNIT_SECOND, lang);
        snprintf(lines[4], sizeof(lines[4]), "%s %s", seconds,
                 clock_words_unit(local_time->tm_sec, CLOCK_UNIT_SECOND, lang));
        for (int i = 0; i < 5; ++i) clock_words_upper(lines[i]);
    } else {
        for (int i = 0; i < 5; ++i) snprintf(lines[i], sizeof(lines[i]), "%s", i % 2 || i == 4 ? "" : "--");
    }
    int y = 104;
    for (int i = 0; i < 5; ++i) {
        const lv_font_t *font = i == 4 ? &clock_date_32 : i % 2 ? &clock_poster_light_72 : poster_font(lines[i]);
        if (lv_obj_get_style_text_font(poster_lines[i], 0) != font) {
            lv_obj_set_style_text_font(poster_lines[i], font, 0);
            if (i % 2 == 0 && i < 4) lv_obj_set_style_text_letter_space(poster_lines[i], -2, 0);
        }
        clock_ui_set_text(poster_lines[i], lines[i]);
        clock_ui_place(poster_lines[i], i == 4 ? 56 : 50, y + (i == 4 ? 12 : 0));
        y += font->line_height * (i == 4 ? 100 : 88) / 100;
    }
}

/* ---------------------------------------------------------------- terminal */

static const char *const short_days[3][7] = {
    {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"},
    {"Нд", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"},
    {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
};
static const char *const short_months[3][12] = {
    {"янв", "фев", "мар", "апр", "мая", "июн", "июл", "авг", "сен", "окт", "ноя", "дек"},
    {"січ", "лют", "бер", "кві", "тра", "чер", "лип", "сер", "вер", "жов", "лис", "гру"},
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
};

static struct {
    lv_obj_t *date, *clock, *seconds, *weather, *cursor;
} term;

static lv_obj_t *prompt(lv_obj_t *screen, int y, const char *command)
{
    char text[128];
    snprintf(text, sizeof(text), "#FF6A2E clock@esp32#:#ECE8E0 ~#$ %s", command);
    lv_obj_t *label = clock_ui_text(screen, 48, y, &clock_mono_26, CLOCK_COLOR_DIM);
    lv_label_set_recolor(label, true);
    lv_label_set_text(label, text);
    return label;
}

void terminal_face_init(lv_obj_t *screen)
{
    prompt(screen, 36, "date");
    term.date = clock_ui_text(screen, 48, 76, &clock_mono_26, CLOCK_COLOR_FG);
    prompt(screen, 128, "watch -n1 'date +%H:%M:%S'");
    term.clock = clock_ui_text(screen, 40, 182, &clock_mono_150, CLOCK_COLOR_FG);
    lv_obj_set_style_text_letter_space(term.clock, -6, 0);
    term.seconds = clock_ui_text(screen, 40, 182, &clock_mono_150, 0x3A3936);
    lv_obj_set_style_text_letter_space(term.seconds, -6, 0);
    prompt(screen, 364, "weather");
    term.weather = clock_ui_text(screen, 48, 404, &clock_mono_26, CLOCK_COLOR_FG);
    lv_obj_t *last = prompt(screen, 456, "");
    lv_obj_update_layout(last);
    term.cursor = clock_ui_rect(screen, 48 + clock_ui_text_width("clock@esp32:~$ ", &clock_mono_26, 0), 460,
                                16, 30, CLOCK_COLOR_FG);
}

void terminal_face_update(const struct tm *local_time, bool valid, clock_lang_t lang)
{
    char text[96], zone[16] = "";
    if (!valid) {
        clock_ui_set_text(term.date, "date: waiting for NTP");
        clock_ui_set_text(term.clock, "--:--");
        clock_ui_set_text(term.seconds, "");
        show(term.cursor, true);
        return;
    }
    strftime(zone, sizeof(zone), "%Z", local_time);
    snprintf(text, sizeof(text), "%s %d %s %d %02d:%02d:%02d %s", short_days[lang][local_time->tm_wday],
             local_time->tm_mday, short_months[lang][local_time->tm_mon], local_time->tm_year + 1900,
             local_time->tm_hour, local_time->tm_min, local_time->tm_sec, zone);
    clock_ui_set_text(term.date, text);
    snprintf(text, sizeof(text), "%02d:%02d", local_time->tm_hour, local_time->tm_min);
    clock_ui_set_text(term.clock, text);
    int width = clock_ui_text_width(text, &clock_mono_150, -6);
    snprintf(text, sizeof(text), ":%02d", local_time->tm_sec);
    clock_ui_set_text(term.seconds, text);
    clock_ui_place(term.seconds, 40 + width - 6, 182);
    show(term.cursor, local_time->tm_sec % 2 == 0);
}

void terminal_face_status(int temperature, const char *condition)
{
    char text[96];
    if (condition == NULL) {
        snprintf(text, sizeof(text), "weather: no data yet");
    } else {
        char lower[64];
        size_t i = 0;
        for (; condition[i] && i < sizeof(lower) - 1; ++i) lower[i] = (char)tolower((unsigned char)condition[i]);
        lower[i] = '\0';
        snprintf(text, sizeof(text), "%+d°C  %s", temperature, lower);
    }
    clock_ui_set_text(term.weather, text);
}
