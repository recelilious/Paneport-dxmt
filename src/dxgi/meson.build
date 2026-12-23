# Changed for Paneport on 2026-12-03: adds dllcrt_win32.c and a linker map.
# Changed for Paneport on 2026-12-22: writes the linker map of a 32-bit build too.
dxgi_res = wrc_generator.process('version.rc')

dxgi_src = [
  'dxgi_adapter.cpp',
  'dxgi_factory.cpp',
  'dxgi_output.cpp',
  'dxgi_options.cpp',
  'dxgi.cpp',
]

dxgi_ld_args      = ['-L' + windows_native_install_dir] # a nice trick to force relink
if link_maps
  dxgi_ld_args += ['-Wl,-Map=' + join_paths(meson.current_build_dir(), 'dxgi.map')]
endif
dxgi_link_depends = []

dxgi_dll = shared_library('dxgi', dxgi_src, dxgi_res, dllcrt_src,
  name_prefix         : '',
  dependencies        : [ dxmt_dep, util_dep, winemetal_dep ],
  include_directories : [ dxmt_include_path ],
  install             : true,
  install_dir         : windows_native_install_dir,
  vs_module_defs      : 'dxgi.def',
  link_args           : dxgi_ld_args,
  link_depends        : [ dxgi_link_depends ],
)

dxgi_dep = declare_dependency(
  link_with           : [ dxgi_dll ],
  include_directories : [ dxmt_include_path, include_directories('.') ],
)

if wine_builtin_dll
custom_target('postprocess_libdxgi',
  input : dxgi_dll,
  output: 'dxgi.dll.postproc',
  command : [ winebuild, '--builtin', '@INPUT@' ],
  depends : dxgi_dll,
  build_by_default : true
)
endif
