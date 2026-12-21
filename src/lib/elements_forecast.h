#ifndef ELEMENTS_FORECAST_H
#define ELEMENTS_FORECAST_H

#include <unicode/ucal.h>
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#include "elements_places.h"

#define ELEMENTS_FORECAST_DAYS 5
#define ELEMENTS_FORECAST_HOURS 24

typedef enum
{
   ELEMENTS_WEATHER_UNKNOWN,
   ELEMENTS_WEATHER_CLEAR,
   ELEMENTS_WEATHER_PARTLY_CLOUDY,
   ELEMENTS_WEATHER_CLOUDY,
   ELEMENTS_WEATHER_FOG,
   ELEMENTS_WEATHER_RAIN,
   ELEMENTS_WEATHER_SLEET,
   ELEMENTS_WEATHER_SNOW,
   ELEMENTS_WEATHER_THUNDER
} Elements_Weather;

typedef struct
{
   time_t time;
   double temperature;
   Elements_Weather weather;
   bool night;
} Elements_Conditions;

typedef struct
{
   Elements_Conditions representative;
   double low;
   double high;
} Elements_Forecast_Day;

typedef struct
{
   Elements_Conditions current;
   Elements_Forecast_Day today;
   bool have_today;
   Elements_Conditions hours[ELEMENTS_FORECAST_HOURS];
   size_t hour_count;
   Elements_Forecast_Day days[ELEMENTS_FORECAST_DAYS];
   size_t day_count;
   double humidity;
   double wind;
   double pressure;
} Elements_Forecast;

UCalendar *elements_forecast_zone_open(const char *name);
bool elements_forecast_local_time(UCalendar *zone, time_t timestamp, struct tm *local);
bool elements_forecast_parse(const char *json, const Elements_Place *place,
                             time_t now,
                             Elements_Forecast *forecast);

#endif
