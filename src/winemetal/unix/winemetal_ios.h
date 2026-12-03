/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The unix calls that winemetal_unix.c implements for macOS only, as winemetal_ios.c implements
 * them for iOS. */

#pragma once

typedef int NTSTATUS;

NTSTATUS _DeveloperHUDProperties_instance(void *obj);
NTSTATUS _DeveloperHUDProperties_addLabel(void *obj);
NTSTATUS _DeveloperHUDProperties_updateLabel(void *obj);
NTSTATUS _DeveloperHUDProperties_remove(void *obj);
NTSTATUS _CreateMetalViewFromHWND(void *obj);
NTSTATUS _ReleaseMetalView(void *obj);
NTSTATUS _WMTGetPrimaryDisplayId(void *obj);
NTSTATUS _WMTGetSecondaryDisplayId(void *obj);
NTSTATUS _WMTGetDisplayDescription(void *obj);
NTSTATUS _MetalLayer_getEDRValue(void *obj);
NTSTATUS _WMTQueryDisplaySetting(void *obj);
NTSTATUS _WMTUpdateDisplaySetting(void *obj);
NTSTATUS _WMTQueryDisplaySettingForLayer(void *obj);
NTSTATUS _MTLDevice_newSharedTexture(void *obj);
NTSTATUS _WMTBootstrapRegister(void *obj);
NTSTATUS _WMTBootstrapLookUp(void *obj);
NTSTATUS _MTLSharedEvent_createMachPort(void *obj);
NTSTATUS _MTLDevice_newSharedEventWithMachPort(void *obj);
