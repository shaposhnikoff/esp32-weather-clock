#include "clock_sun.h"

#include <math.h>

static const double rad = 3.14159265358979323846 / 180.0;

static double wrap(double value, double range)
{
    value = fmod(value, range);
    return value < 0 ? value + range : value;
}

static int day_of_year(int year, int month, int day)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return before[month - 1] + day + (leap && month > 2 ? 1 : 0);
}

/* "Almanac for Computers" sunrise equation; returns UTC hours or NAN. */
static double event_utc(int n, double latitude, double longitude, bool rising)
{
    double lng_hour = longitude / 15.0;
    double t = n + ((rising ? 6.0 : 18.0) - lng_hour) / 24.0;
    double m = 0.9856 * t - 3.289;
    double l = wrap(m + 1.916 * sin(m * rad) + 0.020 * sin(2 * m * rad) + 282.634, 360.0);
    double ra = wrap(atan(0.91764 * tan(l * rad)) / rad, 360.0);
    ra = (ra + floor(l / 90.0) * 90.0 - floor(ra / 90.0) * 90.0) / 15.0;
    double sin_dec = 0.39782 * sin(l * rad), cos_dec = cos(asin(sin_dec));
    double cos_h = (cos(90.833 * rad) - sin_dec * sin(latitude * rad)) / (cos_dec * cos(latitude * rad));
    if (cos_h > 1.0 || cos_h < -1.0) return NAN;
    double h = (rising ? 360.0 - acos(cos_h) / rad : acos(cos_h) / rad) / 15.0;
    return wrap(h + ra - 0.06571 * t - 6.622 - lng_hour, 24.0);
}

bool clock_sun_times(int year, int month, int day, double latitude, double longitude,
                     int utc_offset_minutes, int *sunrise, int *sunset)
{
    int n = day_of_year(year, month, day);
    double rise = event_utc(n, latitude, longitude, true);
    double set = event_utc(n, latitude, longitude, false);
    if (isnan(rise) || isnan(set)) return false;
    *sunrise = (int)wrap(lround(rise * 60.0) + utc_offset_minutes, 1440.0);
    *sunset = (int)wrap(lround(set * 60.0) + utc_offset_minutes, 1440.0);
    return true;
}
