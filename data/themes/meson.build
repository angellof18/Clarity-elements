elements_edje_cc = find_program('edje_cc')
elements_icon_assets = files('common/elements_icons.edc') + elements_icon_sources
elements_chrome_assets = files('common/elements_theme.edc', 'common/elements_window_shadow.png',
                              'common/elements_control_shape.svg', 'common/elements_scroller.edc')

foreach theme : ['default', 'observatory', 'midnight', 'atelier', 'crazy_lab', 'clarity']
  name = 'elements_' + theme
  assets = elements_icon_assets
  if theme == 'clarity'
    assets += files(theme / 'elements_card.svg', theme / 'elements_card_line.svg')
    assets += files(theme / 'elements_glyph_menu.svg')
    assets += files(theme / 'elements_glyph_search.svg')
    assets += files(theme / 'elements_glyph_refresh.svg')
    assets += files(theme / 'elements_glyph_close.svg')
    assets += files(theme / 'elements_glyph_minimize.svg')
    assets += files(theme / 'elements_glyph_maximize.svg')
  elif theme != 'default'
    assets += elements_chrome_assets
    foreach piece : ['chassis'] + elements_weather_icons
      assets += files(theme / ('elements_' + piece + '.svg'))
    endforeach
  endif

  custom_target(name,
    input : theme / (name + '.edc'),
    output : name + '.edj',
    command : [elements_edje_cc, '-id', meson.current_source_dir() / theme,
               '-id', meson.current_source_dir() / 'common',
               '-id', meson.current_source_dir() / '..' / 'icons', '@INPUT@', '@OUTPUT@'],
    depend_files : assets,
    install : true,
    install_mode : 'rw-r--r--',
    install_dir : get_option('datadir') / 'elements' / 'themes' / theme,
  )
endforeach


install_data('AUTHORS.artwork', 'COPYING.equation',
  install_dir: get_option('datadir') / 'elements/themes')
