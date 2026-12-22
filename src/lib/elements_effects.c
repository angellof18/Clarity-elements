#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "elements_effects.h"

#define ELEMENTS_EFFECT_DROPS 82
#define ELEMENTS_EFFECT_CLOUDS 5
#define ELEMENTS_EFFECT_BOLTS 7
#define ELEMENTS_CLOUD_WIDTH 288
#define ELEMENTS_CLOUD_HEIGHT 96
#define ELEMENTS_DISC_SIZE 256

typedef struct
{
   Evas_Object *object;
   double x, y, depth;
   bool snow;
} Elements_Effect_Drop;

struct _Elements_Effects
{
   Evas_Object *win;
   Evas_Object *overlay;
   Evas_Smart *smart;
   Evas_Object *clouds[ELEMENTS_EFFECT_CLOUDS];
   Evas_Object *bolts[ELEMENTS_EFFECT_BOLTS];
   Evas_Object *disc;
   Elements_Effect_Drop drops[ELEMENTS_EFFECT_DROPS];
   Elements_Weather weather;
   Ecore_Timer *timer;
   uint32_t random;
   double time, last, strike, next_strike;
   bool night;
};

static double
_random_get(Elements_Effects *effects)
{
   effects->random = effects->random * UINT32_C(1664525) + UINT32_C(1013904223);
   return (effects->random >> 8) / 16777216.0;
}

static void
_opacity_set(Evas_Object *object, int alpha)
{
   evas_object_color_set(object, alpha, alpha, alpha, alpha);
}

static uint32_t
_pixel_get(int r, int g, int b, int a)
{
   return ((uint32_t) a << 24) | ((uint32_t) (r * a / 255) << 16) |
          ((uint32_t) (g * a / 255) << 8) | (uint32_t) (b * a / 255);
}

static Evas_Object *
_sprite_add(Elements_Effects *effects, const uint32_t *pixels, int width, int height)
{
   Evas *canvas = evas_object_evas_get(effects->overlay);
   Evas_Object *sprite = evas_object_image_filled_add(canvas);

   evas_object_image_size_set(sprite, width, height);
   evas_object_image_alpha_set(sprite, EINA_TRUE);
   evas_object_image_smooth_scale_set(sprite, EINA_TRUE);
   evas_object_image_data_copy_set(sprite, (void *) pixels);
   evas_object_smart_member_add(sprite, effects->overlay);
   evas_object_pass_events_set(sprite, EINA_TRUE);
   evas_object_show(sprite);
   return sprite;
}

static Evas_Object *
_line_add(Elements_Effects *effects)
{
   Evas *canvas = evas_object_evas_get(effects->overlay);
   Evas_Object *line = evas_object_line_add(canvas);

   evas_object_smart_member_add(line, effects->overlay);
   evas_object_pass_events_set(line, EINA_TRUE);
   evas_object_show(line);
   return line;
}

static void
_clouds_add(Elements_Effects *effects, bool fog)
{
   uint32_t pixels[ELEMENTS_CLOUD_WIDTH * ELEMENTS_CLOUD_HEIGHT];

   for (int y = 0; y < ELEMENTS_CLOUD_HEIGHT; y++)
     for (int x = 0; x < ELEMENTS_CLOUD_WIDTH; x++)
       {
          double dx = x / (double) (ELEMENTS_CLOUD_WIDTH - 1);
          double dy = y / (double) (ELEMENTS_CLOUD_HEIGHT - 1);
          double fade = sin(M_PI * dx) * sin(M_PI * dy);
          double shape = fog ? fade * fade :
                         fade * fade * (0.7 + 0.3 * cos(5 * M_PI * dx + 2 * dy));

          pixels[y * ELEMENTS_CLOUD_WIDTH + x] = _pixel_get(166, 193, 213, (int) (shape * 255));
       }

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->clouds); i++)
     effects->clouds[i] = _sprite_add(effects, pixels, ELEMENTS_CLOUD_WIDTH, ELEMENTS_CLOUD_HEIGHT);
}

