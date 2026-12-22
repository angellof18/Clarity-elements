#include <Edje.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elements_intl.h"
#include "elements_build_config.h"
#include "elements_theme.h"
#include "elements_window.h"

typedef enum
{
   ELEMENTS_SURFACE,
   ELEMENTS_CHROME,
   ELEMENTS_PANEL,
   ELEMENTS_ALTERNATE,
   ELEMENTS_EDGE,
   ELEMENTS_INK,
   ELEMENTS_MUTED,
   ELEMENTS_ACCENT,
   ELEMENTS_SELECTED,
   ELEMENTS_TRANSPARENT,
   ELEMENTS_PALETTE_COUNT
} Elements_Palette_Role;

typedef struct
{
   int r, g, b, a;
} Elements_Color;

typedef struct
{
   const char *name;
   Elements_Palette_Role role;
} Elements_Color_Class;

static const Elements_Color_Class color_classes[] =
{
   { "/bg/normal/background", ELEMENTS_SURFACE },
   { "/bg/normal/scroller/base", ELEMENTS_TRANSPARENT },
   { "/bg/normal/button", ELEMENTS_PANEL },
   { "/bg/disabled/button", ELEMENTS_ALTERNATE },
   { "/bg/pressed/button", ELEMENTS_SELECTED },
   { "/fg/normal/button", ELEMENTS_INK },
   { "/fg/disabled/button", ELEMENTS_MUTED },
   { "/fg/pressed/button", ELEMENTS_INK },
   { "/bg/normal/entry", ELEMENTS_PANEL },
   { "/bg/normal/entry/selection", ELEMENTS_SELECTED },
   { "/bg/selected/entry/focus", ELEMENTS_ACCENT },
   { "/fg/normal/entry/text", ELEMENTS_INK },
   { "/fg/normal/entry/text/guide", ELEMENTS_MUTED },
   { "/fg/disabled/entry/text", ELEMENTS_MUTED },
   { "/fg/disabled/entry/text/guide", ELEMENTS_MUTED },
   { "/fg/normal/entry/cursor", ELEMENTS_ACCENT },
   { "/fg/normal/entry/anchor", ELEMENTS_ACCENT },
   { "/fg/normal/entry/handler/start", ELEMENTS_ACCENT },
   { "/fg/normal/entry/handler/end", ELEMENTS_ACCENT },
   { "/bg/normal/list", ELEMENTS_SURFACE },
   { "/bg-alt/normal/list", ELEMENTS_ALTERNATE },
   { "/bg/normal/list/item", ELEMENTS_PANEL },
   { "/bg-alt/normal/list/item", ELEMENTS_ALTERNATE },
   { "/bg/selected/list/item", ELEMENTS_SELECTED },
   { "/fg/normal/list/item", ELEMENTS_INK },
   { "/fg/selected/list/item", ELEMENTS_INK },
   { "/fg/disabled/list/item", ELEMENTS_MUTED },
   { "/bg/normal/menu/base", ELEMENTS_PANEL },
   { "/bg/normal/menu/bar", ELEMENTS_CHROME },
   { "/bg/normal/hover/base", ELEMENTS_PANEL },
   { "/bg/selected/menu/item/base", ELEMENTS_SELECTED },
   { "/fg/normal/menu/item/text", ELEMENTS_INK },
   { "/fg/selected/menu/item/text", ELEMENTS_INK },
   { "/fg/disabled/menu/item/text", ELEMENTS_MUTED },
   { "/fg/normal/menu/item/arrow", ELEMENTS_MUTED },
   { "/fg/selected/menu/item/arrow", ELEMENTS_ACCENT },
   { "/fg/normal/separator/menu", ELEMENTS_EDGE },
   { "/bg/normal/popup/base", ELEMENTS_ALTERNATE },
   { "/fg/normal/radio/text", ELEMENTS_INK },
   { "/fg/selected/radio/text", ELEMENTS_INK },
   { "/fg/disabled/radio/text", ELEMENTS_MUTED },
   { "/bg/normal/radio/base", ELEMENTS_PANEL },
   { "/fg/normal/radio/radio", ELEMENTS_ACCENT },
   { "/fg/selected/radio/radio", ELEMENTS_ACCENT },
   { "/fg/normal/check/text", ELEMENTS_INK },
   { "/fg/disabled/check/text", ELEMENTS_MUTED },
   { "/bg/normal/check/base", ELEMENTS_PANEL },
   { "/fg/normal/check/check", ELEMENTS_ACCENT },
   { "/bg/normal/toggle/base", ELEMENTS_PANEL },
   { "/bg/selected/toggle/base", ELEMENTS_SELECTED },
   { "/fg/normal/toggle/button", ELEMENTS_INK },
   { "/fg/normal/toggle/text", ELEMENTS_INK },
   { "/fg/normal/toggle/text/on", ELEMENTS_INK },
   { "/fg/normal/toggle/text/off", ELEMENTS_MUTED },
   { "/fg/normal/popup/text", ELEMENTS_INK },
   { "/fg/normal/popup/text/title", ELEMENTS_INK },
   { "/fg/normal/text", ELEMENTS_INK },
   { "/fg/disabled/text", ELEMENTS_MUTED },
   { "/fg/normal/icon", ELEMENTS_INK },
   { "/fg/normal/separator/horizontal", ELEMENTS_EDGE },
   { "/fg/normal/separator/vertical", ELEMENTS_EDGE },
   { "/fg/normal/scroller/bar/horizontal", ELEMENTS_EDGE },
   { "/fg/normal/scroller/bar/vertical", ELEMENTS_EDGE },
   { "/fg/disabled/scroller/bar/horizontal", ELEMENTS_EDGE },
   { "/fg/disabled/scroller/bar/vertical", ELEMENTS_EDGE },
   { "/fg/pressed/scroller/bar/horizontal", ELEMENTS_ACCENT },
   { "/fg/pressed/scroller/bar/vertical", ELEMENTS_ACCENT },
   { "/bg/normal/slider/base", ELEMENTS_PANEL },
   { "/bg/disabled/slider/base", ELEMENTS_ALTERNATE },
   { "/fg/normal/slider/bar", ELEMENTS_ACCENT },
   { "/fg/disabled/slider/bar", ELEMENTS_EDGE },
   { "/fg/normal/slider/knob", ELEMENTS_MUTED },
   { "/fg/pressed/slider/knob", ELEMENTS_ACCENT },
   { "/fg/disabled/slider/knob", ELEMENTS_EDGE },
   { "/fg/normal/slider/text", ELEMENTS_INK },
   { "/fg/normal/slider/text/units", ELEMENTS_MUTED },
   { "/fg/normal/slider/indicator", ELEMENTS_INK },
   { "/dim/normal/slider/indicator", ELEMENTS_CHROME },
   { "/fg/normal/progress/busy/1", ELEMENTS_ACCENT },
   { "/fg/normal/progress/busy/2", ELEMENTS_MUTED },
   { "/fg/normal/progress/busy/3", ELEMENTS_EDGE },
   { "/bg/normal/progress/base/wheel", ELEMENTS_TRANSPARENT },
   { "/dim/normal/tooltip", ELEMENTS_CHROME },
   { "/fg/normal/tooltip/text", ELEMENTS_INK },
};

