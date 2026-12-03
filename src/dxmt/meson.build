# Changed for Paneport on 2026-12-03: the library of DXMT's own Metal functions is part of the Unix side.
dxmt_src = [
  'dxmt_format.cpp',
  'dxmt_names.cpp',
  'dxmt_command_queue.cpp',
  'dxmt_command.cpp',
  'dxmt_capture.cpp',
  'dxmt_info.cpp',
  'dxmt_device.cpp',
  'dxmt_buffer.cpp',
  'dxmt_texture.cpp',
  'dxmt_context.cpp',
  'dxmt_dynamic.cpp',
  'dxmt_staging.cpp',
  'dxmt_hud_state.cpp',
  'dxmt_allocation.cpp',
  'dxmt_presenter.cpp',
  'dxmt_sampler.cpp',
  'dxmt_resource_initializer.cpp',
  'dxmt_shader_cache.cpp',
  'dxmt_scaler.cpp',
  'dxmt_subresource.cpp',
  'dxmt_deptrack.cpp',
  'dxmt_counter.cpp',
  'dxmt_fence.cpp',
  'dxmt_keyed_mutex.cpp',
]

dxmt_lib = static_library('dxmt', dxmt_src, dxmt_version,
  dependencies        : [ util_dep, airconv_forward_dep, winemetal_dep ],
  include_directories : [ dxmt_include_path ],
)

dxmt_dep = declare_dependency(
  link_with           : [ dxmt_lib ],
  include_directories : [ dxmt_include_path, include_directories('.') ],
)
