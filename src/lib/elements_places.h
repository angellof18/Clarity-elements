#ifndef ELEMENTS_PLACES_H
#define ELEMENTS_PLACES_H

#include <stdbool.h>
#include <stddef.h>

#define ELEMENTS_PLACES_LIMIT 50

typedef struct
{
   char name[256];
   double latitude;
   double longitude;
   char timezone[80];
} Elements_Place;

size_t elements_places_search(const char *query, Elements_Place results[ELEMENTS_PLACES_LIMIT]);
bool elements_place_coordinates_parse(const char *text, Elements_Place *place);
void elements_place_timezone_resolve(Elements_Place *place);
bool elements_place_coordinates_valid(double latitude, double longitude);
void elements_places_shutdown(void);

#endif