typedef struct
{
   bool exists;
   Elements_Color colors[3];
} Elements_Saved_Color;

struct _Elements_Theme_View
{
   Evas_Object *win;
   Evas_Object *background;
   Evas_Object *root;
   Evas_Object *header;
   Evas_Object *menu_button;
   Evas_Object *frame;
   Ecore_Event_Handler *config_changed;
   Elements_Theme theme;
   char path[4096];
   Elements_Color palette[ELEMENTS_PALETTE_COUNT];
   Elements_Saved_Color saved[EINA_C_ARRAY_LENGTH(color_classes)];
};

static const struct
{
   const char *name;
   const char *slug;
} themes[ELEMENTS_THEME_COUNT] =
{
   [ELEMENTS_THEME_DEFAULT] = { N_("Default Elementary"), "default" },
   [ELEMENTS_THEME_MIDNIGHT] = { N_("Midnight"), "midnight" },
   [ELEMENTS_THEME_ATELIER] = { N_("Atelier"), "atelier" },
   [ELEMENTS_THEME_CRAZY_LAB] = { N_("Crazy Lab"), "crazy_lab" },
   [ELEMENTS_THEME_OBSERVATORY] = { N_("Observatory"), "observatory" },
   [ELEMENTS_THEME_CLARITY] = { N_("Clarity"), "clarity" },
};

const char *
elements_theme_name_get(Elements_Theme theme)
{
   if ((unsigned int) theme >= ELEMENTS_THEME_COUNT) return NULL;
   return _(themes[theme].name);
}

bool
elements_theme_native(Elements_Theme theme)
{
   return theme == ELEMENTS_THEME_DEFAULT || theme == ELEMENTS_THEME_CLARITY;
}

static bool
_archive_has_theme(Elements_Theme theme, const char *path)
{
   return edje_file_group_exists(path, elements_theme_native(theme) ?
                                 "elements/icon/app" : ELEMENTS_WINDOW_GROUP);
}

