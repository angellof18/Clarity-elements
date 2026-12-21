#include <Eet.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elements_catalog.h"

static bool
_fields_parse(char *line, char **fields, size_t count)
{
   char *out = line;
   size_t field = 1;
   bool quoted = false;

   fields[0] = out;
   for (char *in = line; *in; in++)
     {
        if (*in == '"')
          {
             if (quoted && in[1] == '"') *out++ = *in++;
             else quoted = !quoted;
          }
        else if (*in == ',' && !quoted)
          {
             if (field == count) return false;
             *out++ = '\0';
             fields[field++] = out;
          }
        else
          *out++ = *in;
     }
   *out = '\0';
   return field == count && !quoted;
}

static bool
_place_parse(char *line, Elements_Catalog_Place *place)
{
   char *fields[6], *end;
   long population;

   line[strcspn(line, "\r\n")] = '\0';
   if (!_fields_parse(line, fields, EINA_C_ARRAY_LENGTH(fields)) || !fields[0][0] ||
       !fields[4][0]) return false;

   place->latitude = strtod(fields[2], &end);
   if (end == fields[2] || *end || !isfinite(place->latitude) || fabs(place->latitude) > 90)
     return false;
   place->longitude = strtod(fields[3], &end);
   if (end == fields[3] || *end || !isfinite(place->longitude) || fabs(place->longitude) > 180)
     return false;
   errno = 0;
   population = strtol(fields[5], &end, 10);
   if (end == fields[5] || *end || errno || population < 0 || population > INT_MAX)
     return false;

   place->population = (int) population;
   place->name = eina_stringshare_add(fields[0]);
   place->region = eina_stringshare_add(fields[1]);
   place->timezone = eina_stringshare_add(fields[4]);
   return true;
}

static bool
_country_read(const char *path, Elements_Catalog_Country *country)
{
   FILE *file = fopen(path, "r");
   char *line = NULL;
   size_t capacity = 0;
   int allocated = 0;
   bool success = false;

   if (!file)
     {
        perror(path);
        return false;
     }
   while (getline(&line, &capacity, file) >= 0)
     {
        if (country->places_count == allocated)
          {
             int grown = allocated ? allocated * 2 : 32;
             Elements_Catalog_Place *places = realloc(country->places, grown * sizeof(*places));

             if (!places) goto done;
             country->places = places;
             allocated = grown;
          }
        if (!_place_parse(line, &country->places[country->places_count]))
          {
             fprintf(stderr, "%s line %d is invalid\n", path, country->places_count + 1);
             goto done;
          }
        country->places_count++;
     }
   success = !ferror(file);

done:
   free(line);
   fclose(file);
   return success;
}

static bool
_catalog_read(const char *directory, Elements_Catalog *catalog)
{
   char path[4096], *line = NULL;
   size_t capacity = 0;
   int allocated = 0;
   FILE *file;
   bool success = false;

   if (snprintf(path, sizeof(path), "%s/elements_countries.csv", directory) >= (int) sizeof(path))
     return false;
   file = fopen(path, "r");
   if (!file)
     {
        perror(path);
        return false;
     }

   while (getline(&line, &capacity, file) >= 0)
     {
        char *country;
        long id = strtol(line, &country, 10);
        Elements_Catalog_Country *entry;

        if (country == line || *country++ != ',' || id < 0) goto done;
        country[strcspn(country, "\r\n")] = '\0';
        if (!*country ||
            snprintf(path, sizeof(path), "%s/elements_%ld.csv", directory, id) >= (int) sizeof(path))
          goto done;
        if (catalog->countries_count == allocated)
          {
             int grown = allocated ? allocated * 2 : 32;
             Elements_Catalog_Country *countries = realloc(catalog->countries, grown * sizeof(*countries));

             if (!countries) goto done;
             catalog->countries = countries;
             allocated = grown;
          }
        entry = &catalog->countries[catalog->countries_count++];
        *entry = (Elements_Catalog_Country) { .name = eina_stringshare_add(country) };
        if (!_country_read(path, entry)) goto done;
     }
   success = !ferror(file) && catalog->countries_count > 0;

done:
   free(line);
   fclose(file);
   return success;
}

int
main(int argc, char **argv)
{
   Elements_Catalog *catalog;
   bool success;

   if (argc != 3)
     {
        fprintf(stderr, "Usage: %s CSV_DIRECTORY OUTPUT.eet\n", argv[0]);
        return 1;
     }
   if (eet_init() <= 0) return 1;
   catalog = calloc(1, sizeof(*catalog));
   success = catalog && _catalog_read(argv[1], catalog) && elements_catalog_write(argv[2], catalog);
   elements_catalog_free(catalog);
   eet_shutdown();
   if (!success) fprintf(stderr, "Could not compile the Elements place catalog\n");
   return success ? 0 : 1;
}
