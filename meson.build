project('calendar', 'cpp',
  version : '0.1.0',
  default_options : [
    'cpp_std=c++20',
    'warning_level=2',
    'buildtype=release',
  ]
)

enki_dep = dependency('enki', required : true)
dbus_dep = dependency('dbus-1', required : false)

cal_deps = [enki_dep]
cal_args = ['-Wno-missing-field-initializers']

if dbus_dep.found()
  cal_deps += [dbus_dep]
  cal_args += ['-DCAL_HAS_DBUS=1']
endif

executable('calendar',
  sources : [
    'src/main.cpp',
    'src/core/calendar_model.cpp',
    'src/core/global_menu_exporter.cpp',
    'src/ui/controls.cpp',
    'src/ui/event_dialogs.cpp',
    'src/ui/calendar_views.cpp',
    'src/ui/calendar_shell.cpp',
  ],
  include_directories : include_directories('src'),
  cpp_args : cal_args,
  dependencies : cal_deps,
  install : true,
)

install_data('calendar.desktop',
  install_dir : get_option('datadir') / 'applications',
)

install_subdir('locales',
  install_dir : get_option('datadir') / 'calendar',
)
