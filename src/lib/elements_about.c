#include <stdio.h>
#include <string.h>

#include "elements_intl.h"
#include "elements_about.h"
#include "elements_build_config.h"
#include "elements_window.h"

static void
_about_deleted(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
               void *event EINA_UNUSED)
{
   Evas_Object **dialog = data;

   *dialog = NULL;
}

static void
_about_key(void *data EINA_UNUSED, Evas *canvas EINA_UNUSED, Evas_Object *win, void *event)
{
   Evas_Event_Key_Down *key = event;

   if (!strcmp(key->keyname, "Escape"))
     {
        key->event_flags |= EVAS_EVENT_FLAG_ON_HOLD;
        evas_object_del(win);
     }
}

static void
_label_add(Evas_Object *box, const char *markup)
{
   Evas_Object *label = elm_label_add(box);

   elm_object_text_set(label, markup);
   elm_box_pack_end(box, label);
   evas_object_show(label);
}

void
elements_about_show(Evas_Object **dialog, const Elements_Theme_View *theme)
{
   const char *path = elements_theme_path_get(theme);
   Evas_Object *win, *frame = NULL, *box, *icon, *separator;
   double scale = elm_config_scale_get();
   char version[96];

   if (*dialog)
     {
        elm_win_iconified_set(*dialog, EINA_FALSE);
        elm_win_activate(*dialog);
        return;
     }

   win = elm_win_add(NULL, "elements-about", ELM_WIN_BASIC);
   if (!win) return;
   *dialog = win;
   elm_win_title_set(win, _("About Elements"));
   elm_win_icon_name_set(win, "elements");
   elm_win_autodel_set(win, EINA_TRUE);
   evas_object_event_callback_add(win, EVAS_CALLBACK_DEL, _about_deleted, dialog);
   if (evas_object_key_grab(win, "Escape", 0, 0, EINA_FALSE))
     evas_object_event_callback_add(win, EVAS_CALLBACK_KEY_DOWN, _about_key, NULL);

   box = elm_box_add(win);
   elm_box_padding_set(box, 0, (int) (7 * scale));
   evas_object_size_hint_weight_set(box, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(box, EVAS_HINT_FILL, EVAS_HINT_FILL);
   if (path) frame = elements_window_frame_new(win, path, true);
   if (frame)
     {
        elements_window_controls_add(frame, win, path, true);
        elements_window_frame_attach(win, frame, box, NULL);
     }
   else
     {
        Evas_Object *background = elm_bg_add(win);

        evas_object_size_hint_weight_set(background, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
        evas_object_size_hint_align_set(background, EVAS_HINT_FILL, EVAS_HINT_FILL);
        elm_win_resize_object_add(win, background);
        evas_object_show(background);
        elm_win_resize_object_add(win, box);
     }

   icon = elm_image_add(box);
   elements_theme_icon_set(theme, icon, "app");
   evas_object_size_hint_min_set(icon, 72 * scale, 72 * scale);
   elm_box_pack_end(box, icon);
   evas_object_show(icon);
   _label_add(box, "<b>Elements</b>");
   snprintf(version, sizeof(version), _("Version %s"), ELEMENTS_VERSION);
   _label_add(box, version);
   _label_add(box, _("Desktop weather for anywhere"));
   separator = elm_separator_add(box);
   elm_separator_horizontal_set(separator, EINA_TRUE);
   evas_object_size_hint_min_set(separator, 140 * scale, 0);
   elm_box_pack_end(box, separator);
   evas_object_show(separator);
   _label_add(box, "© 2026 <b>Alastair Poole</b>");
   _label_add(box, _("Forecasts from MET Norway via Enlightenment"));

   evas_object_show(box);
   evas_object_resize(win, 370 * scale, (frame ? 285 : 255) * scale);
   evas_object_show(win);
   elm_win_center(win, EINA_TRUE, EINA_TRUE);
}
