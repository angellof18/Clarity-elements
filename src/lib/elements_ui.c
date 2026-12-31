#define _GNU_SOURCE

#include <Elementary.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/ustring.h>

#include "elements_intl.h"
#include "elements_about.h"
#include "elements_config.h"
#include "elements_effects.h"
#include "elements_request.h"
#include "elements_settings.h"
#include "elements_theme.h"
#include "elements_ui.h"

typedef struct
{
   const char *icon;
   const char *night_icon;
   const char *label;
} Elements_Weather_Style;

typedef struct
{
   Evas_Object *icon;
   Evas_Object *date;
   Evas_Object *temperature;
   Evas_Object *condition;
} Elements_Current_View;

typedef struct
{
   Evas_Object *win;
   Evas_Object *app_icon;
   Evas_Object *toolbar_buttons[3];
   Elements_Theme_View *theme_view;
   Elements_Preferences preferences;
   Elements_Effects *effects;
   Elements_Settings *settings;
   Evas_Object *header;
   Evas_Object *root;
   Evas_Object *search;
   Evas_Object *results_panel;
   Evas_Object *results_size;
   Evas_Object *results_list;
   Evas_Object *clock;
   Evas_Object *dashboard_body;
   Evas_Object *hourly_card;
   Evas_Object *daily_card;
   Evas_Object *spinner;
   Evas_Object *today_range;
   Evas_Object *hourly;
   Evas_Object *place_label;
   Evas_Object *status;
   Evas_Object *metrics;
   Evas_Object *outlook;
   Evas_Object *about;
   Evas_Object *now_slot;
   Evas_Object *now_box;
   Evas_Object *forecast_now;
   Evas_Object *outlook_scroll;
   Evas_Object *outlook_table;
   Evas_Object *cards[4];
   Evas_Object *plain[6];
   Evas_Object *plain_box[6];
   Evas_Object *outlook_box;
   bool plain_shown;
   unsigned int card_count;
   unsigned int plain_count;
   Elements_Current_View current;
   Ecore_Timer *search_timer;
   Ecore_Timer *clock_timer;
   UCalendar *zone;
   time_t clock_hour;
   int clock_day;
   Elements_Request *request;
   Elements_Forecast forecast;
   bool have_forecast;
   Elements_Place place;
   Elements_Place results[ELEMENTS_PLACES_LIMIT];
   bool save_failed;
   bool window_size_dirty;
   bool wide;
   bool body_shown;
   bool status_shown;
   int arranged;
} Elements_Ui;

static Elements_Ui ui;
#define SEARCH_GUIDE N_("City, region, country, or coordinates")

static const Elements_Weather_Style styles[] =
{
   [ELEMENTS_WEATHER_UNKNOWN] = { "unknown", "unknown", N_("Conditions unavailable") },
   [ELEMENTS_WEATHER_CLEAR] = { "clear", "clear_night", N_("Sunny") },
   [ELEMENTS_WEATHER_PARTLY_CLOUDY] = { "partly_cloudy", "partly_cloudy_night", N_("Partly cloudy") },
   [ELEMENTS_WEATHER_CLOUDY] = { "cloudy", "cloudy_night", N_("Cloudy") },
   [ELEMENTS_WEATHER_FOG] = { "fog", "fog_night", N_("Fog") },
   [ELEMENTS_WEATHER_RAIN] = { "rain", "rain_night", N_("Rain") },
   [ELEMENTS_WEATHER_SLEET] = { "sleet", "sleet_night", N_("Sleet") },
   [ELEMENTS_WEATHER_SNOW] = { "snow", "snow_night", N_("Snow") },
   [ELEMENTS_WEATHER_THUNDER] = { "thunder", "thunder_night", N_("Thunderstorms") },
};

static const char *
_weather_label_get(const Elements_Conditions *conditions)
{
   if (conditions->night && conditions->weather == ELEMENTS_WEATHER_CLEAR) return _("Clear night");
   return _(styles[conditions->weather].label);
}

static void
_label_set(Evas_Object *label, const char *value, bool bold)
{
   char *escaped = elm_entry_utf8_to_markup(value);
   char *emphasis = NULL;

   if (bold && escaped && asprintf(&emphasis, "<b>%s</b>", escaped) < 0)
     emphasis = NULL;

   elm_object_text_set(label, emphasis ? emphasis : escaped ? escaped : "");
   free(emphasis);
   free(escaped);
}

