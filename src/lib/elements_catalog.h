#ifndef ELEMENTS_CATALOG_H
#define ELEMENTS_CATALOG_H

#include <stdbool.h>

typedef struct
{
   const char *name;
   const char *region;
   const char *timezone;
   double latitude;
   double longitude;
   int population;
} Elements_Catalog_Place;

typedef struct
{
   const char *name;
   Elements_Catalog_Place *places;
   int places_count;
} Elements_Catalog_Country;

typedef struct
{
   Elements_Catalog_Country *countries;
   int countries_count;
} Elements_Catalog;

Elements_Catalog *elements_catalog_read(const char *path);
bool elements_catalog_write(const char *path, const Elements_Catalog *catalog);
void elements_catalog_free(Elements_Catalog *catalog);

#endif
