#define _GNU_SOURCE

#include <json-c/json.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/ustring.h>

#include "elements_forecast.h"

static double
_number_get(json_object *object, const char *key)
{
   json_object *value = json_object_object_get(object, key);
   enum json_type type = json_object_get_type(value);

   if (type == json_type_double || type == json_type_int)
     return json_object_get_double(value);
   return NAN;
}

static bool
_sun_below_horizon(const struct tm *utc, const Elements_Place *place)
{
   int year = utc->tm_year + 1900;
   double minutes = utc->tm_hour * 60 + utc->tm_min;
   double year_length = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366.0 : 365.0;
   double angle = 2 * M_PI / year_length *
                  (utc->tm_yday + (minutes / 60.0 - 12) / 24.0);
   double equation = 229.18 * (0.000075 + 0.001868 * cos(angle) - 0.032077 * sin(angle) -
                               0.014615 * cos(2 * angle) - 0.040849 * sin(2 * angle));
   double declination = 0.006918 - 0.399912 * cos(angle) + 0.070257 * sin(angle) -
                        0.006758 * cos(2 * angle) + 0.000907 * sin(2 * angle) -
                        0.002697 * cos(3 * angle) + 0.001480 * sin(3 * angle);
   double hour_angle = ((minutes + equation + 4 * place->longitude) / 4 - 180) * M_PI / 180;
   double latitude = place->latitude * M_PI / 180;
   double elevation_sine = sin(latitude) * sin(declination) +
                           cos(latitude) * cos(declination) * cos(hour_angle);

   /* The NOAA sunrise threshold accounts for refraction and the solar disc. */
   return elevation_sine < sin(-0.833 * M_PI / 180);
}

static Elements_Weather
_weather_get(json_object *data, const struct tm *utc, const Elements_Place *place,
             bool *night)
{
   static const char *periods[] = { "next_1_hours", "next_6_hours", "next_12_hours" };
   const char *code = NULL;
   size_t period_index = 0;

   for (; period_index < sizeof(periods) / sizeof(periods[0]); period_index++)
     {
        json_object *period = json_object_object_get(data, periods[period_index]);
        json_object *summary = json_object_object_get(period, "summary");
        json_object *symbol = json_object_object_get(summary, "symbol_code");

        if (!json_object_is_type(symbol, json_type_string)) continue;
        code = json_object_get_string(symbol);
        if (code && *code) break;
     }

   if (code && period_index == 0 && strstr(code, "_day"))
     *night = false;
   else if (code && period_index == 0 &&
            (strstr(code, "_night") || strstr(code, "_polartwilight")))
     *night = true;
   else
     *night = _sun_below_horizon(utc, place);
   if (!code) return ELEMENTS_WEATHER_UNKNOWN;
   if (strstr(code, "thunder")) return ELEMENTS_WEATHER_THUNDER;
   if (strstr(code, "sleet")) return ELEMENTS_WEATHER_SLEET;
   if (strstr(code, "snow")) return ELEMENTS_WEATHER_SNOW;
   if (strstr(code, "rain")) return ELEMENTS_WEATHER_RAIN;
   if (!strncmp(code, "clearsky", 8))
     return ELEMENTS_WEATHER_CLEAR;
   if (!strncmp(code, "fair", 4) || !strncmp(code, "partlycloudy", 12))
     return ELEMENTS_WEATHER_PARTLY_CLOUDY;
   if (!strcmp(code, "cloudy")) return ELEMENTS_WEATHER_CLOUDY;
   if (!strcmp(code, "fog")) return ELEMENTS_WEATHER_FOG;
   return ELEMENTS_WEATHER_UNKNOWN;
}

UCalendar *
elements_forecast_zone_open(const char *name)
{
   UChar identifier[128];
   UErrorCode status = U_ZERO_ERROR;
   UBool system_id = false;

   u_strFromUTF8(identifier, 128, NULL, name, -1, &status);
   if (U_SUCCESS(status))
     {
        UChar canonical[128];
        ucal_getCanonicalTimeZoneID(identifier, -1, canonical, 128, &system_id, &status);
     }
   if (U_FAILURE(status) || !system_id)
     u_uastrcpy(identifier, "UTC");

   status = U_ZERO_ERROR;
   return ucal_open(identifier, -1, "en_US", UCAL_GREGORIAN, &status);
}

bool
elements_forecast_local_time(UCalendar *zone, time_t timestamp, struct tm *local)
{
   UErrorCode status = U_ZERO_ERROR;
   int32_t offset;

   if (!zone) return gmtime_r(&timestamp, local) != NULL;
   ucal_setMillis(zone, (UDate) timestamp * 1000, &status);
   offset = ucal_get(zone, UCAL_ZONE_OFFSET, &status) +
            ucal_get(zone, UCAL_DST_OFFSET, &status);
   if (U_FAILURE(status)) return false;

   time_t shifted;
   if (__builtin_add_overflow(timestamp, offset / 1000, &shifted) ||
       !gmtime_r(&shifted, local)) return false;
   local->tm_isdst = ucal_inDaylightTime(zone, &status);
   local->tm_gmtoff = offset / 1000;
   return U_SUCCESS(status);
}

