# Changed for Paneport on 2026-12-03: builds the Unix side for iOS as well (build-ios.txt), uses the host's 16 KiB pages on arm64, gives the ARM64X modules an entry point that leaves x18 alone, and links the C++ runtime into them.
# Changed for Paneport on 2026-12-22: gives the 32-bit modules the 16 KiB pages of the ARM64 host that runs them, and asks for their linker maps.
project('dxmt', ['c', 'cpp'], version : 'v0.1', meson_version: '>=1.3.0', default_options : [ 
  'cpp_std=c++20', 
  'warning_level=2', 
  'build.cpp_std=c++20',
  'b_ndebug=if-release',
])

fs = import('fs')

dxmt_crossbuild = meson.is_cross_build()
# Only the Unix side is built for iOS, and there the host machine is the one that it runs on.
dxmt_ios = dxmt_crossbuild and host_machine.system() == 'darwin'
# The Unix side is built for the build machine when the host machine is Windows.
dxmt_unix_native = dxmt_crossbuild and not dxmt_ios

cpp = meson.get_compiler('cpp')
cc = meson.get_compiler('c')
clang = meson.get_compiler('c', native: true)
clangpp = meson.get_compiler('cpp', native: true)

cpu_family = host_machine.cpu_family()

dxmt_include_dirs = [
  './include',
  './libs'
]

dxmt_native_include_dirs = [
  './include/native/windows',
  './include/native/directx',
]

if not dxmt_crossbuild or dxmt_ios
  dxmt_include_dirs += dxmt_native_include_dirs
endif

source_prefix_path = fs.relative_to(
    meson.project_source_root(),
    meson.project_build_root()
)

compiler_args = [
  '-Wimplicit-fallthrough',
  # gcc
  '-Wno-missing-field-initializers',
  '-Wno-unused-parameter',
  '-Wno-cast-function-type', # Needed for GetProcAddress.
  # clang
  '-Wno-unused-private-field',
  '-Wno-microsoft-exception-spec',
  '-Wno-extern-c-compat',
  '-Wno-unused-const-variable',
  '-Wno-missing-braces',
  '-fblocks',
  '-fmacro-prefix-map=' + source_prefix_path + '/=',
]

if cpu_family == 'x86'
  compiler_args += [
    '-msse',
    '-msse2',
    '-msse3',
    '-mfpmath=sse',
  ]
endif

native_compiler_args = [
  '-Wimplicit-fallthrough',
  '-Wno-unused-parameter',
  '-Wno-unused-private-field',
  '-Wno-unused-const-variable',
  '-Wno-missing-braces',
  '-fblocks',
]

link_args = []

compiler_args += [
  '-DNOMINMAX',
  '-D_WIN32_WINNT=0xa00',
]

link_args += [
  '-static',
  # -static is sufficient for clang, while c runtime will be linked to api-ms-win-crt-* (ucrt)
  # '-static-libgcc',
  # '-static-libstdc++',
  # We need to set the section alignment for debug symbols to
  # work properly as well as avoiding a memcpy from the Wine loader.
  '-Wl,--file-alignment=4096',
]

# Wine's built-in back traces only work with dwarf4 symbols
if get_option('debug')
  compiler_args += [
    '-gdwarf-4',
  ]
endif

dxmt_include_path = include_directories(dxmt_include_dirs)
dxmt_native_include_path = include_directories(dxmt_native_include_dirs)

if not fs.is_file('include/native/directx/d3d11.h')
  error('Don\'t forget to clone submodules. `git submodule update --init --recursive`')
endif

if dxmt_unix_native
  res_ext = '.o'
  wrc = find_program('windres')
  wrc_generator = generator(wrc,
    output    : [ '@BASENAME@' + res_ext ],
    arguments : [ '-i', '@INPUT@', '-o', '@OUTPUT@' ],
  )
else
  wrc           = find_program('touch')
  wrc_generator = generator(wrc, output : [ '@BASENAME@_ignored.h' ], arguments : [ '@OUTPUT@' ] )
endif

xcrun = find_program('xcrun')

# The platform of the Metal functions that DXMT compiles at build time. The shader converter
# links some of them into the shaders it generates, so the targets match air_platform.hpp.
if dxmt_ios
  metal_sdk = 'iphoneos'
  metal_args = ['-std=metal3.1', '--target=air64-apple-ios17.0']
else
  metal_sdk = 'macosx'
  metal_args = ['-std=metal3.1', '--target=air64-apple-macos14.0']
endif

metalir_generator = generator(xcrun,
  output    : [ '@BASENAME@.air'],
  arguments : [ '-sdk', metal_sdk, 'metal', '-o', '@OUTPUT@', '-c', '@INPUT@', '@EXTRA_ARGS@'],
)

