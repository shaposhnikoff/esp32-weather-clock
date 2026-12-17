#pragma once
/* Shared by clock_ui.c and the text faces in clock_faces.c. */

#include <stdbool.h>
#include <time.h>

#include "clock_words.h"
#include "lvgl.h"

#define CLOCK_COLOR_BG 0x0B0B0C
#define CLOCK_COLOR_FG 0xECE8E0
#define CLOCK_COLOR_ACCENT 0xFF6A2E
#define CLOCK_COLOR_DIM 0x7C7A76
#define CLOCK_COLOR_OFF 0x29292B

/* Positions are in the 1024 x 600 design space; the panel offset is added. */
lv_obj_t *clock_ui_rect(lv_obj_t *parent, int x, int y, int width, int height, unsigned color);
lv_obj_t *clock_ui_text(lv_obj_t *parent, int x, int y, const lv_font_t *font, unsigned color);
void clock_ui_place(lv_obj_t *object, int x, int y);
/* Sets the text only when it differs, so unchanged frames cause no redraw. */
void clock_ui_set_text(lv_obj_t *label, const char *text);
int clock_ui_text_width(const char *text, const lv_font_t *font, int letter_space);
/* Local time minus UTC, in minutes, for the moment local_time describes. */
int clock_ui_utc_offset(const struct tm *local_time);
extern const char *const clock_ui_weekdays[3][7];

void calendar_face_init(lv_obj_t *screen, double latitude, double longitude);
void calendar_face_update(const struct tm *local_time, bool valid, clock_lang_t lang);
void calendar_face_status(int temperature, const char *condition);

void poster_face_init(lv_obj_t *screen);
void poster_face_update(const struct tm *local_time, bool valid, clock_lang_t lang);

void terminal_face_init(lv_obj_t *screen);
void terminal_face_update(const struct tm *local_time, bool valid, clock_lang_t lang);
void terminal_face_status(int temperature, const char *condition);
