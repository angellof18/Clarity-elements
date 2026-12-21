elements_weather_icons = ['clear', 'clear_night', 'partly_cloudy', 'partly_cloudy_night',
                          'cloudy', 'cloudy_night', 'fog', 'fog_night', 'rain', 'rain_night',
                          'sleet', 'sleet_night', 'snow', 'snow_night', 'thunder', 'thunder_night',
                          'unknown']
elements_icon_sources = files('elements.svg')
foreach icon : elements_weather_icons + ['menu', 'refresh', 'search', 'close', 'minimize', 'maximize']
  elements_icon_sources += files('elements_' + icon + '.svg')
endforeach
