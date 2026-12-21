#include <Ecore_Evas.h>
#include <Edje.h>
#include <stdbool.h>

#include "elements_intl.h"
#include "elements_theme.h"
#include "elements_window.h"

static void
_window_minimize(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   elm_win_iconified_set(data, EINA_TRUE);
}

static void
_window_maximize(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   elm_win_maximized_set(data, !elm_win_maximized_get(data));
}

static void
_window_close(void *data, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   evas_object_del(data);
}

typedef struct
{
   const char *part;
   const char *cursor;
   Elm_Win_Move_Resize_Mode mode;
} Elements_Grip;

static void
_frame_drag(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
            void *event)
{
   Evas_Event_Mouse_Down *mouse = event;

   if (mouse->button != 1) return;
   if (mouse->flags & EVAS_BUTTON_DOUBLE_CLICK)
     _window_maximize(data, NULL, NULL);
   else
     elm_win_move_resize_start(data, ELM_WIN_MOVE_RESIZE_MOVE);
}

static void
_frame_resize(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj, void *event)
{
   const Elements_Grip *grip = data;
   Evas_Event_Mouse_Down *mouse = event;
   Evas_Object *win = evas_object_data_get(obj, "elements.win");

   if (mouse->button == 1 && !elm_win_maximized_get(win))
     elm_win_move_resize_start(win, grip->mode);
}

static void
_grip_enter(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj, void *event EINA_UNUSED)
{
   const Elements_Grip *grip = data;
   Evas_Object *win = evas_object_data_get(obj, "elements.win");
   Evas_Object *frame = evas_object_data_get(obj, "elements.frame");

   if (!elm_win_maximized_get(win)) elm_object_cursor_set(frame, grip->cursor);
}

static void
_grip_leave(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
            void *event EINA_UNUSED)
{
   elm_object_cursor_unset(data);
}

static void
_frame_bind(Evas_Object *frame, Evas_Object *win)
{
   static const Elements_Grip grips[] =
   {
      { "top", "top_side", ELM_WIN_MOVE_RESIZE_TOP },
      { "bottom", "bottom_side", ELM_WIN_MOVE_RESIZE_BOTTOM },
      { "left", "left_side", ELM_WIN_MOVE_RESIZE_LEFT },
      { "right", "right_side", ELM_WIN_MOVE_RESIZE_RIGHT },
      { "top_left", "top_left_corner", ELM_WIN_MOVE_RESIZE_TOP | ELM_WIN_MOVE_RESIZE_LEFT },
      { "top_right", "top_right_corner", ELM_WIN_MOVE_RESIZE_TOP | ELM_WIN_MOVE_RESIZE_RIGHT },
      { "bottom_left", "bottom_left_corner", ELM_WIN_MOVE_RESIZE_BOTTOM | ELM_WIN_MOVE_RESIZE_LEFT },
      { "bottom_right", "bottom_right_corner", ELM_WIN_MOVE_RESIZE_BOTTOM | ELM_WIN_MOVE_RESIZE_RIGHT },
   };
   Evas_Object *edje = elm_layout_edje_get(frame);
   Evas_Object *drag = (Evas_Object *) edje_object_part_object_get(edje, "drag");

   if (drag) evas_object_event_callback_add(drag, EVAS_CALLBACK_MOUSE_DOWN, _frame_drag, win);
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(grips); i++)
     {
        Evas_Object *part = (Evas_Object *) edje_object_part_object_get(edje, grips[i].part);

        if (!part) continue;
        evas_object_data_set(part, "elements.win", win);
        evas_object_data_set(part, "elements.frame", frame);
        evas_object_event_callback_add(part, EVAS_CALLBACK_MOUSE_DOWN, _frame_resize, &grips[i]);
        evas_object_event_callback_add(part, EVAS_CALLBACK_MOUSE_IN, _grip_enter, &grips[i]);
        evas_object_event_callback_add(part, EVAS_CALLBACK_MOUSE_OUT, _grip_leave, frame);
     }
}

void
elements_window_controls_add(Evas_Object *frame, Evas_Object *win, const char *path, bool dialog)
{
   static const struct
   {
      const char *name;
      const char *tooltip;
      const char *style;
      Evas_Smart_Cb callback;
   } controls[] =
   {
      { "minimize", N_("Minimize"), "elements/window-control", _window_minimize },
      { "maximize", N_("Maximize or restore"), "elements/window-control", _window_maximize },
      { "close", N_("Close"), "elements/window-close", _window_close }
   };
   Evas_Object *box = elm_box_add(frame);
   int icon_size = (int) (17 * elm_config_scale_get());

   elm_box_horizontal_set(box, EINA_TRUE);
   elm_box_padding_set(box, 3, 0);
   elm_box_align_set(box, 1.0, 0.5);
   for (size_t i = dialog ? 2 : 0; i < EINA_C_ARRAY_LENGTH(controls); i++)
     {
        Evas_Object *button = elm_button_add(box);
        Evas_Object *image = elm_image_add(button);

        evas_object_size_hint_min_set(image, icon_size, icon_size);
        elm_object_style_set(button, controls[i].style);
        elements_theme_archive_icon_set(image, controls[i].name, path);
        elm_object_part_content_set(button, "icon", image);
        elm_object_tooltip_text_set(button, _(controls[i].tooltip));
        elm_access_info_set(button, ELM_ACCESS_INFO, _(controls[i].tooltip));
        evas_object_smart_callback_add(button, "clicked", controls[i].callback, win);
        elm_box_pack_end(box, button);
        evas_object_show(button);
     }
   elm_layout_content_set(frame, "elements.controls", box);
   evas_object_show(box);
}

