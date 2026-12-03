# Changed for Paneport on 2026-12-03: builds for iOS, and holds the library of DXMT's own Metal functions.
winemetal_unix_src = [
  'winemetal_unix.c',
  'cache.c',
]

if dxmt_ios
  winemetal_unix_src += 'winemetal_ios.c'
endif

if dxmt_ios
  ntdll_so = join_paths(get_option('wine_ios_unix_path'), 'ntdll.so')
elif wine_build_path != ''
  winemac_so = join_paths(wine_build_path, 'dlls/winemac.drv/winemac.so')
  ntdll_so = join_paths(wine_build_path, 'dlls/ntdll/ntdll.so')
elif wine_install_path != ''
  winemac_so = join_paths(wine_install_path, 'lib/wine', unix_install_dir, 'winemac.so')
  ntdll_so = join_paths(wine_install_path, 'lib/wine', unix_install_dir, 'ntdll.so')
else
  error('One of the options -Dwine_build_path or -Dwine_install_path is required')
endif

if dxmt_ios
  winemetal_unix_ld_args = [
    '-Wl,-install_name,@rpath/winemetal.so', '-Wl,-headerpad_max_install_names',
    ntdll_so,
    '-framework', 'CoreFoundation', '-framework', 'Metal', '-framework', 'MetalFX',
    '-framework', 'Foundation', '-framework', 'CoreGraphics', '-framework', 'QuartzCore',
    '-lsqlite3',
  ]
else
winemetal_unix_ld_args = [
  '-Wl,-install_name,@rpath/winemetal.so', '-Wl,-headerpad_max_install_names',
  winemac_so, ntdll_so,
  '-weak_framework', 'CoreFoundation', '-weak_framework', 'Metal',
  '-framework', 'MetalFX', '-weak_framework', 'Foundation',
  '-weak_framework', 'CoreGraphics', '-weak_framework', 'QuartzCore',
  '-weak_framework', 'ColorSync',  '-weak_framework', 'Cocoa',
  '-lsqlite3',
]
endif
winemetal_unix_link_depends = []

shared_library('winemetal', winemetal_unix_src, dxmt_command_header,
  name_prefix         : '',
  dependencies        : [ airconv_dep_darwin ],
  include_directories : dxmt_include_path,
  c_args              : ['-ObjC'],
  link_args           : winemetal_unix_ld_args,
  native              : dxmt_unix_native,
  name_suffix         : 'so',
  install_rpath       : '',
  build_rpath         : '@loader_path/:@loader_path/../../',
  override_options    : { 'b_asneeded' : false },
)

if not dxmt_ios
meson.add_install_script(
  'install.sh', get_option('strip').to_string(), unix_install_dir, 
  install_tag: 'runtime'
)
endif
