#include "settings.h"

#include "clock_config.h"
#include "esp_log.h"

static const char *TAG = "settings";

#if CLOCK_WEB_BUILD
#include "esp_partition.h"

const clock_settings_t *settings_load(void)
{
    static clock_settings_t settings;
    static uint8_t blob[SETTINGS_BLOB_SIZE];
    const esp_partition_t *partition =
        esp_partition_find_first((esp_partition_type_t)0x40, (esp_partition_subtype_t)0, "config");
    if (partition == NULL || esp_partition_read(partition, 0, blob, sizeof(blob)) != ESP_OK ||
        !settings_parse(blob, sizeof(blob), &settings)) {
        ESP_LOGW(TAG, "No valid settings in flash; write them with the web flasher");
        return NULL;
    }
    ESP_LOGI(TAG, "Settings loaded from flash");
    return &settings;
}
#else
const clock_settings_t *settings_load(void)
{
    static const clock_settings_t settings = {
        .ssid = CLOCK_WIFI_SSID,
        .password = CLOCK_WIFI_PASSWORD,
        .format_24h = CLOCK_FORMAT_24H,
        .locale = CLOCK_LOCALE,
        .brightness = CLOCK_BRIGHTNESS,
        .face = CLOCK_FACE,
        .latitude = CLOCK_WEATHER_LATITUDE,
        .longitude = CLOCK_WEATHER_LONGITUDE,
    };
    ESP_LOGI(TAG, "Settings compiled in from TOML");
    return &settings;
}
#endif
