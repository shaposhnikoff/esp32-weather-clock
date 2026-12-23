#include "settings.h"

#include <string.h>

#include "cJSON.h"

enum { HEADER_SIZE = 16 };

static const char *const FACES[] = {"digital", "analog", "calendar", "poster", "terminal"};

static uint32_t read_u32(const uint8_t *data)
{
    return data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

static uint32_t crc32(const uint8_t *data, size_t size)
{
    uint32_t crc = UINT32_MAX;
    while (size-- > 0) {
        crc ^= *data++;
        for (int bit = 0; bit < 8; ++bit) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
        }
    }
    return ~crc;
}

static bool text(const cJSON *root, const char *name, char *value, size_t size, size_t minimum)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, name);
    if (!cJSON_IsString(item)) {
        return false;
    }
    size_t length = strlen(item->valuestring);
    if (length < minimum || length >= size) {
        return false;
    }
    memcpy(value, item->valuestring, length + 1);
    return true;
}

static bool integer(const cJSON *root, const char *name, int minimum, int maximum, int *value)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, name);
    if (!cJSON_IsNumber(item) || !(item->valuedouble >= minimum && item->valuedouble <= maximum) ||
        (int)item->valuedouble != item->valuedouble) {
        return false;
    }
    *value = (int)item->valuedouble;
    return true;
}

static bool number(const cJSON *root, const char *name, double minimum, double maximum,
                   double *value)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, name);
    if (!cJSON_IsNumber(item) || !(item->valuedouble >= minimum && item->valuedouble <= maximum)) {
        return false;
    }
    *value = item->valuedouble;
    return true;
}

static bool parse_json(const cJSON *root, clock_settings_t *out)
{
    char format[8];
    char face[16];
    if (!text(root, "ssid", out->ssid, sizeof(out->ssid), 1) ||
        !text(root, "password", out->password, sizeof(out->password), 0) ||
        !text(root, "format", format, sizeof(format), 1) ||
        !text(root, "locale", out->locale, sizeof(out->locale), 1) ||
        !text(root, "face", face, sizeof(face), 1)) {
        return false;
    }
    out->format_24h = strcmp(format, "24h") == 0;
    if (!out->format_24h && strcmp(format, "12h") != 0) {
        return false;
    }
    if (strcmp(out->locale, "ru_RU") != 0 && strcmp(out->locale, "uk_UA") != 0 &&
        strcmp(out->locale, "en_US") != 0) {
        return false;
    }
    out->face = -1;
    for (size_t i = 0; i < sizeof(FACES) / sizeof(FACES[0]); ++i) {
        if (strcmp(face, FACES[i]) == 0) {
            out->face = (int)i;
        }
    }
    return out->face >= 0 && integer(root, "brightness", 0, 100, &out->brightness) &&
        number(root, "latitude", -90, 90, &out->latitude) &&
        number(root, "longitude", -180, 180, &out->longitude);
}

bool settings_parse(const uint8_t *blob, size_t size, clock_settings_t *result)
{
    if (size < HEADER_SIZE || memcmp(blob, "CLOCKCF1", 8) != 0) {
        return false;
    }
    size_t length = read_u32(blob + 8);
    if (length > size - HEADER_SIZE || crc32(blob + HEADER_SIZE, length) != read_u32(blob + 12)) {
        return false;
    }
    cJSON *root = cJSON_ParseWithLength((const char *)blob + HEADER_SIZE, length);
    clock_settings_t settings = {0};
    bool valid = parse_json(root, &settings);
    cJSON_Delete(root);
    if (valid) {
        *result = settings;
    }
    return valid;
}
