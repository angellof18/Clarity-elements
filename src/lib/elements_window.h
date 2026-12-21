#ifndef ELEMENTS_WINDOW_H
#define ELEMENTS_WINDOW_H

#include <Elementary.h>
#include <stdbool.h>

#define ELEMENTS_WINDOW_GROUP "elements/window"
#define ELEMENTS_WINDOW_CONTENT "elements.content"
#define ELEMENTS_WINDOW_MENU "elements.menu"

Evas_Object *elements_window_frame_new(Evas_Object *win, const char *path, bool dialog);
void elements_window_controls_add(Evas_Object *frame, Evas_Object *win, const char *path, bool dialog);
void elements_window_frame_attach(Evas_Object *win, Evas_Object *frame,
                                  Evas_Object *content, Evas_Object *menu);
void elements_window_frame_detach(Evas_Object *win, Evas_Object *frame);
void elements_window_native_restore(Evas_Object *win);

#endif
