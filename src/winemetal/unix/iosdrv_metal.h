/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The functions that wineios.drv, the display driver of Paneport's single-process mode, exports
 * for a swapchain. They are declared the same way in dlls/wineios.drv/iosdrv_metal.h of Paneport's
 * Wine fork, and a change of either raises the version. The layer stays the driver's: a view has
 * its drawables one at a time, and none while another view or no layer is there. */

#pragma once

#include <dlfcn.h>
#include <stdbool.h>
#include <stddef.h>

#define IOSDRV_METAL_VERSION 1

struct iosdrv_metal_functions {
  unsigned int version;
  /* Returns NULL when the window is gone or memory is short. */
  void *(*create_view)(void *hwnd);
  void (*release_view)(void *view);
  /* An id<MTLDevice> and an MTLPixelFormat, and the size of the drawables in pixels. */
  void (*set_properties)(void *view, void *device, unsigned long pixel_format, double width, double height);
  /* A CGColorSpaceRef. */
  void (*set_colorspace)(void *view, void *colorspace);
  /* Returns an autoreleased id<CAMetalDrawable>, or NULL when the view must not present. */
  void *(*next_drawable)(void *view);
  /* Every drawable of next_drawable goes here, with the id<MTLCommandBuffer> that draws into it,
   * before that is committed. A duration of 0 sets no minimum. */
  void (*present_drawable)(void *command_buffer, void *drawable, double minimum_duration);
};

/* NULL in a session with another display driver. The driver is loaded before the first window. */
static inline const struct iosdrv_metal_functions *
iosdrv_metal(void) {
  static const struct iosdrv_metal_functions *cached;
  const struct iosdrv_metal_functions *functions = cached;
  if (!functions && (functions = dlsym(RTLD_DEFAULT, "iosdrv_metal_functions")) && functions->version != IOSDRV_METAL_VERSION)
    functions = NULL;
  return cached = functions;
}
