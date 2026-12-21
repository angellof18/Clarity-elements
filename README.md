# Elements

Elements is an Elementary desktop weather app with offline place search and forecasts from MET Norway via Enlightenment. It shows current conditions, the next 24 hours, and daily highs and lows in the selected place’s time zone.

## Screenshots

### Default

![Elements with the Default Elementary theme](docs/screenshots/elements-default.png)

### Graphite

![Elements with the Graphite theme](docs/screenshots/elements-graphite.png)

### Midnight

![Elements with the Midnight theme](docs/screenshots/elements-midnight.png)

### Brushed Aluminium

![Elements with the Brushed Aluminium theme](docs/screenshots/elements-brushed-aluminium.png)

## Build and install

Requires Meson, Ninja, GNU gettext, EFL 1.26+ with `edje_cc`, json-c, and ICU (icu-uc and icu-i18n).

```sh
meson setup build
meson compile -C build
meson install -C build
```
