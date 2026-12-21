subdir('icons')
subdir('places')
subdir('themes')

i18n.merge_file(
  input : 'elements.desktop',
  output : 'elements.desktop',
  type : 'desktop',
  po_dir : '../po',
  install : true,
  install_dir : get_option('datadir') / 'applications',
)
install_data('icons/elements.svg',
  install_dir : get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps')
