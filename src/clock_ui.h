#pragma once

#include <stdbool.h>
#include <time.h>

typedef enum {
    CLOCK_UI_DIGITAL = 0,
    CLOCK_UI_ANALOG = 1,
    CLOCK_UI_CALENDAR = 2,
    CLOCK_UI_POSTER = 3,
    CLOCK_UI_TERMINAL = 4,
} clock_ui_face_t;

typedef struct {
    clock_ui_face_t face;
    double latitude;  /* used by the calendar face for sunrise and sunset */
    double longitude;
} clock_ui_options_t;

void clock_ui_init(int width, int height, const clock_ui_options_t *options);
void clock_ui_status_update(int temperature, const char *condition, int rssi);
void clock_ui_update(const struct tm *local_time, bool valid, bool format_24h, const char *locale);