static bool
_archive_get(Elements_Theme theme, char *path, size_t size)
{
   const char *slug = themes[theme].slug;

   if (snprintf(path, size, "%s/elements_%s.edj", ELEMENTS_BUILD_THEME_DIR, slug) < (int) size &&
       _archive_has_theme(theme, path)) return true;
   return snprintf(path, size, "%s/%s/elements_%s.edj", ELEMENTS_THEME_DIR, slug, slug) < (int) size &&
          _archive_has_theme(theme, path);
}

const char *
elements_theme_path_get(const Elements_Theme_View *view)
{
   return view && *view->path ? view->path : NULL;
}

static bool
_palette_read(const char *path, Elements_Color *palette)
{
   static const char *keys[] =
   {
      "elements.surface", "elements.chrome", "elements.panel", "elements.alternate",
      "elements.edge", "elements.ink", "elements.muted", "elements.accent", "elements.selected"
   };

   palette[ELEMENTS_TRANSPARENT] = (Elements_Color) { 0 };
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(keys); i++)
     {
        char *value = edje_file_data_get(path, keys[i]);
        Elements_Color *c = &palette[i];
        bool valid = value && sscanf(value, "%d %d %d %d", &c->r, &c->g, &c->b, &c->a) == 4 &&
                     (unsigned int) c->r <= 255 && (unsigned int) c->g <= 255 &&
                     (unsigned int) c->b <= 255 && (unsigned int) c->a <= 255;

        free(value);
        if (!valid) return false;
     }
   return true;
}

Evas_Object *
elements_theme_swatch_add(Evas_Object *parent, Elements_Theme theme)
{
   Elements_Color palette[ELEMENTS_PALETTE_COUNT];
   Elements_Color color = {113, 123, 134, 255};
   char path[PATH_MAX];
   int size = ELM_SCALE_SIZE(10);

   if (!elements_theme_native(theme) && _archive_get(theme, path, sizeof(path)) &&
       _palette_read(path, palette))
     color = palette[theme == ELEMENTS_THEME_ATELIER ? ELEMENTS_ALTERNATE : ELEMENTS_ACCENT];

   if (theme == ELEMENTS_THEME_CLARITY) color = (Elements_Color) { 74, 144, 226, 255 };
   Evas_Object *swatch = evas_object_rectangle_add(evas_object_evas_get(parent));
   evas_object_color_set(swatch, color.r, color.g, color.b, color.a);
   evas_object_size_hint_min_set(swatch, size, size);
   evas_object_size_hint_max_set(swatch, size, size);
   evas_object_show(swatch);
   return swatch;
}

static void
_palette_capture(Elements_Theme_View *view)
{
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(color_classes); i++)
     {
        Elements_Saved_Color *saved = &view->saved[i];
        Elements_Color *c = saved->colors;

        saved->exists = edje_color_class_get(color_classes[i].name,
                                             &c[0].r, &c[0].g, &c[0].b, &c[0].a,
                                             &c[1].r, &c[1].g, &c[1].b, &c[1].a,
                                             &c[2].r, &c[2].g, &c[2].b, &c[2].a);
     }
}

static void
_palette_apply(const Elements_Theme_View *view)
{
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(color_classes); i++)
     {
        Elements_Color c = view->palette[color_classes[i].role];

        edje_color_class_set(color_classes[i].name, c.r, c.g, c.b, c.a,
                             c.r, c.g, c.b, c.a, c.r, c.g, c.b, c.a);
     }
   edje_color_class_apply();
}

static void
_palette_restore(const Elements_Theme_View *view)
{
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(color_classes); i++)
     {
        const Elements_Saved_Color *saved = &view->saved[i];
        const Elements_Color *c = saved->colors;

        if (saved->exists)
          edje_color_class_set(color_classes[i].name, c[0].r, c[0].g, c[0].b, c[0].a,
                               c[1].r, c[1].g, c[1].b, c[1].a,
                               c[2].r, c[2].g, c[2].b, c[2].a);
        else
          edje_color_class_del(color_classes[i].name);
     }
   edje_color_class_apply();
}

/* CLARITY-THEME: colours of the cards come from the desktop palette (read from a private
 * Elementary theme object, so the probe never sees our own overrides). */
