elements_place_sources = files('elements_countries.csv')
foreach id : range(239)
  elements_place_sources += files('elements_@0@.csv'.format(id))
endforeach

elements_catalog_source = files('../../src/lib/elements_catalog.c')
elements_places_compiler = executable('elements_places_compile',
  files('elements_places_compile.c') + elements_catalog_source,
  include_directories : include_directories('../../src/lib'),
  dependencies : dependency('eet', native : true),
  native : true,
)

custom_target('elements_places',
  input : elements_place_sources,
  output : 'elements_places.eet',
  command : [elements_places_compiler, meson.current_source_dir(), '@OUTPUT@'],
  install : true,
  install_mode : 'rw-r--r--',
  install_dir : get_option('datadir') / 'elements' / 'places',
)

install_data('elements_COPYING', install_dir : get_option('datadir') / 'elements' / 'places')
