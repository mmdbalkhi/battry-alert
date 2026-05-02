project(
  'battery-alert',
  'c',
  meson_version : '>= 1.3.0',
  version : '0.1',
  default_options: [
    'buildtype=release',
    'optimization=3',
    'warning_level=2',
    'c_std=c11'
  ]
)

libnotify = dependency('libnotify')

executable(
  'battery-alert',
  'battery_alert.c',
  dependencies: libnotify,
  install: true
)
