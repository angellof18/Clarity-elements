#define _GNU_SOURCE

#include <ctype.h>
#include <Eina.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/uchar.h>
#include <unicode/unorm2.h>
#include <unicode/ustring.h>
#include <unicode/uscript.h>

#include "elements_build_config.h"
#include "elements_catalog.h"
#include "elements_places.h"

typedef struct
{
   Elements_Place place;
   int score;
   long population;
   const char *country;
} Elements_Place_Match;

bool
elements_place_coordinates_valid(double latitude, double longitude)
{
   return isfinite(latitude) && isfinite(longitude) &&
          fabs(latitude) <= 90 && fabs(longitude) <= 180;
}

bool
elements_place_coordinates_parse(const char *text, Elements_Place *place)
{
   locale_t ascii = newlocale(LC_NUMERIC_MASK, "C", (locale_t) 0);
   double latitude, longitude;
   const char *second;
   char *end;
   bool valid = false;

   if (!ascii) return false;
   latitude = strtod_l(text, &end, ascii);
   if (end == text) goto done;
   while (isspace((unsigned char) *end)) end++;
   if (*end != ',') goto done;
   second = end + 1;
   longitude = strtod_l(second, &end, ascii);
   if (end == second) goto done;
   while (isspace((unsigned char) *end)) end++;
   if (*end || !elements_place_coordinates_valid(latitude, longitude)) goto done;

   snprintf(place->name, sizeof(place->name), "%s", text);
   place->latitude = latitude;
   place->longitude = longitude;
   place->timezone[0] = '\0';
   valid = true;

done:
   freelocale(ascii);
   return valid;
}

static char *
_search_text_get(const char *text)
{
   UErrorCode status = U_ZERO_ERROR;
   const UNormalizer2 *nfd = unorm2_getNFDInstance(&status);
   int32_t length, folded_length, normalized_length, used = 0;
   UChar *input = NULL, *folded = NULL, *normalized = NULL;
   char *result = NULL;
   bool latin = false;

   if (U_FAILURE(status)) return NULL;
   u_strFromUTF8(NULL, 0, &length, text, -1, &status);
   if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) return NULL;
   status = U_ZERO_ERROR;
   input = malloc(((size_t) length + 1) * sizeof(*input));
   if (!input) goto done;
   u_strFromUTF8(input, length + 1, NULL, text, -1, &status);
   folded_length = u_strFoldCase(NULL, 0, input, length, U_FOLD_CASE_DEFAULT, &status);
   if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) goto done;
   status = U_ZERO_ERROR;
   folded = malloc(((size_t) folded_length + 1) * sizeof(*folded));
   if (!folded) goto done;
   u_strFoldCase(folded, folded_length + 1, input, length, U_FOLD_CASE_DEFAULT, &status);
   normalized_length = unorm2_normalize(nfd, folded, folded_length, NULL, 0, &status);
   if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) goto done;
   status = U_ZERO_ERROR;
   normalized = malloc(((size_t) normalized_length + 1) * sizeof(*normalized));
   if (!normalized) goto done;
   unorm2_normalize(nfd, folded, folded_length, normalized, normalized_length + 1, &status);
   if (U_FAILURE(status)) goto done;

   for (int32_t i = 0; i < normalized_length;)
     {
        UChar32 character;
        U16_NEXT(normalized, i, normalized_length, character);
        int8_t type = u_charType(character);

        if ((U_GET_GC_MASK(character) & (U_GC_L_MASK | U_GC_N_MASK)) != 0)
          {
             latin = u_getIntPropertyValue(character, UCHAR_SCRIPT) == USCRIPT_LATIN;
             U16_APPEND_UNSAFE(normalized, used, character);
          }
        else if (type == U_NON_SPACING_MARK || type == U_COMBINING_SPACING_MARK ||
                 type == U_ENCLOSING_MARK)
          {
             if (!latin) U16_APPEND_UNSAFE(normalized, used, character);
          }
        else if (used && normalized[used - 1] != ' ')
          normalized[used++] = ' ';
     }
   if (used && normalized[used - 1] == ' ') used--;

   u_strToUTF8(NULL, 0, &length, normalized, used, &status);
   if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) goto done;
   status = U_ZERO_ERROR;
   result = malloc((size_t) length + 1);
   if (result) u_strToUTF8(result, length + 1, NULL, normalized, used, &status);

done:
   free(normalized);
   free(folded);
   free(input);
   return result;
}

static bool
_word_matches(const char *text, const char *word, bool whole)
{
   const char *match = text;
   size_t length = strlen(word);

   if (!length) return false;
   while ((match = strstr(match, word)))
     {
        if ((match == text || match[-1] == ' ') &&
            (!whole || !match[length] || match[length] == ' ')) return true;
        match++;
     }
   return false;
}

static int
_place_score(const char *city, const char *region, const char *country,
             const char *query, char **words)
{
   size_t city_matches = 0;

   if (!strcmp(city, query)) return 4;
   if (!strncmp(city, query, strlen(query))) return 3;
   for (size_t i = 0; words[i]; i++)
     {
        if (_word_matches(city, words[i], false)) city_matches++;
        else if (!_word_matches(region, words[i], false) &&
                 !_word_matches(country, words[i], false)) return 0;
     }
   if (city_matches && _word_matches(query, city, true)) return 3;
   return city_matches ? 2 : 1;
}

