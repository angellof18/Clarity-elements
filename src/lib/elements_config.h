#ifndef ELEMENTS_CONFIG_H
#define ELEMENTS_CONFIG_H

#include "elements_places.h"

typedef enum
{
   ELEMENTS_UNITS_CELSIUS,
   ELEMENTS_UNITS_FAHRENHEIT
} Elements_Units;

typedef struct
{
   int theme;
   bool weather_effects;
   Elements_Units units;
   int window_width;
   int window_height;
} Elements_Preferences;

bool elements_config_load_or_create(Elements_Place *place, Elements_Preferences *preferences);
bool elements_config_save(const Elements_Place *place, const Elements_Preferences *preferences);

#endif
