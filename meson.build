project('elements', 'c',
  version : files('VERSION'),
  meson_version : '>=0.58',
  default_options : ['c_std=gnu11', 'warning_level=2'],
)

i18n = import('i18n')
elements_intl_dep = dependency('intl')

elements_config = configuration_data()
elements_config.set_quoted('ELEMENTS_VERSION', meson.project_version())

elements_config.set_quoted('ELEMENTS_PLACES_FILE',
  get_option('prefix') / get_option('datadir') / 'elements' / 'places' / 'elements_places.eet')
elements_config.set_quoted('ELEMENTS_BUILD_PLACES_FILE',
  meson.project_build_root() / 'data' / 'places' / 'elements_places.eet')

elements_config.set_quoted('ELEMENTS_THEME_DIR',
  get_option('prefix') / get_option('datadir') / 'elements' / 'themes')
elements_config.set_quoted('ELEMENTS_BUILD_THEME_DIR',
  meson.project_build_root() / 'data' / 'themes')

elements_config.set_quoted('ELEMENTS_LOCALE_DIR', get_option('prefix') / get_option('localedir'))

configure_file(output : 'elements_build_config.h', configuration : elements_config)

subdir('po')
subdir('data')
subdir('src/lib')
subdir('src/bin')

install_data('AUTHORS', 'COPYING', install_dir : get_option('datadir') / 'doc' / 'elements')
