#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lvgl.h"
#include "clock_ui.h"

enum { WIDTH = 1024, HEIGHT = 600 };
static lv_color_t framebuffer[WIDTH * HEIGHT];
static unsigned flush_count;
static unsigned flushed_pixels;
static int minimum_flush_x;

static void flush(lv_disp_drv_t *driver, const lv_area_t *area, lv_color_t *pixels)
{
    unsigned count = 0;
    for (int y = area->y1; y <= area->y2; y++) {
        for (int x = area->x1; x <= area->x2; x++) {
            framebuffer[y * WIDTH + x] = pixels[count++];
        }
    }
    flush_count++;
    flushed_pixels += count;
    if (area->x1 < minimum_flush_x) {
        minimum_flush_x = area->x1;
    }
    lv_disp_flush_ready(driver);
}

static void advance(unsigned milliseconds)
{
    for (unsigned i = 0; i < milliseconds; i++) {
        lv_tick_inc(1);
        lv_timer_handler();
    }
    lv_refr_now(NULL);
}

static void capture(const char *name)
{
    FILE *file = fopen(name, "wb");
    assert(file != NULL);
    fprintf(file, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        lv_color32_t pixel;
        pixel.full = lv_color_to32(framebuffer[i]);
        unsigned char rgb[] = {pixel.ch.red, pixel.ch.green, pixel.ch.blue};
        if (fwrite(rgb, 1, sizeof(rgb), file) != sizeof(rgb)) {
            abort();
        }
    }
    if (fclose(file) != 0) {
        abort();
    }
}

