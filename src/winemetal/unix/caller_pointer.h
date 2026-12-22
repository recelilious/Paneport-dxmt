/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The pointers in the arguments of a unix call, as the Unix side can use them.
 *
 * Nothing can be mapped below 4 GiB in a process of an Apple system on ARM64. The Wine fork gives a
 * 32-bit Windows process 4 GiB of host addresses instead, which start at a multiple of 4 GiB, and
 * the address a of that process lies at the start plus a. The pointers that its code stores in the
 * arguments of a call, and in what they point to, are such addresses a. The pointer to the
 * arguments themselves is a host address, because the emulator converted it, so its upper half is
 * the start.
 *
 * A pointer at or above 4 GiB is a host address already: one of a 64-bit caller, or one that the
 * Unix side gave to a 32-bit caller in a 64-bit member and that comes back. NULL stays NULL. The
 * same functions therefore serve the call tables of both kinds of callers.
 *
 * On x86-64 the low 4 GiB can be mapped, and an address there is what it says. */

#pragma once

#include <stdint.h>

/* The host address for an address that the caller stored in an integer. */
static inline void *
caller_address(const void *args, uint64_t address) {
#ifdef __aarch64__
  if (address && address <= UINT32_MAX)
    address |= (uintptr_t)args & ~(uintptr_t)UINT32_MAX;
#endif
  return (void *)(uintptr_t)address;
}

/* The same for one that it stored as a pointer. */
static inline void *
caller_pointer(const void *args, const void *pointer) {
  return caller_address(args, (uintptr_t)pointer);
}
