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
#include <mach-o/dyld.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define IOSDRV_METAL_VERSION 2

/* The part of a drawable that the swapchain's image goes to, in pixels from the top left. The rest
 * is black, and there is none if the picture is the whole drawable. */
struct iosdrv_metal_picture {
  unsigned int x, y, width, height;
  int whole;
};

struct iosdrv_metal_functions {
  unsigned int version;
  /* Returns NULL when the window is gone or memory is short. */
  void *(*create_view)(void *hwnd);
  void (*release_view)(void *view);
  /* An id<MTLDevice> and an MTLPixelFormat, and the size of the image in pixels. */
  void (*set_properties)(void *view, void *device, unsigned long pixel_format, double width, double height);
  /* A CGColorSpaceRef. */
  void (*set_colorspace)(void *view, void *colorspace);
  /* Returns an autoreleased id<CAMetalDrawable>, or NULL when the view must not present, and then
   * leaves the picture alone. */
  void *(*next_drawable)(void *view, struct iosdrv_metal_picture *picture);
  /* Every drawable of next_drawable goes here, with the id<MTLCommandBuffer> that draws into it,
   * before that is committed. A duration of 0 sets no minimum. */
  void (*present_drawable)(void *command_buffer, void *drawable, double minimum_duration);
};

/* NULL in a session with another display driver. The driver is loaded before the first window,
 * and so before the first call, which alone looks the table up: a present of another driver asks
 * on every frame. Threads that race here find the same answer. */
static inline const struct iosdrv_metal_functions *
iosdrv_metal(void) {
  static const struct iosdrv_metal_functions *cached;
  static bool looked_up;
  if (__atomic_load_n(&looked_up, __ATOMIC_ACQUIRE))
    return cached;
  const struct iosdrv_metal_functions *functions = dlsym(RTLD_DEFAULT, "iosdrv_metal_functions");
  if (functions && functions->version != IOSDRV_METAL_VERSION)
    functions = NULL;
  cached = functions;
  __atomic_store_n(&looked_up, true, __ATOMIC_RELEASE);
  return functions;
}

/* Says why no display driver can make a view, which a swapchain only reports as an error. */
static inline void
iosdrv_metal_log_missing(void) {
  const struct iosdrv_metal_functions *functions = dlsym(RTLD_DEFAULT, "iosdrv_metal_functions");
  const char *image = "no image of wineios.drv is loaded";
  bool exported = false;
  for (uint32_t index = 0; index < _dyld_image_count(); index++) {
    const char *name = _dyld_get_image_name(index);
    if (!name || !strstr(name, "wineios"))
      continue;
    void *handle = dlopen(name, RTLD_NOW | RTLD_NOLOAD);
    image = strrchr(name, '/') ? strrchr(name, '/') + 1 : name;
    exported = handle && dlsym(handle, "iosdrv_metal_functions");
    if (handle)
      dlclose(handle);
  }
  fprintf(
      stderr, "[winemetal] no Metal functions of a display driver: found in the process %d, version %u, image %s, exported by it %d\n",
      functions != NULL, functions ? functions->version : 0, image, exported
  );
}
