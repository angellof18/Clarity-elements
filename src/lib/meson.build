elements_json_dep = dependency('json-c')
elements_con_dep = dependency('ecore-con')
elements_icu_deps = [dependency('icu-i18n'), dependency('icu-uc')]
elements_math_dep = meson.get_compiler('c').find_library('m')
elements_elementary_dep = dependency('elementary', version : '>=1.26')

elements_forecast = static_library('elements_forecast',
  ['elements_forecast.c', 'elements_request.c'],
  include_directories : include_directories('../..'),
  dependencies : [elements_json_dep, elements_con_dep, elements_math_dep, elements_intl_dep, dependency('ecore')] + elements_icu_deps,
)
elements_forecast_dep = declare_dependency(link_with : elements_forecast)

elements_ui = static_library('elements_ui',
  ['elements_ui.c', 'elements_intl.c', 'elements_about.c', 'elements_settings.c', 'elements_config.c', 'elements_effects.c', 'elements_places.c', 'elements_theme.c', 'elements_window.c'] + elements_catalog_source,
  include_directories : include_directories('../..'),
  dependencies : [elements_elementary_dep, elements_forecast_dep, dependency('eet'), dependency('edje'), dependency('ecore-evas'),
                  dependency('efreet'), dependency('ecore-file'), elements_math_dep, elements_intl_dep] + elements_icu_deps,
)
elements_ui_dep = declare_dependency(
  link_with : elements_ui,
  include_directories : include_directories('.'),
  dependencies : [elements_elementary_dep, elements_forecast_dep, elements_con_dep],
)