static double
_unit(double value)
{
   return value < 0 ? 0 : value > 1 ? 1 : value;
}

/* Drawn at 256x256 with anti-aliased edges: the sprite is scaled up to a few hundred pixels,
 * so a 40x40 bitmap showed visible steps. The shape and opacity are the same as before. */
static void
_disc_add(Elements_Effects *effects)
{
   uint32_t *pixels = malloc(sizeof(uint32_t) * ELEMENTS_DISC_SIZE * ELEMENTS_DISC_SIZE);
   double k = ELEMENTS_DISC_SIZE / 40.0;

   if (!pixels) return;
   for (int y = 0; y < ELEMENTS_DISC_SIZE; y++)
     for (int x = 0; x < ELEMENTS_DISC_SIZE; x++)
       {
          double dx = x + 0.5 - ELEMENTS_DISC_SIZE / 2.0;
          double dy = y + 0.5 - ELEMENTS_DISC_SIZE / 2.0;
          double radius = hypot(dx, dy);
          double opacity;

          if (effects->night)
            {
               opacity = 225 * _unit(13 * k - radius + 0.5) *
                         _unit(hypot(dx - 6 * k, dy + 4 * k) - 12 * k + 0.5);
               pixels[y * ELEMENTS_DISC_SIZE + x] = _pixel_get(204, 216, 255, (int) opacity);
            }
          else
            {
               double core = _unit((10 * k - radius) / k + 0.5);
               double halo = (19 * k - radius) / k * 12;

               halo = halo < 0 ? 0 : halo > 255 ? 255 : halo;
               opacity = core * 225 + (1 - core) * halo;
               pixels[y * ELEMENTS_DISC_SIZE + x] = _pixel_get(255, 209, 118, (int) opacity);
            }
       }
   effects->disc = _sprite_add(effects, pixels, ELEMENTS_DISC_SIZE, ELEMENTS_DISC_SIZE);
   free(pixels);
}

static void
_drops_add(Elements_Effects *effects)
{
   uint32_t flake[9 * 9] = { 0 };

   for (int p = 1; p < 8; p++)
     {
        flake[p * 9 + 4] = _pixel_get(220, 239, 255, 245);
        flake[4 * 9 + p] = _pixel_get(220, 239, 255, 245);
        flake[p * 9 + p] = _pixel_get(220, 239, 255, 205);
        flake[p * 9 + 8 - p] = _pixel_get(220, 239, 255, 205);
     }
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->drops); i++)
     {
        Elements_Effect_Drop *drop = &effects->drops[i];

        drop->snow = effects->weather == ELEMENTS_WEATHER_SNOW ||
                     (effects->weather == ELEMENTS_WEATHER_SLEET && i % 2 == 0);
        drop->object = drop->snow ? _sprite_add(effects, flake, 9, 9) : _line_add(effects);
        drop->x = _random_get(effects);
        drop->y = _random_get(effects);
        drop->depth = 0.35 + _random_get(effects) * 0.65;
     }
}

static void
_strike_draw(Elements_Effects *effects, int x, int y, int width, int height)
{
   if (effects->time >= effects->next_strike)
     {
        int bx = x + width * (0.58 + 0.3 * _random_get(effects));
        int by = y;

        for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->bolts); i++)
          {
             int nx = bx + width * (0.1 * _random_get(effects) - 0.05);
             int ny = by + height / 21;

             evas_object_line_xy_set(effects->bolts[i], bx, by, nx, ny);
             bx = nx;
             by = ny;
          }
        effects->strike = effects->time;
        effects->next_strike = effects->time + 8 + 7 * _random_get(effects);
     }

   double age = effects->time - effects->strike;
   int alpha = age < 0.30 ? (int) (125 * (1 - age / 0.30)) : 0;

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->bolts); i++)
     evas_object_color_set(effects->bolts[i], alpha * 4 / 5, alpha * 9 / 10, alpha, alpha);
}

