/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* What winemetal keeps for each Windows process, behind its slot in the process's record. In
 * Paneport's single-process mode several of them share one Unix process, which goes on when one of
 * them ends. A program that ends gives no object of Metal back, so winemetal counts the references
 * that each program holds. */

#pragma once

#include <stdint.h>
#import <CoreFoundation/CoreFoundation.h>
#import <Foundation/Foundation.h>

#ifndef DXMT_NATIVE
#include <stdatomic.h>
#include <stdbool.h>
#include "wine/unix_process.h"

@class WMTSharedEventListener;
struct open_encoder;

struct winemetal_process {
  WMTSharedEventListener *listeners; /* guarded by listeners_mutex of winemetal_unix.c */
  _Atomic(bool) ends;                /* no thread of it waits for the GPU any longer */
  os_unfair_lock lock;               /* guards what follows */
  CFMutableDictionaryRef references; /* from an object to how many references the program holds */
  struct open_encoder *open_encoders;
};

/* For a thread of a Windows process. */
static inline struct winemetal_process *
current_process(void) {
  return get_unix_process()->libs[UNIX_PROCESS_WINEMETAL];
}

struct winemetal_process *create_winemetal_process(void);
void free_winemetal_process(struct winemetal_process *process);

/* The program has got a reference to each of the two, of which any may be null. A thread that ends
 * in here has counted both. */
void add_references(uint64_t object, uint64_t error);
/* The program gives a reference back. Nothing counts some objects, such as an autorelease pool. */
void remove_reference(uint64_t object);

/* Metal ends the app when an encoder goes away before endEncoding. A thread that is ended between
 * the two takes its autorelease pools with it, and the encoder is in one of them. So winemetal keeps
 * each encoder, and its command buffer, until the program has ended the encoding. */
void add_open_encoder(uint64_t encoder, uint64_t cmdbuf);
void remove_open_encoder(uint64_t encoder);

#else

/* DXMT without Wine serves the one program of the Unix process, and the kernel cleans up. */
static inline void add_references(uint64_t object, uint64_t error) {}
static inline void remove_reference(uint64_t object) {}
static inline void add_open_encoder(uint64_t encoder, uint64_t cmdbuf) {}
static inline void remove_open_encoder(uint64_t encoder) {}
static inline void __wine_unix_lock_enter(void) {}
static inline void __wine_unix_lock_leave(void) {}

#endif
