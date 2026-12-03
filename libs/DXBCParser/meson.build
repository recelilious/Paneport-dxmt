# Changed for Paneport on 2026-12-03: builds for iOS.
dxbc_parser_src = files([
  'DXBCUtils.cpp',
  'BlobContainer.cpp',
  'ShaderBinary.cpp',
])

dxbc_parser_args = [
  '-Wno-extern-c-compat',
  '-Wno-unknown-pragmas',
]

if not dxmt_ios

dxbc_parser_lib = static_library('DXBCParser', dxbc_parser_src,
  include_directories : [ dxmt_include_path ],
  cpp_args            : [ dxbc_parser_args ],
)

dxbc_parser_dep = declare_dependency(
  link_with           : [ dxbc_parser_lib ],
  include_directories : [ dxmt_include_path ],
)

endif

if cpu_family == 'x86_64' or cpu_family == 'aarch64' or not dxmt_crossbuild

dxbc_parser_native_lib = static_library('DXBCParserNative', dxbc_parser_src,
  include_directories : [ dxmt_native_include_path ],
  cpp_args            : [ dxbc_parser_args ],
  native              : dxmt_unix_native,
)

dxbc_parser_native_dep = declare_dependency(
  link_with           : [ dxbc_parser_native_lib ],
  include_directories : [ dxmt_native_include_path ],
)

endif