static void
_shadow_geometry_update(void *data EINA_UNUSED, Evas *canvas, Evas_Object *frame,
                        void *event EINA_UNUSED)
{
   Ecore_Evas *surface = ecore_evas_ecore_evas_get(canvas);
   Evas_Object *edje = elm_layout_edje_get(frame);
   Evas_Coord x, y, width, height, body_width, body_height;

   if (!surface) return;
   edje_object_calc_force(edje);
   evas_object_geometry_get(edje, NULL, NULL, &width, &height);
   if (edje_object_part_geometry_get(edje, "outline", &x, &y, &body_width, &body_height) &&
       x >= 0 && y >= 0 && body_width > 0 && body_height > 0 &&
       width >= x + body_width && height >= y + body_height)
     ecore_evas_shadow_geometry_set(surface, x, width - x - body_width,
                                   y, height - y - body_height);
}

static void
_window_state_changed(void *data, Evas_Object *win, void *event EINA_UNUSED)
{
   Evas_Object *frame = data;
   bool maximized = elm_win_maximized_get(win) || elm_win_fullscreen_get(win);

   elm_layout_signal_emit(frame, maximized ? "elements,maximized" : "elements,restored",
                          "elements");
   edje_object_message_signal_process(elm_layout_edje_get(frame));
   _shadow_geometry_update(NULL, evas_object_evas_get(frame), frame, NULL);
}

Evas_Object *
elements_window_frame_new(Evas_Object *win, const char *path, bool dialog)
{
   Evas_Object *frame = elm_layout_add(win);

   if (!frame) return NULL;
   if (!elm_layout_file_set(frame, path, dialog ? "elements/window/dialog" : ELEMENTS_WINDOW_GROUP))
     {
        evas_object_del(frame);
        return NULL;
     }
   elm_layout_text_set(frame, "title", elm_win_title_get(win));
   elm_layout_sizing_eval(frame);
   return frame;
}

void
elements_window_frame_attach(Evas_Object *win, Evas_Object *frame,
                             Evas_Object *content, Evas_Object *menu)
{
   elm_win_alpha_set(win, EINA_TRUE);
   elm_win_borderless_set(win, EINA_TRUE);
   evas_object_size_hint_weight_set(frame, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(frame, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_layout_content_set(frame, ELEMENTS_WINDOW_CONTENT, content);
   if (menu) elm_layout_content_set(frame, ELEMENTS_WINDOW_MENU, menu);
   elm_win_resize_object_add(win, frame);
   _frame_bind(frame, win);
   evas_object_event_callback_add(frame, EVAS_CALLBACK_RESIZE, _shadow_geometry_update, NULL);
   evas_object_smart_callback_add(win, "maximized", _window_state_changed, frame);
   evas_object_smart_callback_add(win, "unmaximized", _window_state_changed, frame);
   evas_object_smart_callback_add(win, "fullscreen", _window_state_changed, frame);
   evas_object_smart_callback_add(win, "unfullscreen", _window_state_changed, frame);
   _window_state_changed(frame, win, NULL);
   evas_object_show(content);
   evas_object_show(frame);
}

void
elements_window_frame_detach(Evas_Object *win, Evas_Object *frame)
{
   evas_object_smart_callback_del_full(win, "maximized", _window_state_changed, frame);
   evas_object_smart_callback_del_full(win, "unmaximized", _window_state_changed, frame);
   evas_object_smart_callback_del_full(win, "fullscreen", _window_state_changed, frame);
   evas_object_smart_callback_del_full(win, "unfullscreen", _window_state_changed, frame);
   elm_layout_content_unset(frame, ELEMENTS_WINDOW_MENU);
   elm_layout_content_unset(frame, ELEMENTS_WINDOW_CONTENT);
   elm_win_resize_object_del(win, frame);
   evas_object_del(frame);
}

void
elements_window_native_restore(Evas_Object *win)
{
   Ecore_Evas *surface = ecore_evas_ecore_evas_get(evas_object_evas_get(win));

   if (surface) ecore_evas_shadow_geometry_set(surface, 0, 0, 0, 0);
   elm_win_alpha_set(win, EINA_FALSE);
   elm_win_borderless_set(win, EINA_FALSE);
}
