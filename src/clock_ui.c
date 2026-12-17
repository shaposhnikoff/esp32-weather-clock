#include "clock_ui.h"
#include <math.h>
#include "clock_ui_internal.h"
#include <stdio.h>
#include <string.h>
#include "flip_digit.h"
#include "fonts/clock_fonts.h"
#include "lvgl.h"

enum { DIAL_X = 512, DIAL_Y = 332, DIAL_HALF_W = 452, DIAL_HALF_H = 228 };

static flip_digit_t *digits[4];
static clock_ui_face_t face;
static long previous_hand_time = -1;
static lv_obj_t *hands[4];
static lv_point_t hand_points[4][2];
static lv_obj_t *weekday_label, *date_label, *weather_label, *seconds_label;
static lv_obj_t *ticks[60], *signal_bars[3];
static bool previously_valid;
static int previous_second = -1, offset_x, offset_y;
static char previous_date[96];
const char *const clock_ui_weekdays[3][7] = {
    {"ВОСКРЕСЕНЬЕ", "ПОНЕДЕЛЬНИК", "ВТОРНИК", "СРЕДА", "ЧЕТВЕРГ", "ПЯТНИЦА", "СУББОТА"},
    {"НЕДІЛЯ", "ПОНЕДІЛОК", "ВІВТОРОК", "СЕРЕДА", "ЧЕТВЕР", "П'ЯТНИЦЯ", "СУБОТА"},
    {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"},
};
static const char *const months[3][12] = {
    {"ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН", "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"},
    {"СІЧ", "ЛЮТ", "БЕР", "КВІ", "ТРА", "ЧЕР", "ЛИП", "СЕР", "ВЕР", "ЖОВ", "ЛИС", "ГРУ"},
    {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"},
};
lv_obj_t *clock_ui_rect(lv_obj_t *parent, int x, int y, int width, int height, unsigned color)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_pos(object, x + offset_x, y + offset_y);
    lv_obj_set_size(object, width, height);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return object;
}
lv_obj_t *clock_ui_text(lv_obj_t *parent, int x, int y, const lv_font_t *font, unsigned color)
{
    lv_obj_t *object = lv_label_create(parent);
    lv_label_set_text(object, "");
    lv_obj_set_pos(object, x + offset_x, y + offset_y);
    lv_obj_set_style_text_font(object, font, 0);
    lv_obj_set_style_text_color(object, lv_color_hex(color), 0);
    return object;
}
static lv_obj_t *label(lv_obj_t *parent, int x, int y, unsigned color)
{
    return clock_ui_text(parent, x, y, &clock_date_32, color);
}
void clock_ui_place(lv_obj_t *object, int x, int y)
{
    if (lv_obj_get_style_x(object, 0) != x + offset_x || lv_obj_get_style_y(object, 0) != y + offset_y)
        lv_obj_set_pos(object, x + offset_x, y + offset_y);
}
void clock_ui_set_text(lv_obj_t *label_object, const char *text)
{
    if (strcmp(lv_label_get_text(label_object), text) != 0) lv_label_set_text(label_object, text);
}
int clock_ui_text_width(const char *text, const lv_font_t *font, int letter_space)
{
    lv_point_t size;
    lv_txt_get_size(&size, text, font, letter_space, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}
int clock_ui_utc_offset(const struct tm *local_time)
{
    struct tm local = *local_time, utc;
    time_t instant = mktime(&local);
    gmtime_r(&instant, &utc);
    utc.tm_isdst = local.tm_isdst;
    return (int)(difftime(instant, mktime(&utc)) / 60);
}
static lv_obj_t *segment(lv_obj_t *parent, int width, unsigned color, bool rounded)
{
    lv_obj_t *object = lv_line_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_style_line_width(object, width, 0);
    lv_obj_set_style_line_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_line_rounded(object, rounded, 0);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return object;
}
/* Radial segment from radius r1 to r2 at an angle in degrees clockwise from 12.
 * The object is placed at the segment's bounding box so a moving hand only
 * invalidates the area it actually covers. */
static void radial(lv_obj_t *object, lv_point_t points[2], float degrees, float r1, float r2)
{
    float angle = degrees * 3.14159265f / 180.0f, s = sinf(angle), c = cosf(angle);
    int x1 = (int)lroundf(DIAL_X + r1 * s), y1 = (int)lroundf(DIAL_Y - r1 * c);
    int x2 = (int)lroundf(DIAL_X + r2 * s), y2 = (int)lroundf(DIAL_Y - r2 * c);
    int left = x1 < x2 ? x1 : x2, top = y1 < y2 ? y1 : y2;
    points[0].x = x1 - left; points[0].y = y1 - top;
    points[1].x = x2 - left; points[1].y = y2 - top;
    lv_obj_set_pos(object, left + offset_x, top + offset_y);
    lv_line_set_points(object, points, 2);
}
/* Distance from the dial centre to the rectangle edge along a clock angle. */
static float dial_edge(float degrees)
{
    float angle = degrees * 3.14159265f / 180.0f;
    float s = fabsf(sinf(angle)), c = fabsf(cosf(angle));
    float across = s > 1e-6f ? DIAL_HALF_W / s : 1e9f, down = c > 1e-6f ? DIAL_HALF_H / c : 1e9f;
    return across < down ? across : down;
}
/* A mark where the minute's ray meets the rectangle, perpendicular to that edge. */
static void dial_mark(lv_obj_t *screen, int minute, int length, int width, unsigned color)
{
    float degrees = minute * 6.0f, angle = degrees * 3.14159265f / 180.0f;
    float s = sinf(angle), c = cosf(angle), edge = dial_edge(degrees);
    int x = (int)lroundf(DIAL_X + edge * s), y = (int)lroundf(DIAL_Y - edge * c);
    bool side = fabsf(s) > 1e-6f && DIAL_HALF_W / fabsf(s) <= edge + 1e-3f;
    if (side) clock_ui_rect(screen, s > 0 ? x - length : x, y - width / 2, length, width, color);
    else clock_ui_rect(screen, x - width / 2, c > 0 ? y : y - length, width, length, color);
}
static void analog_init(lv_obj_t *screen)
{
    for (int i = 0; i < 60; ++i) {
        if (i % 15 == 0) dial_mark(screen, i, 34, 8, 0xFF6A2E);
        else if (i % 5 == 0) dial_mark(screen, i, 26, 6, 0xECE8E0);
        else dial_mark(screen, i, 12, 3, 0x3A3936);
    }
    static const char *const numerals[] = {"12", "3", "6", "9"};
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *numeral = lv_label_create(screen);
        lv_label_set_text(numeral, numerals[i]);
        lv_obj_set_style_text_font(numeral, &clock_dial_72, 0);
        lv_obj_set_style_text_color(numeral, lv_color_hex(0x7C7A76), 0);
        float degrees = i * 90.0f, angle = degrees * 3.14159265f / 180.0f;
        float radius = dial_edge(degrees) - (i % 2 == 0 ? 72 : 70);
        lv_obj_align(numeral, LV_ALIGN_CENTER, DIAL_X - 512 + (int)lroundf(radius * sinf(angle)),
                     DIAL_Y - 300 - (int)lroundf(radius * cosf(angle)));
    }
    hands[0] = segment(screen, 16, 0xECE8E0, true);
    hands[1] = segment(screen, 9, 0xECE8E0, true);
    hands[2] = segment(screen, 3, 0xFF6A2E, false);
    hands[3] = segment(screen, 9, 0xFF6A2E, false);
    clock_ui_rect(screen, DIAL_X - 10, DIAL_Y - 10, 20, 20, 0xFF6A2E);
    clock_ui_rect(screen, DIAL_X - 3, DIAL_Y - 3, 6, 6, 0x0B0B0C);
}
/* Minute and second hands reach almost to the marks in every direction; the
 * hour hand scales with the edge distance too, so the three keep proportion. */
static void analog_update(const struct tm *local_time, bool valid)
{
    for (int i = 0; i < 4; ++i) {
        if (valid) lv_obj_clear_flag(hands[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(hands[i], LV_OBJ_FLAG_HIDDEN);
    }
    if (!valid) return;
    float second = local_time->tm_sec;
    float minute = local_time->tm_min + second / 60.0f;
    float hour = local_time->tm_hour % 12 + minute / 60.0f;
    float hour_deg = hour * 30.0f, minute_deg = minute * 6.0f, second_deg = second * 6.0f;
    radial(hands[0], hand_points[0], hour_deg, -24, (dial_edge(hour_deg) - 40) * 0.58f);
    radial(hands[1], hand_points[1], minute_deg, -28, dial_edge(minute_deg) - 44);
    radial(hands[2], hand_points[2], second_deg, -44, dial_edge(second_deg) - 6);
    radial(hands[3], hand_points[3], second_deg, -34, -58);
}
static bool has_header(void)
{
    return face == CLOCK_UI_DIGITAL || face == CLOCK_UI_ANALOG || face == CLOCK_UI_POSTER;
}
static void digital_init(lv_obj_t *screen)
{
    for (int i = 0; i < 4; ++i) {
        lv_area_t bounds = {.x1 = 0, .y1 = 146 + offset_y};
        digits[i] = flip_digit_create(screen, &bounds);
    }
    clock_ui_rect(screen, 558, 242, 29, 40, 0xFF6A2E);
    clock_ui_rect(screen, 558, 371, 29, 40, 0xFF6A2E);
    for (int i = 0; i < 60; ++i) {
        int h = i % 5 == 0 ? 20 : 11;
        ticks[i] = clock_ui_rect(screen, 56 + i * 864 / 60, 548 - h, 3, h, 0x29292B);
        lv_obj_set_style_radius(ticks[i], 1, 0);
    }
    seconds_label = label(screen, 945, 524, 0xFF6A2E);
    lv_label_set_text(seconds_label, "--");
}
static void header_init(lv_obj_t *screen)
{
    weekday_label = label(screen, 56, 44, 0xECE8E0);
    lv_obj_set_style_text_letter_space(weekday_label, 4, 0);
    date_label = label(screen, 173, 44, 0x7C7A76);
    lv_obj_set_style_text_letter_space(date_label, 4, 0);
    weather_label = label(screen, 700, 44, 0x7C7A76);
    for (int i = 0; i < 3; ++i)
        signal_bars[i] = clock_ui_rect(screen, 950 + i * 7, 58 - i * 5, 4, 7 + i * 5, 0x29292B);
}
void clock_ui_init(int width, int height, const clock_ui_options_t *options)
{
    offset_x = (width - 1024) / 2;
    offset_y = (height - 600) / 2;
    face = options->face;
    lv_obj_t *screen = lv_scr_act();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x0B0B0C), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    switch (face) {
    case CLOCK_UI_ANALOG: analog_init(screen); break;
    case CLOCK_UI_CALENDAR: calendar_face_init(screen, options->latitude, options->longitude); break;
    case CLOCK_UI_POSTER: poster_face_init(screen); break;
    case CLOCK_UI_TERMINAL: terminal_face_init(screen); break;
    default: digital_init(screen); break;
    }
    if (has_header()) header_init(screen);
    clock_ui_status_update(0, NULL, -127);
}
void clock_ui_status_update(int temperature, const char *condition, int rssi)
{
    if (face == CLOCK_UI_CALENDAR) { calendar_face_status(temperature, condition); return; }
    if (face == CLOCK_UI_TERMINAL) { terminal_face_status(temperature, condition); return; }
    char value[80];
    if (condition != NULL) snprintf(value, sizeof(value), "%d° %s", temperature, condition);
    else snprintf(value, sizeof(value), "--°");
    if (strcmp(lv_label_get_text(weather_label), value) != 0) {
        lv_label_set_text(weather_label, value);
        lv_obj_align(weather_label, LV_ALIGN_TOP_RIGHT, -92 + offset_x, 44 + offset_y);
    }
    int level = rssi <= -127 ? 0 : rssi < -75 ? 1 : rssi < -60 ? 2 : 3;
    for (int i = 0; i < 3; ++i)
        lv_obj_set_style_bg_color(signal_bars[i], lv_color_hex(i < level ? 0x7C7A76 : 0x29292B), 0);
}
void clock_ui_update(const struct tm *local_time, bool valid, bool format_24h, const char *locale)
{
    char value[5] = "----", date[96] = "";
    int second = valid ? local_time->tm_sec : -1;
    if (valid) {
        int hour = local_time->tm_hour;
        if (!format_24h) { hour %= 12; if (hour == 0) hour = 12; }
        value[0] = '0' + hour / 10; value[1] = '0' + hour % 10;
        value[2] = '0' + local_time->tm_min / 10; value[3] = '0' + local_time->tm_min % 10;
        int language = clock_lang_from_locale(locale);
        snprintf(date, sizeof(date), "%s %d %s", clock_ui_weekdays[language][local_time->tm_wday],
                 local_time->tm_mday, months[language][local_time->tm_mon]);
        if (has_header() && strcmp(date, previous_date) != 0) {
            lv_label_set_text(weekday_label, clock_ui_weekdays[language][local_time->tm_wday]);
            char day[32];
            snprintf(day, sizeof(day), "%d %s", local_time->tm_mday, months[language][local_time->tm_mon]);
            lv_label_set_text(date_label, day);
            lv_obj_align_to(date_label, weekday_label, LV_ALIGN_OUT_RIGHT_MID, 24, 0);
        }
    } else if (previously_valid && has_header()) {
        lv_label_set_text(weekday_label, ""); lv_label_set_text(date_label, "");
    }
    clock_lang_t lang = clock_lang_from_locale(locale);
    if (face == CLOCK_UI_CALENDAR) calendar_face_update(local_time, valid, lang);
    if (face == CLOCK_UI_POSTER) poster_face_update(local_time, valid, lang);
    if (face == CLOCK_UI_TERMINAL) terminal_face_update(local_time, valid, lang);
    if (face == CLOCK_UI_DIGITAL) {
        int x = 530 - flip_digit_width(value[0]) - flip_digit_width(value[1]);
        for (int i = 0; i < 4; ++i) {
            if (i == 2) x = 613;
            flip_digit_position(digits[i], x + offset_x, 146 + offset_y);
            flip_digit_set(digits[i], value[i], valid && previously_valid && i < 2);
            x += flip_digit_width(value[i]) + (i == 2 ? 13 : 0);
        }
    }
    long hand_time = valid ? (local_time->tm_hour % 12) * 3600L + local_time->tm_min * 60L + second : -1;
    if (face == CLOCK_UI_ANALOG && hand_time != previous_hand_time) {
        analog_update(local_time, valid);
        previous_hand_time = hand_time;
    }
    if (face == CLOCK_UI_DIGITAL && second != previous_second) {
        char text[4] = "--";
        if (valid) snprintf(text, sizeof(text), "%02d", second);
        lv_label_set_text(seconds_label, text);
        for (int i = 0; i < 60; ++i)
            if ((i < previous_second) != (i < second))
                lv_obj_set_style_bg_color(ticks[i], lv_color_hex(i < second ? 0xFF6A2E : 0x29292B), 0);
        previous_second = second;
    }
    memcpy(previous_date, date, strlen(date) + 1);
    previously_valid = valid;
}