static Eina_Bool
_animate(void *data)
{
   Elements_Effects *effects = data;
   double now = ecore_loop_time_get();
   double dt = MAX(0.0, MIN(now - effects->last, 0.08));
   bool fog = effects->weather == ELEMENTS_WEATHER_FOG;
   int x, y, width, height;

   effects->last = now;
   evas_object_geometry_get(effects->overlay, &x, &y, &width, &height);
   if (width <= 0 || height <= 0 || elm_win_iconified_get(effects->win))
     return ECORE_CALLBACK_RENEW;
   effects->time += dt;

   if (effects->disc)
     {
        int size = MIN(width, height) / 4;
        double drift = sin(effects->time * 0.23) * 0.012;

        evas_object_move(effects->disc, x + (0.76 + drift) * width, y + height / 24);
        evas_object_resize(effects->disc, size, size);
        _opacity_set(effects->disc, 64 + 12 * sin(effects->time * 0.75));
     }

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->clouds); i++)
     {
        Evas_Object *cloud = effects->clouds[i];
        double position = fmod(i * 0.33 + effects->time * (fog ? 0.023 : 0.015), 1.7) - 0.7;

        if (!cloud) break;
        evas_object_move(cloud, x + position * width,
                         y + height * (fog ? 0.12 + 0.13 * i : 0.05 + 0.07 * (i % 3)));
        evas_object_resize(cloud, width * (fog ? 0.75 : 0.43), height / (fog ? 3 : 5));
        _opacity_set(cloud, fog ? 105 : 78);
     }

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->drops); i++)
     {
        Elements_Effect_Drop *drop = &effects->drops[i];
        int px, py, size, alpha;
        double sway = sin(effects->time * 2 + i) * 18;

        if (!drop->object) break;
        drop->x -= dt * (drop->snow ? 20 + sway : 120) * drop->depth / width;
        drop->y += dt * (drop->snow ? 68 : 470) * drop->depth / height;
        if (drop->x < -0.04) drop->x += 1.08;
        if (drop->y > 1.04)
          {
             drop->y = -0.04;
             drop->x = _random_get(effects);
          }

        px = x + drop->x * width;
        py = y + drop->y * height;
        if (drop->snow)
          {
             size = 4 + drop->depth * 8;
             evas_object_move(drop->object, px, py);
             evas_object_resize(drop->object, size, size);
             _opacity_set(drop->object, 135 * drop->depth);
          }
        else
          {
             size = 8 + 12 * drop->depth;
             alpha = 145 * drop->depth;
             evas_object_line_xy_set(drop->object, px, py, px - size / 4, py + size);
             evas_object_color_set(drop->object, alpha * 2 / 3, alpha * 5 / 6, alpha, alpha);
          }
     }

   if (effects->weather == ELEMENTS_WEATHER_THUNDER)
     _strike_draw(effects, x, y, width, height);
   return ECORE_CALLBACK_RENEW;
}

static void
_clip_update(void *data, Evas *canvas EINA_UNUSED, Evas_Object *overlay,
             void *event EINA_UNUSED)
{
   Elements_Effects *effects = data;
   Evas_Object *clipper = evas_object_smart_clipped_clipper_get(overlay);
   int x, y, width, height;

   evas_object_geometry_get(overlay, &x, &y, &width, &height);
   evas_object_move(clipper, x, y);
   evas_object_resize(clipper, width, height);
   if (effects->weather != ELEMENTS_WEATHER_UNKNOWN) _animate(effects);
}

static void
_timer_stop(Elements_Effects *effects)
{
   if (!effects->timer) return;
   ecore_timer_del(effects->timer);
   effects->timer = NULL;
}

static void
_overlay_deleted(void *data, Evas *canvas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                 void *event EINA_UNUSED)
{
   Elements_Effects *effects = data;

   _timer_stop(effects);
   effects->overlay = NULL;
}