static Elements_Catalog *catalog;

typedef bool (*Elements_Place_Row_Cb)(const Elements_Catalog_Place *place,
                                      const char *country, void *data);

static void
_catalog_each(Elements_Place_Row_Cb callback, void *data)
{
   if (!catalog) catalog = elements_catalog_read(ELEMENTS_BUILD_PLACES_FILE);
   if (!catalog) catalog = elements_catalog_read(ELEMENTS_PLACES_FILE);
   if (!catalog) return;

   for (int i = 0; i < catalog->countries_count; i++)
     {
        const Elements_Catalog_Country *country = &catalog->countries[i];

        for (int j = 0; j < country->places_count; j++)
          if (!callback(&country->places[j], country->name, data)) return;
     }
}

void
elements_places_shutdown(void)
{
   elements_catalog_free(catalog);
   catalog = NULL;
}

typedef struct
{
   const char *query;
   char **words;
   Eina_Inarray *matches;
   const char *country;
   char *country_search;
} Elements_Place_Search;

static bool
_place_search_row(const Elements_Catalog_Place *place, const char *country, void *data)
{
   Elements_Place_Search *search = data;
   Elements_Place_Match match;
   char *city, *region;

   if (search->country != country)
     {
        free(search->country_search);
        search->country = country;
        search->country_search = _search_text_get(country);
     }
   if (!search->country_search) return true;

   city = _search_text_get(place->name);
   region = _search_text_get(place->region);
   match.score = city && region ? _place_score(city, region, search->country_search,
                                                search->query, search->words) : 0;
   free(city);
   free(region);
   if (!match.score) return true;

   snprintf(match.place.name, sizeof(match.place.name), "%s%s%s, %s",
            place->name, *place->region ? ", " : "", place->region, country);
   snprintf(match.place.timezone, sizeof(match.place.timezone), "%s", place->timezone);
   match.place.latitude = place->latitude;
   match.place.longitude = place->longitude;
   match.population = place->population;
   match.country = search->country;
   return eina_inarray_push(search->matches, &match) >= 0;
}

static int
_match_compare(const void *first, const void *second)
{
   const Elements_Place_Match *a = first, *b = second;

   if (a->score != b->score) return b->score - a->score;
   if (a->population != b->population) return a->population > b->population ? -1 : 1;
   return strcmp(a->place.name, b->place.name);
}

size_t
elements_places_search(const char *query, Elements_Place results[ELEMENTS_PLACES_LIMIT])
{
   Elements_Place_Search search = { 0 };
   char *normalized = _search_text_get(query);
   size_t count = 0;
   const char *countries[ELEMENTS_PLACES_LIMIT];

   if (!normalized || eina_unicode_utf8_get_len(normalized) < 2) goto done;
   search.query = normalized;
   search.words = eina_str_split(normalized, " ", 0);
   search.matches = eina_inarray_new(sizeof(Elements_Place_Match), 0);
   if (!search.words || !search.matches) goto done;
   _catalog_each(_place_search_row, &search);
   eina_inarray_sort(search.matches, _match_compare);

   unsigned int match_count = eina_inarray_count(search.matches);
   for (unsigned int i = 0; i < match_count && count < ELEMENTS_PLACES_LIMIT; i++)
     {
        Elements_Place_Match *match = eina_inarray_nth(search.matches, i);
        unsigned int occurrences = 0;

        for (size_t j = 0; j < count; j++)
          if (countries[j] == match->country) occurrences++;
        if (occurrences >= 3) continue;
        countries[count] = match->country;
        results[count++] = match->place;
        match->score = 0;
     }
   for (unsigned int i = 0; i < match_count && count < ELEMENTS_PLACES_LIMIT; i++)
     {
        Elements_Place_Match *match = eina_inarray_nth(search.matches, i);

        if (match->score) results[count++] = match->place;
     }

done:
   if (search.matches) eina_inarray_free(search.matches);
   if (search.words) free(search.words[0]);
   free(search.words);
   free(search.country_search);
   free(normalized);
   return count;
}

typedef struct
{
   Elements_Place *place;
   double latitude;
   double longitude;
   double latitude_cos;
   double distance;
} Elements_Timezone_Search;

static bool
_timezone_search_row(const Elements_Catalog_Place *place, const char *country EINA_UNUSED,
                      void *data)
{
   Elements_Timezone_Search *search = data;
   double latitude = place->latitude * M_PI / 180.0;
   double longitude = place->longitude * M_PI / 180.0;
   double latitude_sine = sin((latitude - search->latitude) / 2.0);
   double longitude_sine = sin((longitude - search->longitude) / 2.0);
   double distance = latitude_sine * latitude_sine +
                     search->latitude_cos * cos(latitude) * longitude_sine * longitude_sine;
   if (distance < search->distance)
     {
        search->distance = distance;
        snprintf(search->place->timezone, sizeof(search->place->timezone), "%s", place->timezone);
     }
   return distance > 0;
}

void
elements_place_timezone_resolve(Elements_Place *place)
{
   Elements_Timezone_Search search = { 0 };

   if (*place->timezone) return;
   search.place = place;
   search.latitude = place->latitude * M_PI / 180.0;
   search.longitude = place->longitude * M_PI / 180.0;
   search.latitude_cos = cos(search.latitude);
   search.distance = INFINITY;
   _catalog_each(_timezone_search_row, &search);
}
