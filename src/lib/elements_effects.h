#ifndef ELEMENTS_EFFECTS_H
#define ELEMENTS_EFFECTS_H

#include <Elementary.h>

#include "elements_forecast.h"

typedef struct _Elements_Effects Elements_Effects;

Elements_Effects *elements_effects_new(Evas_Object *win, Evas_Object *dashboard);
void elements_effects_set(Elements_Effects *effects, const Elements_Conditions *conditions);
void elements_effects_free(Elements_Effects *effects);

#endif