static void
_sprites_clear(Elements_Effects *effects)
{
   _timer_stop(effects);
   evas_object_hide(effects->overlay);
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->drops); i++)
     {
        if (effects->drops[i].object) evas_object_del(effects->drops[i].object);
        effects->drops[i].object = NULL;
     }
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->clouds); i++)
     {
        if (effects->clouds[i]) evas_object_del(effects->clouds[i]);
        effects->clouds[i] = NULL;
     }
   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->bolts); i++)
     {
        if (effects->bolts[i]) evas_object_del(effects->bolts[i]);
        effects->bolts[i] = NULL;
     }
   if (effects->disc) evas_object_del(effects->disc);
   effects->disc = NULL;
}

Elements_Effects *
elements_effects_new(Evas_Object *win, Evas_Object *dashboard)
{
   Elements_Effects *effects = calloc(1, sizeof(*effects));

   if (!effects) return NULL;
   effects->smart = evas_smart_class_new(evas_object_smart_clipped_class_get());
   if (!effects->smart)
     {
        free(effects);
        return NULL;
     }
   effects->overlay = evas_object_smart_add(evas_object_evas_get(dashboard), effects->smart);
   if (!effects->overlay)
     {
        evas_smart_free(effects->smart);
        free(effects);
        return NULL;
     }
   effects->win = win;
   effects->random = (uint32_t) (ecore_time_get() * 1000.0) | 1;
   evas_object_size_hint_weight_set(effects->overlay, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(effects->overlay, EVAS_HINT_FILL, EVAS_HINT_FILL);
   evas_object_pass_events_set(effects->overlay, EINA_TRUE);
   evas_object_event_callback_add(effects->overlay, EVAS_CALLBACK_MOVE, _clip_update, effects);
   evas_object_event_callback_add(effects->overlay, EVAS_CALLBACK_RESIZE, _clip_update, effects);
   evas_object_event_callback_add(effects->overlay, EVAS_CALLBACK_DEL, _overlay_deleted, effects);
   elm_table_pack(dashboard, effects->overlay, 0, 0, 1, 1);
   return effects;
}

void
elements_effects_set(Elements_Effects *effects, const Elements_Conditions *conditions)
{
   Elements_Weather weather = conditions ? conditions->weather : ELEMENTS_WEATHER_UNKNOWN;
   bool night = conditions && conditions->night;

   if (!effects || !effects->overlay || (effects->weather == weather && effects->night == night))
     return;
   _sprites_clear(effects);
   effects->weather = weather;
   effects->night = night;
   if (weather == ELEMENTS_WEATHER_UNKNOWN) return;

   if (weather == ELEMENTS_WEATHER_CLEAR || weather == ELEMENTS_WEATHER_PARTLY_CLOUDY)
     _disc_add(effects);
   if (weather != ELEMENTS_WEATHER_CLEAR)
     _clouds_add(effects, weather == ELEMENTS_WEATHER_FOG);
   if (weather == ELEMENTS_WEATHER_RAIN || weather == ELEMENTS_WEATHER_SLEET ||
       weather == ELEMENTS_WEATHER_SNOW || weather == ELEMENTS_WEATHER_THUNDER)
     _drops_add(effects);
   if (weather == ELEMENTS_WEATHER_THUNDER)
     for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(effects->bolts); i++)
       effects->bolts[i] = _line_add(effects);

   effects->time = 0;
   effects->last = ecore_loop_time_get();
   effects->strike = -10;
   effects->next_strike = 2 + 3 * _random_get(effects);
   evas_object_show(effects->overlay);
   _clip_update(effects, NULL, effects->overlay, NULL);
   effects->timer = ecore_timer_add(1.0 / 30, _animate, effects);
}

void
elements_effects_free(Elements_Effects *effects)
{
   if (!effects) return;
   _timer_stop(effects);
   if (effects->overlay) evas_object_del(effects->overlay);
   evas_smart_free(effects->smart);
   free(effects);
}
