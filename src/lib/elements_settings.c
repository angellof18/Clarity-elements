#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elements_intl.h"
#include "elements_settings.h"
#include "elements_theme.h"

struct _Elements_Settings
{
   Evas_Object *win;
   Evas_Object *popup;
   Evas_Object *body;
   Evas_Object *themes;
   Evas_Object *units;
   Evas_Object *effects;
   Evas_Object *status;
   Evas_Object *spinner;
   Ecore_Timer *theme_timer;
   Elements_Preferences pending;
   Evas_Object *buttons[3];
   const Elements_Preferences *preferences;
   Elements_Settings_Changed_Cb changed;
   Elements_Settings_About_Cb about;
};

static void
_pack(Evas_Object *box, Evas_Object *child)
{
   elm_box_pack_end(box, child);
   evas_object_show(child);
}

static void
_popup_deleted(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
               void *event EINA_UNUSED)
{
   Elements_Settings *settings = data;

   if (settings->theme_timer) ecore_timer_del(settings->theme_timer);
   settings->theme_timer = NULL;
   settings->popup = NULL;
}

static void
_popup_close(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   Elements_Settings *settings = data;

   if (settings->popup) evas_object_del(settings->popup);
}

static void
_popup_key(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event)
{
   Evas_Event_Key_Down *key = event;

   if (!strcmp(key->keyname, "Escape"))
     {
        key->event_flags |= EVAS_EVENT_FLAG_ON_HOLD;
        _popup_close(data, NULL, NULL);
     }
}

static void
_about_requested(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   Elements_Settings *settings = data;

   _popup_close(settings, NULL, NULL);
   settings->about();
}

static void
_controls_sync(Elements_Settings *settings)
{
   bool themed = !elements_theme_native(settings->preferences->theme);

   elm_radio_value_set(settings->themes, settings->preferences->theme);
   elm_radio_value_set(settings->units, settings->preferences->units);
   elm_check_state_set(settings->effects, settings->preferences->weather_effects);
   elm_object_style_set(settings->buttons[0], themed ? "elements/text-control" : "default");
   elm_object_style_set(settings->buttons[1], themed ? "elements/text-control" : "default");
   elm_object_style_set(settings->buttons[2], themed ? "elements/primary" : "default");
}

static void
_options_apply(Elements_Settings *settings, const Elements_Preferences *requested)
{
   const char *message = settings->changed(requested);

   _controls_sync(settings);
   if (message)
     {
        elm_object_text_set(settings->status, message);
        if (!evas_object_visible_get(settings->status)) _pack(settings->body, settings->status);
     }
   else _popup_close(settings, NULL, NULL);
}

static void
_theme_spinner_set(Elements_Settings *settings, bool active)
{
   if (active && !evas_object_visible_get(settings->spinner))
     _pack(settings->body, settings->spinner);
   else if (!active && evas_object_visible_get(settings->spinner))
     {
        elm_box_unpack(settings->body, settings->spinner);
        evas_object_hide(settings->spinner);
     }
   elm_progressbar_pulse(settings->spinner, active);
}

static Eina_Bool
_theme_apply_pending(void *data)
{
   Elements_Settings *settings = data;

   settings->theme_timer = NULL;
   _theme_spinner_set(settings, false);
   elm_object_disabled_set(settings->buttons[2], EINA_FALSE);
   _options_apply(settings, &settings->pending);
   return ECORE_CALLBACK_CANCEL;
}

static void
_options_confirmed(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   Elements_Settings *settings = data;

   settings->pending = (Elements_Preferences)
   {
      .theme = elm_radio_value_get(settings->themes),
      .units = elm_radio_value_get(settings->units),
      .weather_effects = elm_check_state_get(settings->effects)
   };
   if (settings->theme_timer) ecore_timer_del(settings->theme_timer);
   settings->theme_timer = NULL;
   if (settings->pending.theme != settings->preferences->theme)
     {
        _theme_spinner_set(settings, true);
        settings->theme_timer = ecore_timer_add(0.15, _theme_apply_pending, settings);
        if (settings->theme_timer)
          {
             elm_object_disabled_set(settings->buttons[2], EINA_TRUE);
             return;
          }
     }
   _theme_apply_pending(settings);
}

static void
_heading_add(Evas_Object *box, const char *markup)
{
   Evas_Object *label = elm_label_add(box);

   char *escaped = elm_entry_utf8_to_markup(markup);
   char *heading = NULL;

   if (escaped && asprintf(&heading, "<b>%s</b>", escaped) < 0)
     heading = NULL;

   elm_object_text_set(label, heading ? heading : escaped ? escaped : "");
   free(escaped);
   free(heading);
   evas_object_size_hint_align_set(label, 0.0, 0.5);
   _pack(box, label);
}

