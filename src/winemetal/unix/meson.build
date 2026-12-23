# Changed for Paneport on 2026-12-03: builds for iOS, and holds the library of DXMT's own Metal functions.
# Changed for Paneport on 2026-12-22: finds wine/unix_process.h, a header of Paneport's Wine fork, and builds winemetal_process.c.
winemetal_unix_src = [
  'winemetal_unix.c',
  'winemetal_process.c',
  'cache.c',
]

if dxmt_ios
  winemetal_unix_src += 'winemetal_ios.c'
endif

if dxmt_ios
  ntdll_so = join_paths(get_option('wine_ios_unix_path'), 'ntdll.so')
  # Wine's build for iOS installs no headers. Those of its install for macOS are the same.
  wine_include_path = join_paths(get_option('wine_install_path'), 'include')
elif wine_build_path != ''
  winemac_so = join_paths(wine_build_path, 'dlls/winemac.drv/winemac.so')
  ntdll_so = join_paths(wine_build_path, 'dlls/ntdll/ntdll.so')
  wine_include_path = join_paths(wine_build_path, 'include')
elif wine_install_path != ''
  winemac_so = join_paths(wine_install_path, 'lib/wine', unix_install_dir, 'winemac.so')
  ntdll_so = join_paths(wine_install_path, 'lib/wine', unix_install_dir, 'ntdll.so')
  wine_include_path = join_paths(wine_install_path, 'include')
else
  error('One of the options -Dwine_build_path or -Dwine_install_path is required')
endif
if not fs.is_file(join_paths(wine_include_path, 'wine/unix_process.h'))
  error('wine/unix_process.h is not in "' + wine_include_path + '": -Dwine_install_path must name an install of Paneport\'s Wine fork')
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
  c_args              : ['-ObjC', '-I' + wine_include_path],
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