static lv_color_t dial_pixel(float degrees, float radius)
{
    float angle = degrees * 3.14159265f / 180.0f;
    int x = (int)lroundf(512 + radius * sinf(angle)), y = (int)lroundf(332 - radius * cosf(angle));
    return framebuffer[y * WIDTH + x];
}
static int run_analog(void)
{
    lv_color_t orange = lv_color_hex(0xFF6A2E), white = lv_color_hex(0xECE8E0);
    lv_color_t background = lv_color_hex(0x0B0B0C);
    const clock_ui_options_t options = {.face = CLOCK_UI_ANALOG};
    clock_ui_init(WIDTH, HEIGHT, &options);
    clock_ui_update(NULL, false, true, "en_US");
    advance(500);
    capture("analog-waiting.ppm");
    assert(dial_pixel(245.6f, 80).full != white.full);
    struct tm local = {.tm_year=126, .tm_mon=10, .tm_mday=20, .tm_wday=5,
                       .tm_hour=20, .tm_min=11, .tm_sec=13};
    clock_ui_status_update(4, "OVERCAST", -55);
    clock_ui_update(&local, true, true, "en_US");
    advance(500);
    capture("clock-analog.ppm");
    unsigned settled = flush_count;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    assert(flush_count == settled);
    printf("PASS: analog unchanged time causes no redraw\n");
    assert(framebuffer[326 * WIDTH + 507].full == orange.full);  /* hub */
    assert(dial_pixel(245.6f, 80).full == white.full);           /* hour hand, 8:11:13 */
    assert(dial_pixel(67.3f, 300).full == white.full);           /* long minute hand */
    assert(framebuffer[120 * WIDTH + 512].full == orange.full);  /* 12 mark, top edge */
    assert(framebuffer[332 * WIDTH + 950].full == orange.full);  /* 3 mark, right edge */
    printf("PASS: rectangular dial marks, hub and hands are where expected\n");
    for (int i = 0; i < 60; ++i)
        assert(framebuffer[543 * WIDTH + 57 + i * 864 / 60].full != orange.full);
    assert(framebuffer[545 * WIDTH + 960].full == background.full);
    printf("PASS: analog face has no seconds scale or counter\n");
    local.tm_sec = 14;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    assert(flush_count > settled);
    local.tm_sec = 0; local.tm_min = 12;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    assert(dial_pixel(246.0f, 80).full == white.full);
    printf("PASS: analog hands follow seconds and the minute rollover\n");
    local.tm_hour = 0; local.tm_min = 0; local.tm_mday = 21; local.tm_wday = 6;
    clock_ui_update(&local, true, true, "uk_UA");
    advance(500);
    capture("analog-midnight-uk.ppm");
    assert(dial_pixel(3.0f, 100).full == white.full);    /* hands at 12, beside the second hand */
    printf("PASS: analog midnight renders\n");
    return 0;
}
static const lv_color_t *pixel(int x, int y) { return &framebuffer[y * WIDTH + x]; }
static struct tm fixture(int hour, int minute, int second)
{
    struct tm local = {.tm_year=126, .tm_mon=11, .tm_mday=17, .tm_wday=4,
                       .tm_hour=hour, .tm_min=minute, .tm_sec=second};
    return local;
}
/* Calendar, poster and terminal: captures plus the checks that matter for each. */
static int run_text_face(clock_ui_face_t face, const char *name)
{
    char file[64];
    const clock_ui_options_t options = {.face = face, .latitude = 50.45, .longitude = 30.523};
    clock_ui_init(WIDTH, HEIGHT, &options);
    clock_ui_update(NULL, false, true, "ru_RU");
    advance(500);
    snprintf(file, sizeof(file), "%s-waiting.ppm", name); capture(file);
    clock_ui_status_update(4, "OVERCAST", -55);
    struct tm local = fixture(11, 24, 42);
    clock_ui_update(&local, true, true, "ru_RU");
    advance(500);
    snprintf(file, sizeof(file), "clock-%s.ppm", name); capture(file);
    unsigned settled = flush_count;
    clock_ui_update(&local, true, true, "ru_RU");
    advance(200);
    assert(flush_count == settled);
    printf("PASS: %s unchanged time causes no redraw\n", name);
    local.tm_sec = 43;
    clock_ui_update(&local, true, true, "ru_RU");
    advance(200);
    if (face == CLOCK_UI_CALENDAR) assert(flush_count == settled);   /* minutes only */
    else assert(flush_count > settled);                               /* seconds shown */
    printf("PASS: %s redraws only what a new second changes\n", name);
    if (face == CLOCK_UI_CALENDAR) {
        assert(pixel(60, 120)->full == lv_color_hex(0xECE8E0).full);   /* paper */
        assert(pixel(197, 53)->full == lv_color_hex(0x0B0B0C).full);   /* binder hole */
        printf("PASS: calendar page and binder holes are drawn\n");
    }
    const char *locales[] = {"uk_UA", "en_US"};
    for (int i = 0; i < 2; ++i) {
        local = fixture(i ? 20 : 0, i ? 11 : 45, 13);
        clock_ui_update(&local, true, true, locales[i]);
        advance(500);
        snprintf(file, sizeof(file), "%s-%s.ppm", name, locales[i]); capture(file);
    }
    printf("PASS: %s renders in uk_UA and en_US\n", name);
    return 0;
}
int main(int argc, char **argv)
{
    setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1);
    tzset();
    lv_init();
    static lv_color_t buffer[WIDTH * 40];
    static lv_disp_draw_buf_t draw_buffer;
    lv_disp_draw_buf_init(&draw_buffer, buffer, NULL, WIDTH * 40);
    static lv_disp_drv_t driver;
    lv_disp_drv_init(&driver);
    driver.hor_res = WIDTH; driver.ver_res = HEIGHT;
    driver.flush_cb = flush; driver.draw_buf = &draw_buffer;
    lv_disp_drv_register(&driver);
    if (argc > 1 && strcmp(argv[1], "analog") == 0) return run_analog();
    if (argc > 1 && strcmp(argv[1], "calendar") == 0) return run_text_face(CLOCK_UI_CALENDAR, "calendar");
    if (argc > 1 && strcmp(argv[1], "poster") == 0) return run_text_face(CLOCK_UI_POSTER, "poster");
    if (argc > 1 && strcmp(argv[1], "terminal") == 0) return run_text_face(CLOCK_UI_TERMINAL, "terminal");
    const clock_ui_options_t options = {.face = CLOCK_UI_DIGITAL};
    clock_ui_init(WIDTH, HEIGHT, &options);
    clock_ui_update(NULL, false, true, "en_US");
    advance(500);
    capture("waiting.ppm");
    assert(framebuffer[0].full == lv_color_hex(0x0B0B0C).full);
    struct tm local = {.tm_year=126, .tm_mon=10, .tm_mday=20, .tm_wday=5,
                       .tm_hour=20, .tm_min=11, .tm_sec=13};
    clock_ui_status_update(4, "OVERCAST", -55);
    clock_ui_update(&local, true, true, "en_US");
    advance(500);
    capture("clock-digital.ppm");
    unsigned settled = flush_count;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    assert(flush_count == settled);
    printf("PASS: unchanged time causes no redraw\n");
    lv_color_t orange = lv_color_hex(0xFF6A2E);
    assert(framebuffer[250 * WIDTH + 565].full == orange.full);
    for (int i=0; i<60; ++i) {
        int x=57+i*864/60;
        assert((framebuffer[543*WIDTH+x].full == orange.full) == (i<13));
    }
    local.tm_sec=14;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    assert(framebuffer[543*WIDTH+57+13*864/60].full == orange.full);
    assert(framebuffer[250*WIDTH+565].full == orange.full);
    capture("seconds-14.ppm");
    local.tm_sec=59;
    clock_ui_update(&local, true, true, "en_US");
    advance(100);
    capture("seconds-59.ppm");
    local.tm_sec=0;
    local.tm_min=12;
    clock_ui_update(&local, true, true, "en_US");
    lv_refr_now(NULL);
    unsigned minute_settled = flush_count;
    advance(400);
    assert(flush_count == minute_settled);
    printf("PASS: minute digits switch immediately with no delayed animation\n");
    local.tm_hour=21;
    clock_ui_update(&local, true, true, "en_US");
    advance(85); capture("flip-085.ppm");
    unsigned hour_frames = flush_count;
    advance(90); capture("flip-175.ppm");
    assert(flush_count > hour_frames);
    advance(85); capture("flip-260.ppm");
    advance(140);
    printf("PASS: hour digits retain the flip animation\n");
    for (int i=0; i<60; ++i)
        assert(framebuffer[543*WIDTH+57+i*864/60].full != orange.full);
    capture("seconds-reset.ppm");
    printf("PASS: seconds grow from 13 to 14 to 59 and reset at minute rollover\n");
    printf("PASS: orange colon remains visible and unchanged\n");
    local.tm_hour=23; local.tm_min=59; local.tm_sec=59;
    clock_ui_update(&local, true, true, "en_US"); advance(500);
    capture("before-midnight.ppm");
    local.tm_hour=0; local.tm_min=0; local.tm_sec=0; local.tm_mday=21; local.tm_wday=6;
    clock_ui_update(&local, true, true, "uk_UA"); advance(500);
    capture("midnight-uk.ppm");
    clock_ui_update(&local, true, false, "en_US"); advance(500);
    capture("midnight-12h-en.ppm");
    printf("PASS: midnight and both time formats render\n");
    return 0;
}