static void
_clarity_colors_set(const Elements_Theme_View *view)
{
   static const char *const names[] = { "/bg/normal/entry", ":fg", ":selected" };
   int rgb[3][3] = { { 0x1c, 0x26, 0x3a }, { 0xe0, 0xe9, 0xf8 }, { 0x7b, 0xb1, 0xff } };

   if (view && view->win)
     {
        Elm_Theme *probe = elm_theme_new();
        Evas_Object *layout, *edje = NULL;

        elm_theme_set(probe, elm_theme_get(NULL));
        layout = elm_layout_add(view->win);
        elm_object_theme_set(layout, probe);
        if (elm_layout_theme_set(layout, "button", "base", "default"))
          edje = elm_layout_edje_get(layout);
        for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(names); i++)
          {
             int c[12];

             if (edje && edje_object_color_class_get(edje, names[i], &c[0], &c[1], &c[2], &c[3],
                                                     &c[4], &c[5], &c[6], &c[7],
                                                     &c[8], &c[9], &c[10], &c[11]))
               {
                  rgb[i][0] = c[0];
                  rgb[i][1] = c[1];
                  rgb[i][2] = c[2];
               }
          }
        evas_object_del(layout);
        elm_theme_free(probe);
     }
   edje_color_class_set("elements.card", rgb[0][0], rgb[0][1], rgb[0][2], 235,
                        255, 255, 255, 255, 255, 255, 255, 255);
   edje_color_class_set("elements.card.line", rgb[1][0], rgb[1][1], rgb[1][2], 46,
                        255, 255, 255, 255, 255, 255, 255, 255);
   edje_color_class_set("elements.card.title", rgb[2][0], rgb[2][1], rgb[2][2], 255,
                        255, 255, 255, 255, 255, 255, 255, 255);
   edje_color_class_set("elements.glyph", rgb[1][0], rgb[1][1], rgb[1][2], 255,
                        255, 255, 255, 255, 255, 255, 255, 255);
   edje_color_class_apply();
}

static void
_clarity_colors_clear(void)
{
   edje_color_class_del("elements.card");
   edje_color_class_del("elements.card.line");
   edje_color_class_del("elements.card.title");
   edje_color_class_del("elements.glyph");
   edje_color_class_apply();
}