static bool
_timestamp_parse(const char *stamp, time_t *timestamp, struct tm *utc)
{
   struct tm parsed = { 0 };
   const char *end = strptime(stamp, "%Y-%m-%dT%H:%M:%S", &parsed);
   int offset = 0;

   if (!end) return false;
   if (*end == '.' || *end == ',')
     {
        size_t digits = strspn(++end, "0123456789");
        if (!digits) return false;
        end += digits;
     }
   if (*end == 'Z')
     end++;
   else if (*end == '+' || *end == '-')
     {
        struct tm zone = { 0 };
        end = strptime(end, "%z", &zone);
        if (!end) return false;
        offset = zone.tm_gmtoff;
     }
   else return false;
   if (*end) return false;

   struct tm original = parsed;
   time_t wall = timegm(&parsed);
   if (parsed.tm_year != original.tm_year || parsed.tm_mon != original.tm_mon ||
       parsed.tm_mday != original.tm_mday || parsed.tm_hour != original.tm_hour ||
       parsed.tm_min != original.tm_min || parsed.tm_sec != original.tm_sec)
     return false;
   return !__builtin_sub_overflow(wall, offset, timestamp) &&
          gmtime_r(timestamp, utc) != NULL;
}

static int
_day_key(const struct tm *local)
{
   return local->tm_year * 366 + local->tm_yday;
}

static void
_range_add(Elements_Forecast_Day *day, const Elements_Conditions *conditions, bool first)
{
   if (first)
     {
        day->low = conditions->temperature;
        day->high = conditions->temperature;
     }
   else
     {
        if (conditions->temperature < day->low) day->low = conditions->temperature;
        if (conditions->temperature > day->high) day->high = conditions->temperature;
     }
}

bool
elements_forecast_parse(const char *json, const Elements_Place *place,
                        time_t now,
                        Elements_Forecast *forecast)
{
   json_object *root = json_tokener_parse(json);
   json_object *properties = json_object_object_get(root, "properties");
   json_object *series = json_object_object_get(properties, "timeseries");
   Elements_Forecast parsed = { 0 };
   UCalendar *zone = elements_forecast_zone_open(place->timezone);
   struct tm local_now;
   bool have_current = false, have_sample = false;
   time_t last_sample = 0;
   int today, last_day = 0, best_distance = 0;

   if (!elements_forecast_local_time(zone, now, &local_now) || !json_object_is_type(series, json_type_array)) goto done;
   today = _day_key(&local_now);
   for (size_t i = 0; i < json_object_array_length(series); i++)
     {
        json_object *item = json_object_array_get_idx(series, i);
        json_object *data = json_object_object_get(item, "data");
        json_object *instant = json_object_object_get(data, "instant");
        json_object *details = json_object_object_get(instant, "details");
        const char *stamp = json_object_get_string(json_object_object_get(item, "time"));
        Elements_Conditions conditions;
        struct tm utc, local;
        int day, distance;

        conditions.temperature = _number_get(details, "air_temperature");
        if (!stamp || !isfinite(conditions.temperature)) continue;
        if (!_timestamp_parse(stamp, &conditions.time, &utc) ||
            !elements_forecast_local_time(zone, conditions.time, &local)) continue;
        day = _day_key(&local);
        distance = abs(local.tm_hour * 60 + local.tm_min - 12 * 60);
        if (day < today || (have_sample && conditions.time <= last_sample)) continue;
        have_sample = true;
        last_sample = conditions.time;
        conditions.weather = _weather_get(data, &utc, place, &conditions.night);

        if ((!have_current && conditions.time >= now) ||
            (conditions.time <= now && difftime(now, conditions.time) <= 90 * 60))
          {
             parsed.current = conditions;
             parsed.humidity = _number_get(details, "relative_humidity");
             parsed.wind = _number_get(details, "wind_speed");
             parsed.pressure = _number_get(details, "air_pressure_at_sea_level");
             have_current = true;
          }

        if (conditions.time >= now &&
            difftime(conditions.time, now) < ELEMENTS_FORECAST_HOURS * 3600 &&
            parsed.hour_count < ELEMENTS_FORECAST_HOURS)
          parsed.hours[parsed.hour_count++] = conditions;

        if (day == today)
          {
             _range_add(&parsed.today, &conditions, !parsed.have_today);
             parsed.have_today = true;
          }
        else
          {
             bool first = day != last_day;
             Elements_Forecast_Day *entry;

             if (first)
               {
                  if (parsed.day_count == ELEMENTS_FORECAST_DAYS) break;
                  parsed.day_count++;
                  last_day = day;
               }
             entry = &parsed.days[parsed.day_count - 1];
             _range_add(entry, &conditions, first);
             if (first || distance < best_distance)
               {
                  best_distance = distance;
                  entry->representative = conditions;
               }
          }
     }

done:
   if (zone) ucal_close(zone);
   json_object_put(root);
   if (have_current) *forecast = parsed;
   return have_current;
}
