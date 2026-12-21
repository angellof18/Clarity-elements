#include <Eet.h>
#include <stdlib.h>

#include "elements_catalog.h"

#define ELEMENTS_CATALOG_KEY "places"

typedef struct
{
   Eet_Data_Descriptor *place;
   Eet_Data_Descriptor *country;
   Eet_Data_Descriptor *catalog;
} Elements_Catalog_Descriptors;

static bool
_descriptors_init(Elements_Catalog_Descriptors *descriptors)
{
   Eet_Data_Descriptor_Class klass;

   if (!EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Elements_Catalog_Place)) return false;
   descriptors->place = eet_data_descriptor_stream_new(&klass);
   if (!descriptors->place) return false;
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "name", name, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "region", region, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "timezone", timezone, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "latitude", latitude, EET_T_DOUBLE);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "longitude", longitude, EET_T_DOUBLE);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->place, Elements_Catalog_Place, "population", population, EET_T_INT);

   if (!EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Elements_Catalog_Country)) return false;
   descriptors->country = eet_data_descriptor_stream_new(&klass);
   if (!descriptors->country) return false;
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptors->country, Elements_Catalog_Country, "name", name, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_VAR_ARRAY(descriptors->country, Elements_Catalog_Country, "places",
                                     places, descriptors->place);

   if (!EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Elements_Catalog)) return false;
   descriptors->catalog = eet_data_descriptor_stream_new(&klass);
   if (!descriptors->catalog) return false;
   EET_DATA_DESCRIPTOR_ADD_VAR_ARRAY(descriptors->catalog, Elements_Catalog, "countries",
                                     countries, descriptors->country);
   return true;
}

static void
_descriptors_shutdown(Elements_Catalog_Descriptors *descriptors)
{
   if (descriptors->catalog) eet_data_descriptor_free(descriptors->catalog);
   if (descriptors->country) eet_data_descriptor_free(descriptors->country);
   if (descriptors->place) eet_data_descriptor_free(descriptors->place);
}

Elements_Catalog *
elements_catalog_read(const char *path)
{
   Elements_Catalog_Descriptors descriptors = { 0 };
   Elements_Catalog *catalog = NULL;
   Eet_File *file = eet_open(path, EET_FILE_MODE_READ);
   void *encoded;
   int size;

   if (!file) return NULL;
   encoded = eet_read(file, ELEMENTS_CATALOG_KEY, &size);
   if (encoded && _descriptors_init(&descriptors))
     catalog = eet_data_descriptor_decode(descriptors.catalog, encoded, size);
   free(encoded);
   _descriptors_shutdown(&descriptors);
   eet_close(file);
   return catalog;
}

bool
elements_catalog_write(const char *path, const Elements_Catalog *catalog)
{
   Elements_Catalog_Descriptors descriptors = { 0 };
   Eet_File *file = eet_open(path, EET_FILE_MODE_WRITE);
   void *encoded = NULL;
   int size;
   bool written = false;

   if (!file) return false;
   if (_descriptors_init(&descriptors))
     encoded = eet_data_descriptor_encode(descriptors.catalog, catalog, &size);
   if (encoded)
     written = eet_write(file, ELEMENTS_CATALOG_KEY, encoded, size, EET_COMPRESSION_VERYFAST) > 0;
   free(encoded);
   _descriptors_shutdown(&descriptors);
   if (eet_close(file) != EET_ERROR_NONE) written = false;
   return written;
}

void
elements_catalog_free(Elements_Catalog *catalog)
{
   if (!catalog) return;
   for (int i = 0; i < catalog->countries_count; i++)
     {
        Elements_Catalog_Country *country = &catalog->countries[i];

        for (int j = 0; j < country->places_count; j++)
          {
             Elements_Catalog_Place *place = &country->places[j];

             eina_stringshare_del(place->name);
             eina_stringshare_del(place->region);
             eina_stringshare_del(place->timezone);
          }
        free(country->places);
        eina_stringshare_del(country->name);
     }
   free(catalog->countries);
   free(catalog);
}