metallib_generator = generator(xcrun,
  output    : [ '@BASENAME@.metallib'],
  arguments : [ '-sdk', metal_sdk, 'metallib', '-o', '@OUTPUT@', '@INPUT@'],
)

xxd = find_program('xxd')

hexdump_generator = generator(xxd,
  output    : [ '@BASENAME@.h'],
  arguments : [ '-n', '@BASENAME@', '-i', '@INPUT@', '@OUTPUT@'],
)

# The library of DXMT's own Metal functions, which the Unix side holds for its platform.
dxmt_command_header = hexdump_generator.process(
  metallib_generator.process(
    metalir_generator.process('src/dxmt/dxmt_command.metal', extra_args: metal_args)))

dxmt_debug = get_option('dxmt_debug')

if dxmt_debug
add_project_arguments('-DDXMT_DEBUG=1', language: 'cpp')
endif

# Metal takes memory without a copy only at the page size of the host, 16 KiB on arm64. The 32-bit
# modules run on such a host too, under an emulator. An x86-64 host takes the larger size as well.
add_project_arguments('-DDXMT_PAGE_SIZE=' + (cpu_family == 'x86_64' ? '4096' : '16384'), language: 'cpp')

dxmt_version = vcs_tag(
  command: ['git', 'describe', '--always'],
  input:  'version.h.in',
  output: 'version.h',
)

if dxmt_ios
  add_project_arguments(cpp.get_supported_arguments(native_compiler_args), language: 'cpp')
  add_project_arguments(cc.get_supported_arguments(native_compiler_args), language: 'c')
  subdir('libs')
  subdir('src/airconv')
  subdir('src/winemetal/unix')
  subdir_done()
endif

if dxmt_crossbuild
  wine_builtin_dll = get_option('wine_builtin_dll')

  if cpu_family == 'x86'
    # Enable stdcall fixup on 32-bit
    link_args += [
      '-Wl,--enable-stdcall-fixup',
      '-Wl,--kill-at',
    ]
    # Fix stack alignment issues with mingw on 32-bit
    compiler_args += [
      '-mpreferred-stack-boundary=2'
    ]
    if wine_builtin_dll
      windows_native_install_dir = 'i386-windows'
    else
      windows_native_install_dir = 'syswow64'
    endif
    windows_builtin_install_dir = 'i386-windows'
  elif cpu_family == 'x86_64'
    if wine_builtin_dll
      windows_native_install_dir = 'x86_64-windows'
    else
      windows_native_install_dir = 'system32'
    endif
    windows_builtin_install_dir = 'x86_64-windows'
  elif cpu_family == 'aarch64'
    if wine_builtin_dll
      windows_native_install_dir = 'aarch64-windows'
    else
      windows_native_install_dir = 'system32'
    endif
    windows_builtin_install_dir = 'aarch64-windows'
  else
    error('invalid cpu family')
  endif

  unix_install_dir = cpu_family + '-unix'
else
  wine_builtin_dll = false
  windows_native_install_dir = ''
endif

native_compiler_arch = cpu_family == 'aarch64' ? 'arm64' : 'x86_64'

add_project_arguments(cpp.get_supported_arguments(compiler_args), language: 'cpp')
add_project_arguments(clangpp.get_supported_arguments(native_compiler_args), language: 'cpp', native: true)
add_project_arguments(cc.get_supported_arguments(compiler_args), language: 'c')
add_project_arguments(clang.get_supported_arguments(native_compiler_args), language: 'c', native: true)
add_project_link_arguments(cpp.get_supported_link_arguments(link_args), language: 'cpp')
add_project_link_arguments(cc.get_supported_link_arguments(link_args), language: 'c')
if dxmt_crossbuild
  add_project_arguments(['-arch', native_compiler_arch], language: 'c',  native: true)
  add_project_arguments(['-arch', native_compiler_arch], language: 'cpp',  native: true)
  add_project_link_arguments(['-arch', native_compiler_arch], language: 'cpp',  native: true)
endif

# The ARM64X modules have an entry point of their own, because the toolchain's reads x18.
dllcrt_src = []
if dxmt_unix_native and cpu_family == 'aarch64'
  dllcrt_src = files('src/util/dllcrt_win32.c')
  # Not through get_supported_link_arguments, whose test program needs the startup object. That
  # test also refused -static for this target, and the modules then imported libc++.dll and
  # libunwind.dll, which no Windows has.
  add_project_link_arguments('-nostartfiles', '-static', '-Wl,--file-alignment=4096', language: ['c', 'cpp'])
endif

# A module's linker map names every object of the toolchain that is in it. Paneport's build checks
# the maps of the modules that it ships, and an x86-64 build is not one of them.
link_maps = dxmt_unix_native and cpu_family != 'x86_64'

subdir('libs')
subdir('src')

if get_option('enable_tests')
subdir('tests')
endif
