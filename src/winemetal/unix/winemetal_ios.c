/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The unix calls that winemetal_unix.c implements with interfaces that only macOS has, for iOS.
 * The app runs Wine in one process on one screen without HDR output, so nothing is shared with
 * other processes, and the one display has the sRGB gamut and no headroom above white. */

#include <stdbool.h>
#include <stdint.h>
#define WINEMETAL_API
#include "../winemetal_thunks.h"
#include "caller_pointer.h"
#include "iosdrv_metal.h"
#include "winemetal_ios.h"

#define STATUS_SUCCESS 0
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001)

/* Any identifier but 0, which means "no display" to the callers. */
enum { PRIMARY_DISPLAY = 1 };

/* Apple's performance HUD has no public interface for labels, so none are added. */
NTSTATUS
_DeveloperHUDProperties_instance(void *obj) {
  struct unixcall_generic_obj_ret *params = obj;
  params->ret = 0;
  return STATUS_SUCCESS;
}

NTSTATUS
_DeveloperHUDProperties_addLabel(void *obj) {
  struct unixcall_generic_obj_obj_obj_uint64_ret *params = obj;
  params->ret = 0;
  return STATUS_SUCCESS;
}

NTSTATUS
_DeveloperHUDProperties_updateLabel(void *obj) {
  return STATUS_SUCCESS;
}

NTSTATUS
_DeveloperHUDProperties_remove(void *obj) {
  return STATUS_SUCCESS;
}

/* A view of the display driver is its own layer, to which only this module's functions are applied. */
NTSTATUS
_CreateMetalViewFromHWND(void *obj) {
  struct unixcall_create_metal_view_from_hwnd *params = obj;
  const struct iosdrv_metal_functions *driver = iosdrv_metal();
  params->ret_view = driver ? (obj_handle_t)driver->create_view((void *)params->hwnd) : 0;
  if (!driver)
    iosdrv_metal_log_missing();
  params->ret_layer = params->ret_view;
  return STATUS_SUCCESS;
}

NTSTATUS
_ReleaseMetalView(void *obj) {
  struct unixcall_generic_obj_noret *params = obj;
  const struct iosdrv_metal_functions *driver = iosdrv_metal();
  if (driver)
    driver->release_view((void *)params->handle);
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTGetPrimaryDisplayId(void *obj) {
  struct unixcall_generic_obj_ret *params = obj;
  params->ret = PRIMARY_DISPLAY;
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTGetSecondaryDisplayId(void *obj) {
  struct unixcall_generic_obj_ret *params = obj;
  params->ret = 0;
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTGetDisplayDescription(void *obj) {
  struct unixcall_generic_obj_ptr_noret *params = obj;
  struct WMTDisplayDescription *desc = caller_pointer(obj, params->arg.ptr);
  *desc = (struct WMTDisplayDescription){
      .red_primaries = {0.64f, 0.33f},
      .blue_primaries = {0.15f, 0.06f},
      .green_primaries = {0.30f, 0.60f},
      .white_points = {0.3127f, 0.3290f},
      .maximum_edr_color_component_value = 1.0f,
      .maximum_potential_edr_color_component_value = 1.0f,
      .maximum_reference_edr_color_component_value = 0.0f,
  };
  return STATUS_SUCCESS;
}

NTSTATUS
_MetalLayer_getEDRValue(void *obj) {
  struct unixcall_generic_obj_ptr_noret *params = obj;
  struct WMTEDRValue *value = caller_pointer(obj, params->arg.ptr);
  value->maximum_edr_color_component_value = 1.0f;
  value->maximum_potential_edr_color_component_value = 1.0f;
  return STATUS_SUCCESS;
}

/* No display setting is ever stored, so every query reports that there is none. */
NTSTATUS
_WMTQueryDisplaySetting(void *obj) {
  struct unixcall_query_display_setting *params = obj;
  params->ret = false;
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTUpdateDisplaySetting(void *obj) {
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTQueryDisplaySettingForLayer(void *obj) {
  struct unixcall_query_display_setting_for_layer *params = obj;
  params->version = 0;
  params->edr_value.maximum_edr_color_component_value = 1.0f;
  params->edr_value.maximum_potential_edr_color_component_value = 1.0f;
  return STATUS_SUCCESS;
}

/* Textures and events are shared through Mach ports with private interfaces, and only with other
 * processes, of which the app has none. */
NTSTATUS
_MTLDevice_newSharedTexture(void *obj) {
  struct unixcall_mtldevice_newtexture *params = obj;
  params->ret = 0;
  return STATUS_SUCCESS;
}

NTSTATUS
_WMTBootstrapRegister(void *obj) {
  return STATUS_UNSUCCESSFUL;
}

NTSTATUS
_WMTBootstrapLookUp(void *obj) {
  struct unixcall_bootstrap *params = obj;
  params->mach_port = 0;
  return STATUS_UNSUCCESSFUL;
}

NTSTATUS
_MTLSharedEvent_createMachPort(void *obj) {
  struct unixcall_mtlsharedevent_createmachport *params = obj;
  params->ret_mach_port = 0;
  return STATUS_SUCCESS;
}

NTSTATUS
_MTLDevice_newSharedEventWithMachPort(void *obj) {
  struct unixcall_mtldevice_newsharedeventwithmachport *params = obj;
  params->ret_event = 0;
  return STATUS_SUCCESS;
}
