/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The exception state of each thread, which the C++ ABI names __cxa_eh_globals. libc++abi's own
 * version keeps it in a thread_local variable. Native ARM64 code reaches one through x18, which
 * iOS zeroes, so this version keeps it in a fiber-local slot instead. The linker takes it because
 * this archive comes before libc++abi. The slot is freed when the module is unloaded, so that its
 * callback, which lives in the module, never outlives it, and the calls leave the thread's last
 * error as they found it. */

#include <cstdlib>
#include <windows.h>

namespace {

/* As in the Itanium C++ ABI, section 2.2.2. */
struct EhGlobals {
  void *caught_exceptions;
  unsigned int uncaught_exceptions;
};

void WINAPI
free_globals(void *globals) {
  std::free(globals);
}

volatile LONG slot = static_cast<LONG>(FLS_OUT_OF_INDEXES);

DWORD
globals_slot() {
  LONG current = InterlockedCompareExchange(&slot, 0, 0);
  if (static_cast<DWORD>(current) == FLS_OUT_OF_INDEXES) {
    const DWORD created = FlsAlloc(free_globals);
    if (created == FLS_OUT_OF_INDEXES)
      std::abort();
    current = InterlockedCompareExchange(&slot, static_cast<LONG>(created), static_cast<LONG>(FLS_OUT_OF_INDEXES));
    if (static_cast<DWORD>(current) == FLS_OUT_OF_INDEXES)
      return created;
    FlsFree(created);
  }
  return static_cast<DWORD>(current);
}

/* FlsGetValue sets the last error, which an exception must not change. */
void *
current_globals(DWORD index) {
  const DWORD error = GetLastError();
  void *globals = FlsGetValue(index);
  SetLastError(error);
  return globals;
}

/* Its destructor runs at DLL_PROCESS_DETACH, from the module's table of exit functions. FlsFree
 * calls free_globals for each fiber's state. */
struct SlotOwner {
  ~SlotOwner() {
    const LONG current = InterlockedExchange(&slot, static_cast<LONG>(FLS_OUT_OF_INDEXES));
    if (static_cast<DWORD>(current) != FLS_OUT_OF_INDEXES)
      FlsFree(static_cast<DWORD>(current));
  }
};

SlotOwner slot_owner;

} // namespace

extern "C" void *
__cxa_get_globals_fast() {
  return current_globals(globals_slot());
}

extern "C" void *
__cxa_get_globals() {
  const DWORD index = globals_slot();
  void *globals = current_globals(index);
  if (!globals) {
    globals = std::calloc(1, sizeof(EhGlobals));
    if (!globals || !FlsSetValue(index, globals))
      std::abort();
  }
  return globals;
}
