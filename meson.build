# Builds the Mac OS 9 (PowerPC) app "Rage 128 1080p Patcher" with Retro68:
#   C sources --gcc--> XCOFF --MakePEF--> PEF --Rez--> MacBinary application
#
#   meson setup build --cross-file cross/retro68-ppc.ini
#   meson compile -C build
project('macos9-rage-patch', 'c',
  version : '0.1',
  meson_version : '>= 1.1.0',
  default_options : [
    'buildtype=plain',
    'optimization=2',
    'debug=false',
    'warning_level=1',     # -Wall
  ],
)

if not meson.is_cross_build()
  error('This project only builds with the Retro68 cross file: ' +
        'meson setup build --cross-file cross/retro68-ppc.ini')
endif

add_project_arguments('-Wno-pointer-sign', language : 'c')

makepef = find_program('makepef')
rez = find_program('rez')
rincludes = meson.get_external_property('rincludes')

xcoff = executable('Rage1080Patcher', 'src/ati_main.c', 'src/atitiming.c',
  name_suffix : 'xcoff',
)

pef = custom_target('Rage1080Patcher.pef',
  input : xcoff,
  output : 'Rage1080Patcher.pef',
  command : [makepef, '@INPUT@', '-o', '@OUTPUT@'],
)

custom_target('Rage1080Patcher.bin',
  input : [files('src/app.r'), pef],
  output : 'Rage1080Patcher.bin',
  command : [rez, '@INPUT0@', '-I' + rincludes,
             '-DCFRAG_NAME="Rage 128 1080p Patcher"',
             '-o', '@OUTPUT@', '-t', 'APPL', '-c', 'Rg18',
             '--data', '@INPUT1@'],
  build_by_default : true,
)