Evas_Object *
elements_theme_card_add(Evas_Object *parent, bool titled)
{
   static char path[4096];
   Evas_Object *card;

   if (!*path && !_archive_get(ELEMENTS_THEME_CLARITY, path, sizeof(path)))
     {
        path[0] = '\0';
        return NULL;
     }
   card = elm_layout_add(parent);
   if (!card) return NULL;
   if (!elm_layout_file_set(card, path, titled ? "elements/card/titled" : "elements/card"))
     {
        evas_object_del(card);
        return NULL;
     }
   evas_object_size_hint_weight_set(card, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(card, EVAS_HINT_FILL, 0);
   evas_object_show(card);
   return card;
}

static Eina_Bool
_desktop_config_changed(void *data, int type EINA_UNUSED, void *event EINA_UNUSED)
{
   Elements_Theme_View *view = data;

   if (view->frame)
     {
        _palette_capture(view);
        _palette_apply(view);
     }
   else if (view->theme == ELEMENTS_THEME_CLARITY)
     _clarity_colors_set(view);
   return ECORE_CALLBACK_PASS_ON;
}

void
elements_theme_archive_icon_set(Evas_Object *image, const char *name, const char *path)
{
   static char default_path[4096];
   char group[64];

   snprintf(group, sizeof(group), "elements/icon/%s", name);
   if (*path && elm_image_file_set(image, path, group)) return;
   if (!*default_path &&
       !_archive_get(ELEMENTS_THEME_DEFAULT, default_path, sizeof(default_path)))
     {
        default_path[0] = '\0';
        return;
     }
   elm_image_file_set(image, default_path, group);
}

void
elements_theme_icon_set(const Elements_Theme_View *view, Evas_Object *image, const char *name)
{
   static char clarity_path[4096];
   const char *path = view ? view->path : "";

   /* Clarity is native (no archive of its own in view->path) but has its own icons: the glyphs
    * take the desktop foreground colour. */
   if (view && view->theme == ELEMENTS_THEME_CLARITY)
     {
        if (!*clarity_path && !_archive_get(ELEMENTS_THEME_CLARITY, clarity_path, sizeof(clarity_path)))
          clarity_path[0] = '\0';
        path = clarity_path;
     }
   elements_theme_archive_icon_set(image, name, path);
}

void
elements_theme_button_set(const Elements_Theme_View *view, Evas_Object *button,
                          Evas_Object *image, const char *name)
{
   const char *style = "default";

   if (view && !elements_theme_native(view->theme))
     style = button == view->menu_button ? "elements/window-control" : "elements/control";
   elm_object_style_set(button, style);
   elements_theme_icon_set(view, image, name);
}

Evas_Object *
elements_theme_spinner_add(Evas_Object *parent)
{
   Evas_Object *spinner = elm_progressbar_add(parent);

   elm_object_style_set(spinner, "wheel");
   elm_progressbar_pulse_set(spinner, EINA_TRUE);
   return spinner;
}

void
elements_theme_entry_set(const Elements_Theme_View *view, Evas_Object *entry, const char *guide)
{
   if (evas_object_data_del(entry, "elements.entry-style"))
     elm_entry_text_style_user_pop(entry);
   if (!view || elements_theme_native(view->theme))
     {
        elm_object_part_text_set(entry, "guide", guide);
        return;
     }

   Elements_Color ink = view->palette[ELEMENTS_INK];
   Elements_Color muted = view->palette[ELEMENTS_MUTED];
   char style[64], markup[256];

   snprintf(style, sizeof(style), "DEFAULT='color=#%02x%02x%02x'", ink.r, ink.g, ink.b);
   elm_entry_text_style_user_push(entry, style);
   evas_object_data_set(entry, "elements.entry-style", entry);
   snprintf(markup, sizeof(markup), "<color=#%02x%02x%02x>%s</color>",
            muted.r, muted.g, muted.b, guide);
   elm_object_part_text_set(entry, "guide", markup);
}

static void
_theme_window_deleted(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                      void *event EINA_UNUSED)
{
   Elements_Theme_View *view = data;

   view->win = NULL;
}

Elements_Theme_View *
elements_theme_view_new(Evas_Object *win, Evas_Object *background, Evas_Object *root,
                        Evas_Object *header, Evas_Object *menu_button)
{
   Elements_Theme_View *view = calloc(1, sizeof(*view));

   if (!view) return NULL;
   view->win = win;
   view->background = background;
   evas_object_event_callback_add(win, EVAS_CALLBACK_DEL, _theme_window_deleted, view);
   view->root = root;
   view->header = header;
   view->menu_button = menu_button;
   view->config_changed = ecore_event_handler_add(ELM_EVENT_CONFIG_ALL_CHANGED,
                                                  _desktop_config_changed, view);
   return view;
}

bool
elements_theme_apply(Elements_Theme_View *view, Elements_Theme theme)
{
   Evas_Object *frame = NULL;
   char path[sizeof(view->path)] = "";
   Elements_Color palette[ELEMENTS_PALETTE_COUNT];
   bool had_frame = false;

   if (!view || (unsigned int) theme >= ELEMENTS_THEME_COUNT) return false;
   if (theme == view->theme) return true;
   if (!elements_theme_native(theme))
     {
        if (!_archive_get(theme, path, sizeof(path)) || !_palette_read(path, palette)) return false;
        frame = elements_window_frame_new(view->win, path, false);
        if (!frame) return false;
        elm_theme_overlay_add(NULL, path);
        elements_window_controls_add(frame, view->win, path, false);
     }

   had_frame = view->frame != NULL;
   if (had_frame)
     {
        elements_window_frame_detach(view->win, view->frame);
        elm_theme_overlay_del(NULL, view->path);
     }
   else if (frame)
     {
        _palette_capture(view);
        elm_box_unpack(view->header, view->menu_button);
        elm_win_resize_object_del(view->win, view->root);
     }

   view->frame = frame;
   view->theme = theme;
   snprintf(view->path, sizeof(view->path), "%s", path);
   if (frame)
     {
        memcpy(view->palette, palette, sizeof(view->palette));
        _palette_apply(view);
        evas_object_hide(view->background);
        elements_window_frame_attach(view->win, frame, view->root, view->menu_button);
     }
   else if (had_frame)
     {
        _palette_restore(view);
        elements_window_native_restore(view->win);
        evas_object_show(view->background);
        elm_box_pack_start(view->header, view->menu_button);
        elm_win_resize_object_add(view->win, view->root);
        evas_object_show(view->root);
     }
   if (theme == ELEMENTS_THEME_CLARITY) _clarity_colors_set(view);
   evas_object_show(view->menu_button);
   return true;
}

void
elements_theme_view_free(Elements_Theme_View *view)
{
   if (!view) return;
   if (view->config_changed) ecore_event_handler_del(view->config_changed);
   if (view->win)
     {
        evas_object_event_callback_del_full(view->win, EVAS_CALLBACK_DEL,
                                            _theme_window_deleted, view);
     }
   if (view->frame)
     {
        elm_theme_overlay_del(NULL, view->path);
        _palette_restore(view);
     }
   _clarity_colors_clear();
   free(view);
}
