/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The entry point of DXMT's ARM64X modules, in place of the startup object that the toolchain
 * links into a DLL. That object reads the stack's base from the TEB, which native ARM64 code
 * reaches through x18, and iOS zeroes x18. The loader calls the entry point under its lock, so
 * the startup needs no lock of its own. */

#include <windows.h>
#include <corecrt_startup.h>
#include <stdlib.h>

/* The bounds of the initializers that objects put into the .CRT sections. */
extern _PIFV __xi_a[], __xi_z[];
extern _PVFV __xc_a[], __xc_z[];

/* The runtime's functions for pseudo-relocations, and for the constructors in .ctors. */
extern void _pei386_runtime_relocator(void);
extern void __main(void);

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved);
BOOL WINAPI DllMainCRTStartup(HANDLE instance, DWORD reason, LPVOID reserved);

static _onexit_table_t exit_functions;
static BOOL attached;

/* Destructors of the module run when it is unloaded, not when the process ends. */
int __cdecl atexit(_PVFV function) {
  return _register_onexit_function(&exit_functions, (_onexit_t)function);
}

static BOOL start(void) {
  _pei386_runtime_relocator();
  if (_initialize_onexit_table(&exit_functions))
    return FALSE;
  if (_initterm_e(__xi_a, __xi_z))
    return FALSE;
  _initterm(__xc_a, __xc_z);
  __main();
  return TRUE;
}

static void stop(void) {
  attached = FALSE;
  _execute_onexit_table(&exit_functions);
}

BOOL WINAPI DllMainCRTStartup(HANDLE instance, DWORD reason, LPVOID reserved) {
  BOOL result;

  if (reason == DLL_PROCESS_ATTACH) {
    if (!start())
      return FALSE;
    attached = TRUE;
  } else if (!attached) {
    return TRUE;
  }

  result = DllMain((HINSTANCE)instance, reason, reserved);

  if (reason == DLL_PROCESS_DETACH || (reason == DLL_PROCESS_ATTACH && !result))
    stop();
  return result;
}
