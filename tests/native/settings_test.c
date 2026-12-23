#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"

int main(int count, char **arguments)
{
    assert(count == 2);
    static uint8_t blob[SETTINGS_BLOB_SIZE], broken[SETTINGS_BLOB_SIZE];
    FILE *file = fopen(arguments[1], "rb");
    assert(file != NULL && fread(blob, 1, sizeof(blob), file) == sizeof(blob));
    fclose(file);

    clock_settings_t settings = {0};
    assert(settings_parse(blob, sizeof(blob), &settings));
    assert(strcmp(settings.ssid, "Дача 2") == 0 && strcmp(settings.password, "correct horse") == 0);
    assert(settings.format_24h && strcmp(settings.locale, "ru_RU") == 0);
    assert(settings.brightness == 80 && settings.face == 0);
    assert(fabs(settings.latitude - 50.45) < 1e-9 && fabs(settings.longitude - 30.523) < 1e-9);
    puts("PASS: the firmware reads the block written by the web page");

    settings.brightness = 7;
    memset(broken, 0xFF, sizeof(broken));
    assert(!settings_parse(broken, sizeof(broken), &settings));
    memcpy(broken, blob, sizeof(blob));
    broken[30] ^= 1;
    assert(!settings_parse(broken, sizeof(broken), &settings));
    memcpy(broken, blob, sizeof(blob));
    memset(broken + 8, 0xFF, 4);
    assert(!settings_parse(broken, sizeof(broken), &settings));
    assert(!settings_parse(blob, 15, &settings) && settings.brightness == 7);
    puts("PASS: empty, damaged and truncated blocks are rejected");
    return 0;
}