static Evas_Object *
_grid_add(Evas_Object *box)
{
   Evas_Object *table = elm_table_add(box);

   elm_table_homogeneous_set(table, EINA_TRUE);
   elm_table_padding_set(table, (int) (9 * elm_config_scale_get()), 0);
   evas_object_size_hint_weight_set(table, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(table, EVAS_HINT_FILL, 0.5);
   _pack(box, table);
   return table;
}

static Evas_Object *
_radio_add(Evas_Object **group, Evas_Object *table,
           const char *name, int value, unsigned int column, unsigned int row)
{
   Evas_Object *radio = elm_radio_add(table);

   elm_object_text_set(radio, name);
   elm_radio_state_value_set(radio, value);
   if (*group) elm_radio_group_add(radio, *group);
   else *group = radio;
   evas_object_size_hint_weight_set(radio, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(radio, EVAS_HINT_FILL, 0.5);
   elm_table_pack(table, radio, column, row, 1, 1);
   evas_object_show(radio);
   return radio;
}

static void
_separator_add(Evas_Object *box)
{
   Evas_Object *separator = elm_separator_add(box);

   elm_separator_horizontal_set(separator, EINA_TRUE);
   evas_object_size_hint_weight_set(separator, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(separator, EVAS_HINT_FILL, 0.5);
   _pack(box, separator);
}

Elements_Settings *
elements_settings_new(Evas_Object *win, const Elements_Preferences *preferences,
                       Elements_Settings_Changed_Cb changed, Elements_Settings_About_Cb about)
{
   Elements_Settings *settings = calloc(1, sizeof(*settings));

   if (!settings) return NULL;
   settings->win = win;
   settings->preferences = preferences;
   settings->changed = changed;
   settings->about = about;
   return settings;
}

void
elements_settings_show(Elements_Settings *settings)
{
   static const Elements_Theme themes[] =
   {
      ELEMENTS_THEME_DEFAULT, ELEMENTS_THEME_CLARITY, ELEMENTS_THEME_OBSERVATORY,
      ELEMENTS_THEME_MIDNIGHT, ELEMENTS_THEME_ATELIER, ELEMENTS_THEME_CRAZY_LAB
   };
   Evas_Object *box, *table, *footer, *button;

   if (!settings || settings->popup) return;
   settings->popup = elm_popup_add(settings->win);
   if (!settings->popup) return;
   settings->themes = NULL;
   settings->units = NULL;

   evas_object_event_callback_add(settings->popup, EVAS_CALLBACK_DEL, _popup_deleted, settings);
   evas_object_smart_callback_add(settings->popup, "block,clicked", _popup_close, settings);
   if (evas_object_key_grab(settings->popup, "Escape", 0, 0, EINA_FALSE))
     evas_object_event_callback_add(settings->popup, EVAS_CALLBACK_KEY_DOWN, _popup_key, settings);

   elm_object_part_text_set(settings->popup, "title,text", _("Settings"));
   elm_popup_scrollable_set(settings->popup, EINA_TRUE);
   settings->body = box = elm_box_add(settings->popup);
   elm_box_padding_set(box, 0, (int) (6 * elm_config_scale_get()));
   evas_object_size_hint_weight_set(box, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(box, EVAS_HINT_FILL, EVAS_HINT_FILL);

   _heading_add(box, _("Theme"));
   table = _grid_add(box);
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(themes); i++)
     {
        Evas_Object *radio = _radio_add(&settings->themes, table,
                                         elements_theme_name_get(themes[i]),
                                         themes[i], i % 2, i / 2);
        elm_object_part_content_set(radio, "icon", elements_theme_swatch_add(radio, themes[i]));
     }

   _separator_add(box);
   _heading_add(box, _("Temperature"));
   table = _grid_add(box);
   _radio_add(&settings->units, table, _("Celsius (°C)"), ELEMENTS_UNITS_CELSIUS, 0, 0);
   _radio_add(&settings->units, table, _("Fahrenheit (°F)"), ELEMENTS_UNITS_FAHRENHEIT, 1, 0);

   _separator_add(box);
   settings->effects = elm_check_add(box);
   elm_object_style_set(settings->effects, "toggle");
   elm_object_text_set(settings->effects, _("Animate current weather"));
   evas_object_size_hint_weight_set(settings->effects, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(settings->effects, EVAS_HINT_FILL, 0.5);
   _pack(box, settings->effects);

   settings->status = elm_label_add(box);
   settings->spinner = elements_theme_spinner_add(box);
   elm_object_content_set(settings->popup, box);
   evas_object_show(box);

   footer = elm_box_add(settings->popup);
   elm_box_horizontal_set(footer, EINA_TRUE);
   elm_box_homogeneous_set(footer, EINA_TRUE);
   elm_box_padding_set(footer, (int) (10 * elm_config_scale_get()), 0);

   settings->buttons[0] = button = elm_button_add(footer);
   elm_object_text_set(button, _("About"));
   evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(button, "clicked", _about_requested, settings);
   _pack(footer, button);

   settings->buttons[1] = button = elm_button_add(footer);
   elm_object_text_set(button, _("Cancel"));
   evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(button, "clicked", _popup_close, settings);
   _pack(footer, button);
   settings->buttons[2] = button = elm_button_add(footer);
   elm_object_text_set(button, _("Apply"));
   evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(button, "clicked", _options_confirmed, settings);
   _pack(footer, button);
   elm_object_part_content_set(settings->popup, "button1", footer);
   evas_object_show(footer);
   _controls_sync(settings);
   evas_object_show(settings->popup);
}

void
elements_settings_free(Elements_Settings *settings)
{
   if (!settings) return;
   _popup_close(settings, NULL, NULL);
   free(settings);
}
