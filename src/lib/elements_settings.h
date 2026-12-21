#ifndef ELEMENTS_SETTINGS_H
#define ELEMENTS_SETTINGS_H

#include <Elementary.h>

#include "elements_config.h"

typedef struct _Elements_Settings Elements_Settings;
typedef const char *(*Elements_Settings_Changed_Cb)(const Elements_Preferences *requested);
typedef void (*Elements_Settings_About_Cb)(void);

Elements_Settings *elements_settings_new(Evas_Object *win, const Elements_Preferences *preferences,
                                         Elements_Settings_Changed_Cb changed,
                                         Elements_Settings_About_Cb about);
void elements_settings_show(Elements_Settings *settings);
void elements_settings_free(Elements_Settings *settings);

#endif
