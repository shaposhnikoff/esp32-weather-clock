#pragma once

#include <stdbool.h>

/* Sunrise and sunset for a local calendar date, in minutes after local
 * midnight, using the standard 90.833 degree zenith. Returns false when the
 * sun does not rise or does not set on that date. Accuracy is about two
 * minutes at mid latitudes, which is enough for a clock face. */
bool clock_sun_times(int year, int month, int day, double latitude, double longitude,
                     int utc_offset_minutes, int *sunrise, int *sunset);
