#include <Ecore_File.h>
#include <Eet.h>
#include <Efreet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "elements_config.h"

#define ELEMENTS_CONFIG_KEY "Config"

typedef struct
{
   const char *name;
   double latitude;
   double longitude;
   const char *timezone;
   int theme;
   unsigned char weather_effects;
   int units;
   int window_width;
   int window_height;
} Elements_Config;

static Eet_Data_Descriptor *
_config_descriptor_new(void)
{
   Eet_Data_Descriptor_Class klass;
   Eet_Data_Descriptor *descriptor;

   if (!EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Elements_Config)) return NULL;
   descriptor = eet_data_descriptor_stream_new(&klass);
   if (!descriptor) return NULL;
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "name", name, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "latitude", latitude, EET_T_DOUBLE);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "longitude", longitude, EET_T_DOUBLE);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "timezone", timezone, EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "theme", theme, EET_T_INT);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "weather_effects",
                                 weather_effects, EET_T_UCHAR);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "units", units, EET_T_INT);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "window_width", window_width, EET_T_INT);
   EET_DATA_DESCRIPTOR_ADD_BASIC(descriptor, Elements_Config, "window_height", window_height, EET_T_INT);
   return descriptor;
}

static bool
_paths_get(char *directory, size_t size, char *path, size_t path_size)
{
   const char *home = efreet_config_home_get();

   return home && snprintf(directory, size, "%s/elements", home) < (int) size &&
          snprintf(path, path_size, "%s/elements.cfg", directory) < (int) path_size;
}

bool
elements_config_load_or_create(Elements_Place *place, Elements_Preferences *preferences)
{
   char directory[4096], path[4096];
   Eet_Data_Descriptor *descriptor;
   Eet_File *file;
   Elements_Config *config = NULL;
   bool valid = false;

   if (!_paths_get(directory, sizeof(directory), path, sizeof(path))) return false;
   if (access(path, F_OK) < 0 && errno == ENOENT)
     return elements_config_save(place, preferences);
   descriptor = _config_descriptor_new();
   if (!descriptor) return false;
   file = eet_open(path, EET_FILE_MODE_READ);
   if (file)
     {
        config = eet_data_read(file, descriptor, ELEMENTS_CONFIG_KEY);
        eet_close(file);
     }
   if (config)
     {
        valid = config->name && *config->name && strlen(config->name) < sizeof(place->name) &&
                elements_place_coordinates_valid(config->latitude, config->longitude);
        if (valid)
          {
             snprintf(place->name, sizeof(place->name), "%s", config->name);
             place->latitude = config->latitude;
             place->longitude = config->longitude;
             preferences->theme = config->theme;
             preferences->weather_effects = config->weather_effects != 0;
             preferences->units = config->units == ELEMENTS_UNITS_FAHRENHEIT ?
                                  ELEMENTS_UNITS_FAHRENHEIT : ELEMENTS_UNITS_CELSIUS;
             if (config->window_width > 0 && config->window_height > 0)
               {
                  preferences->window_width = config->window_width;
                  preferences->window_height = config->window_height;
               }
             snprintf(place->timezone, sizeof(place->timezone), "%s",
                      config->timezone ? config->timezone : "");
          }
        eina_stringshare_del(config->name);
        eina_stringshare_del(config->timezone);
        free(config);
     }
   eet_data_descriptor_free(descriptor);
   return valid;
}

bool
elements_config_save(const Elements_Place *place, const Elements_Preferences *preferences)
{
   char directory[4096], path[4096], temporary[4096];
   Elements_Config config =
   {
      .name = place->name,
      .latitude = place->latitude,
      .longitude = place->longitude,
      .timezone = place->timezone,
      .theme = preferences->theme,
      .weather_effects = preferences->weather_effects,
      .units = preferences->units,
      .window_width = preferences->window_width,
      .window_height = preferences->window_height
   };
   Eet_Data_Descriptor *descriptor;
   Eet_File *file;
   int fd;
   bool saved = false;

   if (!_paths_get(directory, sizeof(directory), path, sizeof(path)) ||
       snprintf(temporary, sizeof(temporary), "%s/.elements_config.XXXXXX", directory)
       >= (int) sizeof(temporary)) return false;
   if (!ecore_file_is_dir(directory) && !ecore_file_mkpath(directory)) return false;

   descriptor = _config_descriptor_new();
   if (!descriptor) return false;
   fd = mkstemp(temporary);
   if (fd < 0) goto done;

   if (close(fd) == 0)
     {
        file = eet_open(temporary, EET_FILE_MODE_WRITE);
        if (file)
          {
             saved = eet_data_write(file, descriptor, ELEMENTS_CONFIG_KEY, &config, EINA_TRUE) > 0;
             if (eet_close(file) != EET_ERROR_NONE) saved = false;
          }
     }
   if (saved) saved = rename(temporary, path) == 0;
   if (!saved) unlink(temporary);

done:
   eet_data_descriptor_free(descriptor);
   return saved;
}
