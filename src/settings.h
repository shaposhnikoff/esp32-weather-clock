#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char ssid[33];
    char password[65];
    bool format_24h;
    char locale[8];
    int brightness;
    int face;
    double latitude;
    double longitude;
} clock_settings_t;

enum { SETTINGS_BLOB_SIZE = 4096 };

/* Reads the block written by the web flasher (web/settings.js):
 * "CLOCKCF1", JSON length and CRC-32 as little-endian uint32, then the JSON. */
bool settings_parse(const uint8_t *blob, size_t size, clock_settings_t *result);
/* Settings compiled in from TOML, or for a web build the block in flash.
 * NULL when a web build has no valid block. */
const clock_settings_t *settings_load(void);