static Evas_Object *
_box_add(Evas_Object *parent, Eina_Bool horizontal, int gap)
{
   Evas_Object *box = elm_box_add(parent);

   elm_box_horizontal_set(box, horizontal);
   elm_box_padding_set(box, gap, gap);
   evas_object_size_hint_weight_set(box, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(box, EVAS_HINT_FILL, 0.5);
   return box;
}

static void
_pack(Evas_Object *box, Evas_Object *child)
{
   elm_box_pack_end(box, child);
   evas_object_show(child);
}

static Evas_Object *
_label_add(Evas_Object *box, const char *value, bool bold)
{
   Evas_Object *label = elm_label_add(box);

   elm_object_style_set(label, "default");
   _label_set(label, value, bold);
   _pack(box, label);
   return label;
}

static Evas_Object *
_separator_add(Evas_Object *box)
{
   Evas_Object *separator = elm_separator_add(box);

   elm_separator_horizontal_set(separator, EINA_TRUE);
   evas_object_size_hint_weight_set(separator, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(separator, EVAS_HINT_FILL, 0.5);
   _pack(box, separator);
   return separator;
}

static Evas_Object *
_strip_add(Evas_Object *parent)
{
   Evas_Object *scroll = elm_scroller_add(parent);
   Evas_Object *strip = _box_add(scroll, EINA_TRUE, 8);

   elm_scroller_policy_set(scroll, ELM_SCROLLER_POLICY_AUTO, ELM_SCROLLER_POLICY_OFF);
   elm_scroller_content_min_limit(scroll, EINA_FALSE, EINA_TRUE);
   elm_scroller_bounce_set(scroll, EINA_FALSE, EINA_FALSE);
   elm_scroller_movement_block_set(scroll, ELM_SCROLLER_MOVEMENT_BLOCK_VERTICAL);
   evas_object_size_hint_weight_set(scroll, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(scroll, EVAS_HINT_FILL, 0.5);
   elm_box_align_set(strip, 0.0, 0.5);
   elm_object_content_set(scroll, strip);
   evas_object_show(strip);
   evas_object_data_set(strip, "elements.scroll", scroll);
   _pack(parent, scroll);
   return strip;
}

static void
_control_icon_set(Evas_Object *control, const char *name, const char *tooltip)
{
   Evas_Object *icon = elm_image_add(control);
   int size = (int) (17 * elm_config_scale_get());

   elements_theme_button_set(ui.theme_view, control, icon, name);
   evas_object_size_hint_min_set(icon, size, size);
   elm_object_part_content_set(control, "icon", icon);
   elm_object_tooltip_text_set(control, tooltip);
   elm_access_info_set(control, ELM_ACCESS_INFO, tooltip);
}

static Evas_Object *
_icon_button_add(Evas_Object *parent, const char *name, const char *tooltip,
                 Evas_Smart_Cb clicked)
{
   Evas_Object *button = elm_button_add(parent);

   _control_icon_set(button, name, tooltip);
   evas_object_smart_callback_add(button, "clicked", clicked, NULL);
   return button;
}

static Evas_Object *
_weather_icon_add(Evas_Object *box, const char *name, int size)
{
   Evas_Object *icon = elm_image_add(box);
   int scaled = (int) (size * elm_config_scale_get());

   evas_object_size_hint_min_set(icon, scaled, scaled);
   elm_image_prescale_set(icon, scaled);
   elm_image_resizable_set(icon, EINA_TRUE, EINA_TRUE);
   elements_theme_icon_set(ui.theme_view, icon, name);
   _pack(box, icon);
   return icon;
}

static char *
_local_time_format(struct tm local, const char *format)
{
   char text[128];
   char abbreviation[32] = "UTC";

   if (ui.zone && strstr(format, "%Z"))
     {
        UChar name[32];
        UErrorCode status = U_ZERO_ERROR;
        ucal_getTimeZoneDisplayName(ui.zone, local.tm_isdst ? UCAL_SHORT_DST : UCAL_SHORT_STANDARD,
                                   "en_US", name, 32, &status);
        u_strToUTF8(abbreviation, sizeof(abbreviation), NULL, name, -1, &status);
        if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING)
          strftime(abbreviation, sizeof(abbreviation), "%z", &local);
     }

   local.tm_zone = abbreviation;
   size_t length = strftime(text, sizeof(text), format, &local);
   return length ? strdup(text) : NULL;
}

static char *
_time_format(time_t timestamp, const char *format)
{
   struct tm local;

   return elements_forecast_local_time(ui.zone, timestamp, &local) ?
          _local_time_format(local, format) : NULL;
}

static void
_temperature_text_get(char *text, size_t size, double celsius)
{
   bool fahrenheit = ui.preferences.units == ELEMENTS_UNITS_FAHRENHEIT;
   double temperature = fahrenheit ? celsius * 9.0 / 5.0 + 32.0 : celsius;

   if (fabs(temperature) < 0.5) temperature = 0.0;
   snprintf(text, size, "%.0f°%c", temperature, fahrenheit ? 'F' : 'C');
}

static void
_range_text_get(char *text, size_t size, const Elements_Forecast_Day *day)
{
   char low[32], high[32];

   _temperature_text_get(low, sizeof(low), day->low);
   _temperature_text_get(high, sizeof(high), day->high);
   snprintf(text, size, _("Low %s  ·  High %s"), low, high);
}

/* CLARITY-THEME: rounded cards (Clarity theme only). Other themes show the same widgets
 * without card chrome, with separators and bold headings between the sections. */
static bool
_card_mode(void)
{
   return ui.preferences.theme == ELEMENTS_THEME_CLARITY;
}

/* Creates a card (or, if the theme file lacks it, a plain box) as a child of parent; the widgets
 * of the section go into *inner. Returns the object; _dashboard_arrange() places it. */
static Evas_Object *
_card_new(Evas_Object *parent, const char *title, Evas_Object **inner)
{
   Evas_Object *card = elements_theme_card_add(parent, title != NULL);
   Evas_Object *box;

   if (!card)
     {
        box = _box_add(parent, EINA_FALSE, 7);
        evas_object_show(box);
        *inner = box;
        return box;
     }
   box = _box_add(card, EINA_FALSE, 7);
   elm_object_part_content_set(card, "elements.content", box);
   if (title) elm_object_part_text_set(card, "elements.title", title);
   evas_object_show(box);
   if (ui.card_count < EINA_C_ARRAY_LENGTH(ui.cards)) ui.cards[ui.card_count++] = card;
   *inner = box;
   return card;
}

static Evas_Object *
_plain_add(Evas_Object *box, Evas_Object *object)
{
   if (object && ui.plain_count < EINA_C_ARRAY_LENGTH(ui.plain))
     {
        ui.plain_box[ui.plain_count] = box;
        ui.plain[ui.plain_count++] = object;
        ui.plain_shown = true;
     }
   return object;
}

/* Hidden children still take room in a box, so swap them out instead of hiding them. */
static void
_outlook_swap(Evas_Object *out, Evas_Object *in)
{
   if (!ui.outlook_box) return;
   if (evas_object_data_get(out, "elements.packed"))
     {
        elm_box_unpack(ui.outlook_box, out);
        evas_object_hide(out);
        evas_object_data_del(out, "elements.packed");
     }
   if (!evas_object_data_get(in, "elements.packed"))
     {
        elm_box_pack_end(ui.outlook_box, in);
        evas_object_show(in);
        evas_object_data_set(in, "elements.packed", in);
     }
}

/* Dashboard layout. Narrow window: one column. Wide window (Clarity cards only): the current
 * conditions and the daily outlook side by side, the hourly strip across the bottom. Hidden
 * children keep their cell, so everything is unpacked and packed again when the layout changes. */
/* ELGRAPH: en modo ancho la tira de horas (y su grafica) crece con el espacio libre. */
static void
_hourly_layout_update(bool wide)
{
   static double saved[2][4];
   static bool have;
   Evas_Object *scroll, *box, *obj[2];

   if (!ui.hourly || !ui.hourly_card) return;
   scroll = evas_object_data_get(ui.hourly, "elements.scroll");
   if (!scroll) return;
   box = elm_object_parent_widget_get(scroll);
   obj[0] = ui.hourly_card;
   obj[1] = box;
   if (!have)
     {
        for (int i = 0; i < 2; i++)
          if (obj[i])
            {
               evas_object_size_hint_weight_get(obj[i], &saved[i][0], &saved[i][1]);
               evas_object_size_hint_align_get(obj[i], &saved[i][2], &saved[i][3]);
            }
        have = true;
     }
   for (int i = 0; i < 2; i++)
     {
        if (!obj[i]) continue;
        if (wide)
          {
             evas_object_size_hint_weight_set(obj[i], EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
             evas_object_size_hint_align_set(obj[i], EVAS_HINT_FILL, EVAS_HINT_FILL);
          }
        else
          {
             evas_object_size_hint_weight_set(obj[i], EVAS_HINT_EXPAND, 0.0); /* ELGRAPH3 */
             evas_object_size_hint_align_set(obj[i], EVAS_HINT_FILL, 0.0);
          }
     }
   evas_object_size_hint_weight_set(scroll, EVAS_HINT_EXPAND, wide ? EVAS_HINT_EXPAND : 0);
   evas_object_size_hint_align_set(scroll, EVAS_HINT_FILL, wide ? EVAS_HINT_FILL : 0.5);
   evas_object_size_hint_weight_set(ui.hourly, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(ui.hourly, EVAS_HINT_FILL, EVAS_HINT_FILL);
   /* ELGRAPH2: la tabla del dashboard rellena el alto; la fila de arriba no crece */
   if (ui.dashboard_body)
     {
        static double top[2][2];
        static bool top_saved;
        Evas_Object *rows[2] = { ui.now_slot, ui.daily_card };

        if (!top_saved)
          {
             for (int i = 0; i < 2; i++)
               if (rows[i]) evas_object_size_hint_weight_get(rows[i], &top[i][0], &top[i][1]);
             top_saved = true;
          }
        for (int i = 0; i < 2; i++)
          if (rows[i])
            evas_object_size_hint_weight_set(rows[i], EVAS_HINT_EXPAND, 0.0); /* ELGRAPH3 */
        evas_object_size_hint_weight_set(ui.dashboard_body, EVAS_HINT_EXPAND, wide ? EVAS_HINT_EXPAND : 0);
        evas_object_size_hint_align_set(ui.dashboard_body, EVAS_HINT_FILL, wide ? EVAS_HINT_FILL : 0.0);
     }
}

static void
_table_put(Evas_Object *table, Evas_Object *object, int column, int row, int span)
{
   elm_table_pack(table, object, column, row, span, 1);
   evas_object_show(object);
}

static void
_dashboard_arrange(void)
{
   Evas_Object *table = ui.dashboard_body;
   Evas_Object *all[4];
   bool wide = ui.wide && _card_mode();
   int key = 1 + (wide ? 2 : 0) + (ui.body_shown ? 4 : 0) + (ui.status_shown ? 8 : 0);
   int last = 0;

   if (!table || !ui.now_slot || !ui.hourly_card || !ui.daily_card || !ui.status ||
       key == ui.arranged) return;
   ui.arranged = key;
   all[0] = ui.now_slot;
   all[1] = ui.hourly_card;
   all[2] = ui.daily_card;
   all[3] = ui.status;
   elm_table_clear(table, EINA_FALSE);
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(all); i++) evas_object_hide(all[i]);
   evas_object_size_hint_align_set(ui.now_slot, EVAS_HINT_FILL, wide ? EVAS_HINT_FILL : 0.0);
   evas_object_size_hint_align_set(ui.daily_card, EVAS_HINT_FILL, wide ? EVAS_HINT_FILL : 0.0);
   _hourly_layout_update(wide); /* ELGRAPH */
   _table_put(table, ui.now_slot, 0, 0, 1);
   if (ui.body_shown)
     {
        if (wide)
          {
             _table_put(table, ui.daily_card, 1, 0, 1);
             _table_put(table, ui.hourly_card, 0, 1, 2);
             last = 1;
          }
        else
          {
             _table_put(table, ui.hourly_card, 0, 1, 1);
             _table_put(table, ui.daily_card, 0, 2, 1);
             last = 2;
          }
     }
   if (ui.status_shown) _table_put(table, ui.status, 0, last + 1, wide && ui.body_shown ? 2 : 1);
}

static void
_style_sync(void)
{
   bool cards = _card_mode();

   for (unsigned int i = 0; i < ui.card_count; i++)
     elm_layout_signal_emit(ui.cards[i],
                            !cards ? "elements,card,off"
                                   : (ui.cards[i] == ui.daily_card ? "elements,card,on" : "elements,card,flat"), /* ELFLAT */
                            "elements");
   if (cards && ui.plain_shown)
     {
        for (unsigned int i = 0; i < ui.plain_count; i++)
          {
             elm_box_unpack(ui.plain_box[i], ui.plain[i]);
             evas_object_hide(ui.plain[i]);
          }
        ui.plain_shown = false;
     }
   else if (!cards && !ui.plain_shown)
     {
        for (unsigned int i = ui.plain_count; i-- > 0;)
          {
             elm_box_pack_start(ui.plain_box[i], ui.plain[i]);
             evas_object_show(ui.plain[i]);
          }
        ui.plain_shown = true;
     }
   if (cards) _outlook_swap(ui.outlook_scroll, ui.outlook_table);
   else _outlook_swap(ui.outlook_table, ui.outlook_scroll);
   _dashboard_arrange();
}

static void
_current_add(Evas_Object *layout)
{
   Evas_Object *hero = _box_add(layout, EINA_TRUE, 14);
   Evas_Object *text = _box_add(hero, EINA_FALSE, 2);

   ui.current.icon = _weather_icon_add(hero, "unknown", 78);
   evas_object_size_hint_weight_set(text, 0, 0);
   _pack(hero, text);
   ui.current.temperature = _label_add(text, "—", true);
   ui.current.condition = _label_add(text, "", false);
   ui.current.date = _label_add(text, "", false);
   _pack(layout, hero);
   ui.today_range = _label_add(layout, "", false);
   elm_object_tooltip_text_set(ui.today_range, _("Based on the available forecast samples for today"));
   ui.metrics = _label_add(layout, "", false);
}

/* ELGRAPH: curva de temperatura de "Proximas 24 horas". Cada columna dibuja su tramo de una
 * Bezier cuadratica que pasa por su punto y empalma con las vecinas en el punto medio. */
typedef struct
{
   double prev, cur, next, tmin, tmax;
} Hour_Graph;

static double _graph_temp[ELEMENTS_FORECAST_HOURS];
static size_t _graph_count, _graph_index;
static double _graph_min, _graph_max;

static void
_graph_data_set(const Elements_Forecast *forecast)
{
   _graph_count = forecast->hour_count < ELEMENTS_FORECAST_HOURS ? forecast->hour_count
                                                                 : ELEMENTS_FORECAST_HOURS;
   _graph_index = 0;
   _graph_min = INFINITY;
   _graph_max = -INFINITY;
   for (size_t i = 0; i < _graph_count; i++)
     {
        double t = (double) forecast->hours[i].temperature;

        _graph_temp[i] = t;
        if (!isfinite(t)) continue;
        if (t < _graph_min) _graph_min = t;
        if (t > _graph_max) _graph_max = t;
     }
}

static void
_graph_color_get(int rgb[3])
{
   static const char *const names[] = { "elements.card.title", ":selected" };
   int c[12];

   rgb[0] = 74; rgb[1] = 144; rgb[2] = 226;
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(names); i++)
     if (edje_color_class_get(names[i], &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6], &c[7],
                              &c[8], &c[9], &c[10], &c[11]))
       {
          rgb[0] = c[0]; rgb[1] = c[1]; rgb[2] = c[2];
          return;
       }
}

static double
_graph_clamp(double v)
{
   return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

static void
_graph_draw(void *data EINA_UNUSED, Evas *e EINA_UNUSED, Evas_Object *img, void *info EINA_UNUSED)
{
   Hour_Graph *g = evas_object_data_get(img, "elements.graph");
   double scale = elm_config_scale_get();
   int w, h, rgb[3];
   unsigned int *px;

   evas_object_geometry_get(img, NULL, NULL, &w, &h);
   if (!g || w < 4 || h < 4) return;
   evas_object_image_size_set(img, w, h);
   px = evas_object_image_data_get(img, EINA_TRUE);
   if (!px) return;
   memset(px, 0, (size_t) w * (size_t) h * 4);

   if (isfinite(g->cur) && isfinite(g->tmin) && isfinite(g->tmax))
     {
        double pad = 8.0 * scale, range = g->tmax - g->tmin;
        double pt = isfinite(g->prev) ? (g->prev + g->cur) / 2.0 : g->cur;
        double nt = isfinite(g->next) ? (g->next + g->cur) / 2.0 : g->cur;
        double ct = g->cur; /* punto de control: sin rebases entre horas */
        double y0, yc, y1, span, half = 1.1 * scale;

        if (pad > h / 4.0) pad = h / 4.0;
        span = h - 2.0 * pad;
#define GY(T) (range < 0.01 ? h / 2.0 : pad + (g->tmax - (T)) / range * span)
        y0 = GY(pt);
        yc = GY(ct);
        y1 = GY(nt);
#undef GY
        _graph_color_get(rgb);
        for (int x = 0; x < w; x++)
          {
             double t = (x + 0.5) / w, u = 1.0 - t;
             double yt = u * u * y0 + 2.0 * u * t * yc + t * t * y1;
             double slope = (2.0 * u * (yc - y0) + 2.0 * t * (y1 - yc)) / w;
             double cosine = 1.0 / sqrt(1.0 + slope * slope);

             for (int y = 0; y < h; y++)
               {
                  double cy = y + 0.5, d = (cy - yt) * cosine;
                  double line = _graph_clamp(half + 0.5 - fabs(d));
                  double fill = 0.0, a;
                  unsigned int A;

                  if (cy > yt)
                    {
                       double frac = (cy - yt) / (h - yt > 1.0 ? h - yt : 1.0);

                       fill = _graph_clamp(cy - yt + 0.5) * (0.36 - 0.32 * frac);
                    }
                  a = line + fill * (1.0 - line);
                  if (a <= 0.0) continue;
                  A = (unsigned int) (a * 255.0 + 0.5);
                  px[y * w + x] = (A << 24) | ((unsigned int) (rgb[0] * a + 0.5) << 16) |
                                  ((unsigned int) (rgb[1] * a + 0.5) << 8) |
                                  (unsigned int) (rgb[2] * a + 0.5);
               }
          }
     }
   evas_object_image_data_set(img, px);
   evas_object_image_data_update_add(img, 0, 0, w, h);
}

static void
_graph_free(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   free(data);
}

static void
_graph_add(Evas_Object *column, size_t index)
{
   Evas_Object *img = evas_object_image_filled_add(evas_object_evas_get(column));
   Hour_Graph *g = calloc(1, sizeof(*g));
   double scale = elm_config_scale_get();

   if (!img || !g)
     {
        free(g);
        if (img) evas_object_del(img);
        return;
     }
   g->cur = index < _graph_count ? _graph_temp[index] : NAN;
   g->prev = index > 0 && index - 1 < _graph_count ? _graph_temp[index - 1] : NAN;
   g->next = index + 1 < _graph_count ? _graph_temp[index + 1] : NAN;
   g->tmin = _graph_min;
   g->tmax = _graph_max;
   evas_object_image_alpha_set(img, EINA_TRUE);
   evas_object_data_set(img, "elements.graph", g);
   evas_object_size_hint_min_set(img, (int) (56 * scale), (int) (64 * scale));
   evas_object_event_callback_add(img, EVAS_CALLBACK_RESIZE, _graph_draw, NULL);
   evas_object_event_callback_add(img, EVAS_CALLBACK_FREE, _graph_free, g);
   _pack(column, img);
   evas_object_size_hint_weight_set(img, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(img, EVAS_HINT_FILL, EVAS_HINT_FILL);
}

static void
_hour_add(const Elements_Conditions *conditions, int *previous_day)
{
   const Elements_Weather_Style *style = &styles[conditions->weather];
   Evas_Object *card = _box_add(ui.hourly, EINA_FALSE, 4);
   struct tm local;
   bool have_local = elements_forecast_local_time(ui.zone, conditions->time, &local);
   int day = have_local ? local.tm_yday + 1 : *previous_day;
   char *hour = have_local ? _local_time_format(local, day == *previous_day ? "%H:%M" : "%a %H:%M") : NULL;
   char *date = have_local ? _local_time_format(local, "%a %e %b · %H:%M %Z") : NULL;
   char tooltip[128], temperature[32];

   *previous_day = day;
   _label_add(card, hour ? hour : "", false);
   _weather_icon_add(card, conditions->night ? style->night_icon : style->icon, 32);
   _graph_add(card, _graph_index++); /* ELGRAPH */
   _temperature_text_get(temperature, sizeof(temperature), conditions->temperature);
   _label_add(card, temperature, false);
   snprintf(tooltip, sizeof(tooltip), "%s · %s", date ? date : "", _weather_label_get(conditions));
   elm_object_tooltip_text_set(card, tooltip);
   _pack(ui.hourly, card);
   evas_object_size_hint_weight_set(card, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND); /* ELGRAPH */
   evas_object_size_hint_align_set(card, EVAS_HINT_FILL, EVAS_HINT_FILL);
   free(hour);
   free(date);
}

static void
_day_row_add(const Elements_Forecast_Day *day, unsigned int row)
{
   const Elements_Weather_Style *style = &styles[day->representative.weather];
   Evas_Object *label, *cell;
   char *date = _time_format(day->representative.time, "%a %e %b");
   char range[96];
   int gap = (int) (10 * elm_config_scale_get()), pad = (int) (5 * elm_config_scale_get());

   label = elm_label_add(ui.outlook_table);
   _label_set(label, date ? date : "", true);
   evas_object_size_hint_align_set(label, 0.0, 0.5);
   evas_object_size_hint_padding_set(label, 0, gap, pad, pad);
   elm_table_pack(ui.outlook_table, label, 0, row, 1, 1);
   evas_object_show(label);

   cell = _box_add(ui.outlook_table, EINA_TRUE, 0);
   evas_object_size_hint_weight_set(cell, 0, 0);
   evas_object_size_hint_align_set(cell, 0.5, 0.5);
   evas_object_size_hint_padding_set(cell, 0, gap, pad, pad);
   _weather_icon_add(cell, day->representative.night ? style->night_icon : style->icon, 30);
   elm_table_pack(ui.outlook_table, cell, 1, row, 1, 1);
   evas_object_show(cell);

   label = elm_label_add(ui.outlook_table);
   _label_set(label, _weather_label_get(&day->representative), false);
   evas_object_size_hint_weight_set(label, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(label, 0.0, 0.5);
   evas_object_size_hint_padding_set(label, 0, gap, pad, pad);
   elm_table_pack(ui.outlook_table, label, 2, row, 1, 1);
   evas_object_show(label);

   _range_text_get(range, sizeof(range), day);
   label = elm_label_add(ui.outlook_table);
   _label_set(label, range, false);
   evas_object_size_hint_align_set(label, 1.0, 0.5);
   evas_object_size_hint_padding_set(label, 0, 0, pad, pad);
   elm_table_pack(ui.outlook_table, label, 3, row, 1, 1);
   evas_object_show(label);
   free(date);
}

static void
_day_add(const Elements_Forecast_Day *day, unsigned int row)
{
   const Elements_Weather_Style *style = &styles[day->representative.weather];
   Evas_Object *card;
   char *date;
   char range[96];

   if (_card_mode())
     {
        _day_row_add(day, row);
        return;
     }
   card = _box_add(ui.outlook, EINA_FALSE, 4);
   date = _time_format(day->representative.time, "%a %e %b");

   _label_add(card, date ? date : "", false);
   _weather_icon_add(card, day->representative.night ? style->night_icon : style->icon, 36);
   _range_text_get(range, sizeof(range), day);
   _label_add(card, range, false);
   _label_add(card, _weather_label_get(&day->representative), false);
   _pack(ui.outlook, card);
   free(date);
}

static void
_forecast_show(const Elements_Forecast *forecast)
{
   const Elements_Weather_Style *style = &styles[forecast->current.weather];
   char *sample = _time_format(forecast->current.time, _("Forecast at %H:%M %Z"));
   char temperature[32], range[96] = "";
   char humidity[32] = "—", wind[32] = "—", pressure[32] = "—", metrics[160];
   int previous_day = 0;

   if (!evas_object_visible_get(ui.forecast_now))
     {
        elm_box_pack_after(ui.now_box, ui.forecast_now, ui.clock);
        evas_object_show(ui.forecast_now);
     }
   ui.body_shown = true;
   _dashboard_arrange();
   elements_theme_icon_set(ui.theme_view, ui.current.icon,
                          forecast->current.night ? style->night_icon : style->icon);
   _temperature_text_get(temperature, sizeof(temperature), forecast->current.temperature);
   _label_set(ui.current.temperature, temperature, true);
   _label_set(ui.current.condition, _weather_label_get(&forecast->current), false);
   _label_set(ui.current.date, sample ? sample : "", false);
   free(sample);
   if (forecast->have_today) _range_text_get(range, sizeof(range), &forecast->today);
   _label_set(ui.today_range, range, false);

   if (isfinite(forecast->humidity))
     snprintf(humidity, sizeof(humidity), "%.0f%%", forecast->humidity);
   if (isfinite(forecast->wind))
     snprintf(wind, sizeof(wind), "%.1f m/s", forecast->wind);
   if (isfinite(forecast->pressure))
     snprintf(pressure, sizeof(pressure), "%.0f hPa", forecast->pressure);
   snprintf(metrics, sizeof(metrics), _("Humidity  %s     ·     Wind  %s     ·     Pressure  %s"),
            humidity, wind, pressure);
   _label_set(ui.metrics, metrics, false);

   elm_box_clear(ui.hourly);
   _graph_data_set(forecast); /* ELGRAPH */
   for (size_t i = 0; i < forecast->hour_count; i++)
     _hour_add(&forecast->hours[i], &previous_day);
   if (!forecast->hour_count) _label_add(ui.hourly, _("No hourly forecast available"), false);

   elm_box_clear(ui.outlook);
   elm_table_clear(ui.outlook_table, EINA_TRUE);
   for (size_t i = 0; i < forecast->day_count; i++)
     _day_add(&forecast->days[i], (unsigned int) i);
   if (!forecast->day_count) _label_add(ui.outlook, _("No outlook available"), false);
}

static void
_effects_update(void)
{
   const Elements_Conditions *conditions = NULL;

   if (ui.preferences.weather_effects && ui.have_forecast)
     conditions = &ui.forecast.current;
   elements_effects_set(ui.effects, conditions);
}

static void
_forecast_clear(void)
{
   ui.have_forecast = false;
   _effects_update();
   ui.body_shown = false;
   _dashboard_arrange();
   if (evas_object_visible_get(ui.forecast_now))
     {
        elm_box_unpack(ui.now_box, ui.forecast_now);
        evas_object_hide(ui.forecast_now);
     }
   elements_theme_icon_set(ui.theme_view, ui.current.icon, "unknown");
   _label_set(ui.current.temperature, "—", true);
   _label_set(ui.current.condition, "", false);
   _label_set(ui.current.date, "", false);
   _label_set(ui.today_range, "", false);
   _label_set(ui.metrics, "", false);
   elm_box_clear(ui.hourly);
   elm_box_clear(ui.outlook);
   elm_table_clear(ui.outlook_table, EINA_TRUE);
}

static void
_loading_set(bool active)
{
   if (active == !!evas_object_visible_get(ui.spinner)) return;
   if (active)
     {
        elm_box_pack_after(ui.now_box, ui.spinner, ui.clock);
        evas_object_show(ui.spinner);
     }
   else
     {
        elm_box_unpack(ui.now_box, ui.spinner);
        evas_object_hide(ui.spinner);
     }
   elm_progressbar_pulse(ui.spinner, active);
}

static void
_status_set(const char *message)
{
   _label_set(ui.status, message, false);
   ui.status_shown = *message != '\0';
   _dashboard_arrange();
}

static void
_fetch_done(const Elements_Forecast *forecast, const char *error)
{
   char message[256];

   ui.request = NULL;
   if (!ui.win) return;
   _loading_set(false);
   if (forecast)
     {
        ui.forecast = *forecast;
        ui.have_forecast = true;
        _forecast_show(&ui.forecast);
        _effects_update();
     }
   snprintf(message, sizeof(message), "%s%s%s", error ? error : "",
            error && ui.save_failed ? " " : "",
            ui.save_failed ? _("Could not save this location.") : "");
   _status_set(message);
}

static void
_update(void *data EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
        void *event_info EINA_UNUSED)
{
   elements_request_free(ui.request);
   ui.request = elements_request_start(&ui.place, _fetch_done);
   if (ui.request)
     {
        _status_set("");
        _loading_set(true);
     }
   else _fetch_done(NULL, _("Could not start the weather request."));
}

static Eina_Bool
_clock_tick(void *data EINA_UNUSED)
{
   time_t now = time(NULL);
   struct tm local;
   char *text;
   int day;
   bool day_changed, hour_changed;

   if (!elements_forecast_local_time(ui.zone, now, &local)) return ECORE_CALLBACK_RENEW;
   text = _local_time_format(local, "%a %e %b · %H:%M %Z");
   _label_set(ui.clock, text ? text : "", false);
   free(text);
   day = local.tm_yday + 1;

   day_changed = ui.clock_day && ui.clock_day != day;
   hour_changed = ui.clock_hour && ui.clock_hour != now / 3600;
   ui.clock_day = day;
   ui.clock_hour = now / 3600;
   if (day_changed) _label_set(ui.today_range, "", false);
   if ((day_changed || hour_changed) && !ui.request) _update(NULL, NULL, NULL);
   return ECORE_CALLBACK_RENEW;
}

static void
_place_timezone_set(void)
{
   if (ui.zone) ucal_close(ui.zone);
   elements_place_timezone_resolve(&ui.place);
   ui.zone = elements_forecast_zone_open(ui.place.timezone);
   ui.clock_hour = 0;
   ui.clock_day = 0;
   _clock_tick(NULL);
}

static void
_place_select(const Elements_Place *place)
{
   ui.place = *place;
   _place_timezone_set();
   ui.save_failed = !elements_config_save(&ui.place, &ui.preferences);
   _label_set(ui.place_label, ui.place.name, true);
   _forecast_clear();
   _update(NULL, NULL, NULL);
}

static void
_search_cancel(void)
{
   if (!ui.search_timer) return;
   ecore_timer_del(ui.search_timer);
   ui.search_timer = NULL;
}

static void
_results_hide(void)
{
   _search_cancel();
   if (!evas_object_visible_get(ui.results_panel)) return;
   elm_box_unpack(ui.root, ui.results_panel);
   evas_object_hide(ui.results_panel);
}

static void
_result_select(void *data, Evas_Object *obj EINA_UNUSED, void *event_info EINA_UNUSED)
{
   _results_hide();
   elm_entry_entry_set(ui.search, "");
   elm_object_focus_set(ui.search, EINA_TRUE);
   _place_select(data);
}

static char *
_result_text_get(void *data, Evas_Object *obj EINA_UNUSED, const char *part)
{
   const Elements_Place *place = data;

   if (strcmp(part, "elm.text")) return NULL;
   return elm_entry_utf8_to_markup(place->name);
}

static void
_results_show(bool show_current)
{
   static Elm_Genlist_Item_Class item_class =
   {
      .version = ELM_GENLIST_ITEM_CLASS_VERSION,
      .item_style = "no_icon",
      .func.text_get = _result_text_get,
   };
   const char *markup = elm_entry_entry_get(ui.search);
   char *text = markup ? elm_entry_markup_to_utf8(markup) : NULL;
   size_t count = 0;

   elm_genlist_clear(ui.results_list);
   if (text)
     {
        const char *whitespace = " \t\r\n\v\f";
        const char *start = text + strspn(text, whitespace);
        size_t length = strlen(start);

        while (length && strchr(whitespace, start[length - 1])) length--;
        memmove(text, start, length);
        text[length] = '\0';
     }
   if (!text || eina_unicode_utf8_get_len(text) < 2)
     {
        if (!show_current)
          {
             _results_hide();
             free(text);
             return;
          }
        ui.results[count++] = ui.place;
     }
   else if (elements_place_coordinates_parse(text, &ui.results[0]))
     count = 1;
   else
     count = elements_places_search(text, ui.results);

   for (size_t i = 0; i < count; i++)
     elm_genlist_item_append(ui.results_list, &item_class, &ui.results[i], NULL,
                             ELM_GENLIST_ITEM_NONE, _result_select, &ui.results[i]);
   if (!count)
     {
        static Elements_Place empty;

        snprintf(empty.name, sizeof(empty.name), "%s", _("No matching places"));
        Elm_Object_Item *item = elm_genlist_item_append(ui.results_list, &item_class, &empty,
                                                       NULL, ELM_GENLIST_ITEM_NONE, NULL, NULL);

        if (item) elm_object_item_disabled_set(item, EINA_TRUE);
     }
   evas_object_size_hint_min_set(ui.results_size, 1,
                                 (Evas_Coord) ((count ? MIN(count * 32, 180) : 32) *
                                               elm_config_scale_get()));
   if (!evas_object_visible_get(ui.results_panel))
     {
        elm_box_pack_after(ui.root, ui.results_panel, ui.header);
        evas_object_show(ui.results_panel);
     }
   free(text);
}

static Eina_Bool
_search_timeout(void *data EINA_UNUSED)
{
   ui.search_timer = NULL;
   _results_show(false);
   return ECORE_CALLBACK_CANCEL;
}

static void
_search_changed(void *data EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                void *event_info EINA_UNUSED)
{
   _search_cancel();
   ui.search_timer = ecore_timer_add(0.35, _search_timeout, NULL);
}

static void
_search(void *data EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event_info EINA_UNUSED)
{
   _search_cancel();
   _results_show(true);
}

static void
_search_key(void *data EINA_UNUSED, Evas *evas EINA_UNUSED, Evas_Object *obj,
            void *event_info)
{
   Evas_Event_Key_Down *key = event_info;

   if (!evas_object_visible_get(ui.results_panel)) return;
   if (!strcmp(key->keyname, "Escape"))
     {
        _results_hide();
        elm_object_focus_set(ui.search, EINA_TRUE);
        key->event_flags |= EVAS_EVENT_FLAG_ON_HOLD;
     }
   else if (obj == ui.search && !strcmp(key->keyname, "Down"))
     {
        Elm_Object_Item *item = elm_genlist_first_item_get(ui.results_list);

        if (item && !elm_object_item_disabled_get(item))
          {
             elm_object_item_focus_set(item, EINA_TRUE);
             key->event_flags |= EVAS_EVENT_FLAG_ON_HOLD;
          }
     }
}

static void
_results_add(Evas_Object *box)
{
   Evas_Object *size;

   ui.results_panel = elm_table_add(box);
   evas_object_size_hint_weight_set(ui.results_panel, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(ui.results_panel, EVAS_HINT_FILL, 0.5);
   evas_object_size_hint_padding_set(ui.results_panel, 12, 12, 0, 0);
   ui.results_size = size = evas_object_rectangle_add(evas_object_evas_get(box));
   evas_object_size_hint_weight_set(size, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_pass_events_set(size, EINA_TRUE);
   evas_object_color_set(size, 0, 0, 0, 0);
   elm_table_pack(ui.results_panel, size, 0, 0, 1, 1);
   ui.results_list = elm_genlist_add(ui.results_panel);
   elm_genlist_mode_set(ui.results_list, ELM_LIST_COMPRESS);
   elm_scroller_policy_set(ui.results_list, ELM_SCROLLER_POLICY_OFF, ELM_SCROLLER_POLICY_AUTO);
   elm_scroller_bounce_set(ui.results_list, EINA_FALSE, EINA_FALSE);
   evas_object_size_hint_align_set(ui.results_list, EVAS_HINT_FILL, EVAS_HINT_FILL);
   evas_object_size_hint_weight_set(ui.results_list, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_event_callback_add(ui.results_list, EVAS_CALLBACK_KEY_DOWN, _search_key, NULL);
   elm_table_pack(ui.results_panel, ui.results_list, 0, 0, 1, 1);
   evas_object_show(ui.results_list);
}

static void
_about_show(void)
{
   elements_about_show(&ui.about, ui.theme_view);
}

static bool
_theme_set(Elements_Theme theme)
{
   static const char *names[] = { "menu", "search", "refresh" };

   if (ui.theme_view)
     {
        if (!elements_theme_apply(ui.theme_view, theme)) return false;
     }
   else if (theme != ELEMENTS_THEME_DEFAULT)
     return false;
   ui.preferences.theme = theme;
   elements_theme_entry_set(ui.theme_view, ui.search, _(SEARCH_GUIDE));
   elements_theme_icon_set(ui.theme_view, ui.app_icon, "app");
   if (!ui.have_forecast) elements_theme_icon_set(ui.theme_view, ui.current.icon, "unknown");

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(names); i++)
     {
        Evas_Object *button = ui.toolbar_buttons[i];
        Evas_Object *icon = elm_object_part_content_get(button, "icon");

        if (icon) elements_theme_button_set(ui.theme_view, button, icon, names[i]);
     }
   _style_sync();
   return true;
}

static const char *
_preferences_changed(const Elements_Preferences *requested)
{
   bool theme_changed = requested->theme != ui.preferences.theme;
   bool units_changed = requested->units != ui.preferences.units;

   if (theme_changed && !_theme_set(requested->theme)) return _("Could not load this theme");
   ui.preferences.theme = requested->theme;
   ui.preferences.units = requested->units;
   ui.preferences.weather_effects = requested->weather_effects;
   if (ui.have_forecast && (theme_changed || units_changed)) _forecast_show(&ui.forecast);
   _effects_update();

   ui.save_failed = !elements_config_save(&ui.place, &ui.preferences);
   return ui.save_failed ? _("Could not save the settings") : NULL;
}

static void
_menu_show(void *data EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event_info EINA_UNUSED)
{
   elements_settings_show(ui.settings);
}

static void
_window_size_record(Evas_Object *win)
{
   Evas_Coord width, height;
   double scale = elm_config_scale_get();

   if (!evas_object_visible_get(win) || elm_win_maximized_get(win) ||
       elm_win_fullscreen_get(win) || elm_win_iconified_get(win)) return;

   evas_object_geometry_get(win, NULL, NULL, &width, &height);
   width = (Evas_Coord) lround(fmin(INT_MAX, width / scale));
   height = (Evas_Coord) lround(fmin(INT_MAX, height / scale));
   if (width < 2 || height < 2 ||
       (width == ui.preferences.window_width && height == ui.preferences.window_height)) return;

   ui.preferences.window_width = width;
   ui.preferences.window_height = height;
   ui.window_size_dirty = true;
}

/* Windows at least this wide (in unscaled pixels) get the two-column dashboard. */
#define ELEMENTS_WIDE_WIDTH 900

static void
_wide_update(Evas_Object *win)
{
   Evas_Coord width;
   bool wide;

   evas_object_geometry_get(win, NULL, NULL, &width, NULL);
   wide = width >= (Evas_Coord) (ELEMENTS_WIDE_WIDTH * elm_config_scale_get());
   if (wide == ui.wide) return;
   ui.wide = wide;
   _dashboard_arrange();
}

static void
_window_resized(void *data EINA_UNUSED, Evas *canvas EINA_UNUSED, Evas_Object *win,
                void *event EINA_UNUSED)
{
   _wide_update(win);
   _window_size_record(win);
}

static void
_window_size_save(Evas_Object *win)
{
   if (!win) return;
   _window_size_record(win);
   if (ui.window_size_dirty && elements_config_save(&ui.place, &ui.preferences))
     ui.window_size_dirty = false;
}

static void
_window_deleted(void *data EINA_UNUSED, Evas *evas EINA_UNUSED,
                Evas_Object *obj, void *event_info EINA_UNUSED)
{
   _window_size_save(obj);
   if (ui.about) evas_object_del(ui.about);
   ui.win = NULL;
}

Eina_Bool
elements_ui_show(void)
{
   Evas_Object *root, *background, *dashboard, *scroll, *layout, *header, *section;
   double scale = elm_config_scale_get();
   int width, height;

   ui.win = elm_win_add(NULL, "elements", ELM_WIN_BASIC);
   if (!ui.win) return EINA_FALSE;
   elm_win_title_set(ui.win, "Elements");
   background = elm_bg_add(ui.win);
   evas_object_size_hint_weight_set(background, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(background, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_win_resize_object_add(ui.win, background);
   evas_object_show(background);
   ui.app_icon = elm_image_add(ui.win);
   elements_theme_icon_set(ui.theme_view, ui.app_icon, "app");
   elm_win_icon_object_set(ui.win, ui.app_icon);
   elm_win_autodel_set(ui.win, EINA_TRUE);
   evas_object_event_callback_add(ui.win, EVAS_CALLBACK_DEL, _window_deleted, NULL);

   ui.root = root = _box_add(ui.win, EINA_FALSE, 7);
   evas_object_size_hint_weight_set(root, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(root, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_win_resize_object_add(ui.win, root);

   ui.header = header = _box_add(root, EINA_TRUE, 6);
   evas_object_size_hint_padding_set(header, 12, 12, 9, 0);
   ui.toolbar_buttons[0] = _icon_button_add(header, "menu", _("Settings"), _menu_show);
   _pack(header, ui.toolbar_buttons[0]);

   ui.search = elm_entry_add(header);
   elm_entry_single_line_set(ui.search, EINA_TRUE);
   elm_entry_scrollable_set(ui.search, EINA_TRUE);
   elm_object_part_text_set(ui.search, "guide", _(SEARCH_GUIDE));
   evas_object_size_hint_weight_set(ui.search, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(ui.search, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(ui.search, "activated", _search, NULL);
   evas_object_smart_callback_add(ui.search, "changed,user", _search_changed, NULL);
   evas_object_event_callback_add(ui.search, EVAS_CALLBACK_KEY_DOWN, _search_key, NULL);
   _pack(header, ui.search);
   ui.toolbar_buttons[1] = _icon_button_add(header, "search", _("Find place"), _search);
   _pack(header, ui.toolbar_buttons[1]);
   ui.toolbar_buttons[2] = _icon_button_add(header, "refresh", _("Refresh forecast"), _update);
   _pack(header, ui.toolbar_buttons[2]);
   _pack(root, header);
   _results_add(root);

   dashboard = elm_table_add(root);
   evas_object_size_hint_weight_set(dashboard, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(dashboard, EVAS_HINT_FILL, EVAS_HINT_FILL);
   evas_object_size_hint_padding_set(dashboard, 12, 12, 0, 9);
   scroll = elm_scroller_add(dashboard);
   elm_scroller_policy_set(scroll, ELM_SCROLLER_POLICY_OFF, ELM_SCROLLER_POLICY_AUTO);
   elm_scroller_content_min_limit(scroll, EINA_TRUE, EINA_FALSE);
   elm_scroller_movement_block_set(scroll, ELM_SCROLLER_MOVEMENT_BLOCK_HORIZONTAL);
   elm_scroller_bounce_set(scroll, EINA_FALSE, EINA_FALSE);
   evas_object_size_hint_weight_set(scroll, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(scroll, EVAS_HINT_FILL, EVAS_HINT_FILL);
   ui.dashboard_body = layout = elm_table_add(scroll);
   elm_table_padding_set(layout, 7, 7);
   evas_object_size_hint_weight_set(layout, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(layout, EVAS_HINT_FILL, 0.0);
   elm_object_content_set(scroll, layout);
   evas_object_show(layout);
   elm_table_pack(dashboard, scroll, 0, 0, 1, 1);
   evas_object_show(scroll);
   ui.effects = elements_effects_new(ui.win, dashboard);
   _pack(root, dashboard);

   ui.place = (Elements_Place) { "London, United Kingdom", 51.5074, -0.1278, "Europe/London" };
   ui.save_failed = !elements_config_load_or_create(&ui.place, &ui.preferences);

   ui.now_slot = _card_new(layout, NULL, &ui.now_box);
   ui.place_label = _label_add(ui.now_box, ui.place.name, true);
   ui.clock = _label_add(ui.now_box, "", false);
   ui.spinner = elements_theme_spinner_add(ui.now_box);
   ui.status = elm_label_add(layout);
   ui.forecast_now = _box_add(ui.now_box, EINA_FALSE, 7);
   _current_add(ui.forecast_now);

   ui.hourly_card = _card_new(layout, _("Next 24 hours"), &section);
   _plain_add(section, _separator_add(section));
   _plain_add(section, _label_add(section, _("Next 24 hours"), true));
   ui.hourly = _strip_add(section);
   elm_box_padding_set(ui.hourly, 0, 0); /* ELGRAPH: la curva empalma entre columnas */
   _hourly_layout_update(ui.wide && _card_mode());
   ui.daily_card = _card_new(layout, _("Daily outlook"), &section);
   _plain_add(section, _separator_add(section));
   _plain_add(section, _label_add(section, _("Daily outlook"), true));
   ui.outlook = _strip_add(section);
   ui.outlook_scroll = evas_object_data_get(ui.outlook, "elements.scroll");
   ui.outlook_table = elm_table_add(section);
   evas_object_size_hint_weight_set(ui.outlook_table, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(ui.outlook_table, EVAS_HINT_FILL, 0.0);
   _pack(section, ui.outlook_table);
   ui.outlook_box = section;
   evas_object_data_set(ui.outlook_scroll, "elements.packed", ui.outlook_scroll);
   evas_object_data_set(ui.outlook_table, "elements.packed", ui.outlook_table);

   ui.settings = elements_settings_new(ui.win, &ui.preferences, _preferences_changed,
                                      _about_show);
   ui.theme_view = elements_theme_view_new(ui.win, background, ui.root, ui.header,
                                           ui.toolbar_buttons[0]);
   if (!elements_theme_name_get(ui.preferences.theme) || !_theme_set(ui.preferences.theme))
     _theme_set(ELEMENTS_THEME_DEFAULT);

   _place_timezone_set();
   ui.clock_timer = ecore_timer_add(10.0, _clock_tick, NULL);
   evas_object_show(root);
   width = ui.preferences.window_width ? ui.preferences.window_width : 800;
   height = ui.preferences.window_height ? ui.preferences.window_height :
            (ui.preferences.theme == ELEMENTS_THEME_DEFAULT ? 580 :
             ui.preferences.theme == ELEMENTS_THEME_CLARITY ? 720 : 620);
   evas_object_resize(ui.win, (Evas_Coord) lround(fmin(INT_MAX, width * scale)),
                      (Evas_Coord) lround(fmin(INT_MAX, height * scale)));
   _wide_update(ui.win);
   evas_object_event_callback_add(ui.win, EVAS_CALLBACK_RESIZE, _window_resized, NULL);
   evas_object_show(ui.win);
   _update(NULL, NULL, NULL);
   return EINA_TRUE;
}

void
elements_ui_shutdown(void)
{
   _window_size_save(ui.win);
   elements_request_free(ui.request);
   ui.request = NULL;
   _search_cancel();
   if (ui.clock_timer) ecore_timer_del(ui.clock_timer);
   if (ui.zone) ucal_close(ui.zone);
   elements_settings_free(ui.settings);
   elements_effects_free(ui.effects);
   elements_theme_view_free(ui.theme_view);
   elements_places_shutdown();
}
