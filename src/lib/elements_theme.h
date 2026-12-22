#ifndef ELEMENTS_THEME_H
#define ELEMENTS_THEME_H

#include <Elementary.h>
#include <stdbool.h>

typedef enum
{
   ELEMENTS_THEME_DEFAULT,
   ELEMENTS_THEME_MIDNIGHT,
   ELEMENTS_THEME_ATELIER,
   ELEMENTS_THEME_OBSERVATORY,
   ELEMENTS_THEME_CRAZY_LAB,
   ELEMENTS_THEME_CLARITY,
   ELEMENTS_THEME_COUNT
} Elements_Theme;

typedef struct _Elements_Theme_View Elements_Theme_View;

const char *elements_theme_name_get(Elements_Theme theme);
Evas_Object *elements_theme_swatch_add(Evas_Object *parent, Elements_Theme theme);
const char *elements_theme_path_get(const Elements_Theme_View *view);
Elements_Theme_View *elements_theme_view_new(Evas_Object *win, Evas_Object *background,
                                             Evas_Object *root, Evas_Object *header,
                                             Evas_Object *menu_button);
bool elements_theme_apply(Elements_Theme_View *view, Elements_Theme theme);
void elements_theme_view_free(Elements_Theme_View *view);
void elements_theme_archive_icon_set(Evas_Object *image, const char *name, const char *path);
void elements_theme_icon_set(const Elements_Theme_View *view, Evas_Object *image, const char *name);
void elements_theme_button_set(const Elements_Theme_View *view, Evas_Object *button,
                               Evas_Object *image, const char *name);
Evas_Object *elements_theme_spinner_add(Evas_Object *parent);
void elements_theme_entry_set(const Elements_Theme_View *view, Evas_Object *entry,
                              const char *guide);
/* Themes that use the desktop's own window decorations and widgets (Default, Clarity). */
bool elements_theme_native(Elements_Theme theme);
/* Rounded card from the Clarity theme file; NULL if it is not installed. */
Evas_Object *elements_theme_card_add(Evas_Object *parent, bool titled);

#endif
