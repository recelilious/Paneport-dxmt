/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The state of each Windows process, which winemetal_process.h describes. DXMT without Wine is built
 * without this file. */

#include <stdio.h>
#include <stdlib.h>
#include <objc/runtime.h>
#import <Metal/Metal.h>
#include "winemetal_process.h"

struct open_encoder {
  struct open_encoder *next;
  id<MTLCommandEncoder> encoder;
  id<MTLCommandBuffer> cmdbuf;
};

struct winemetal_process *
create_winemetal_process(void) {
  struct winemetal_process *process = calloc(1, sizeof(*process));
  if (!process)
    return NULL;
  process->lock = OS_UNFAIR_LOCK_INIT;
  /* Without callbacks they compare their keys as pointers, retain nothing, and hold any value. */
  process->references = CFDictionaryCreateMutable(NULL, 0, NULL, NULL);
  process->converted = CFDictionaryCreateMutable(NULL, 0, NULL, NULL);
  if (!process->references || !process->converted) {
    free_winemetal_process(process);
    return NULL;
  }
  return process;
}

void
free_winemetal_process(struct winemetal_process *process) {
  if (process->references)
    CFRelease(process->references);
  if (process->converted)
    CFRelease(process->converted);
  free(process);
}

/* The lock is held. */
static void
change_references(struct winemetal_process *process, uint64_t object, intptr_t change) {
  const void *key = (const void *)(uintptr_t)object;
  intptr_t references = (intptr_t)CFDictionaryGetValue(process->references, key) + change;
  if (references > 0)
    CFDictionarySetValue(process->references, key, (const void *)references);
  else
    CFDictionaryRemoveValue(process->references, key);
}

void
add_references(uint64_t object, uint64_t error) {
  struct winemetal_process *process = current_process();
  if (!object && !error)
    return;
  unix_unfair_lock(&process->lock);
  if (object)
    change_references(process, object, 1);
  if (error)
    change_references(process, error, 1);
  unix_unfair_unlock(&process->lock);
}

void
remove_reference(uint64_t object) {
  struct winemetal_process *process = current_process();
  if (!object)
    return;
  unix_unfair_lock(&process->lock);
  change_references(process, object, -1);
  unix_unfair_unlock(&process->lock);
}

void
add_open_encoder(uint64_t encoder, uint64_t cmdbuf) {
  struct winemetal_process *process = current_process();
  struct open_encoder *open;
  if (!encoder || !(open = malloc(sizeof(*open))))
    return;
  open->encoder = [(id<MTLCommandEncoder>)encoder retain];
  open->cmdbuf = [(id<MTLCommandBuffer>)cmdbuf retain];
  unix_unfair_lock(&process->lock);
  open->next = process->open_encoders;
  process->open_encoders = open;
  unix_unfair_unlock(&process->lock);
}

static void
release_open_encoder(struct open_encoder *open) {
  [open->encoder release];
  [open->cmdbuf release];
  free(open);
}

void
remove_open_encoder(uint64_t encoder) {
  struct winemetal_process *process = current_process();
  struct open_encoder **link, *open;
  unix_unfair_lock(&process->lock);
  for (link = &process->open_encoders; (open = *link); link = &open->next) {
    if (open->encoder == (id<MTLCommandEncoder>)encoder) {
      *link = open->next;
      break;
    }
  }
  unix_unfair_unlock(&process->lock);
  if (open)
    release_open_encoder(open);
}

void
add_converted(void *converted, converted_destroy_t *destroy) {
  struct winemetal_process *process = current_process();
  if (!converted)
    return;
  unix_unfair_lock(&process->lock);
  CFDictionarySetValue(process->converted, converted, (const void *)destroy);
  unix_unfair_unlock(&process->lock);
}

void
remove_converted(void *converted) {
  struct winemetal_process *process = current_process();
  if (!converted)
    return;
  unix_unfair_lock(&process->lock);
  CFDictionaryRemoveValue(process->converted, converted);
  unix_unfair_unlock(&process->lock);
}

/* A counted command buffer has a semaphore under this key, which its completion raises. */
static const char completed_key = 0;

void
add_command_buffer(uint64_t cmdbuf) {
  struct winemetal_process *process = current_process();
  dispatch_semaphore_t completed = dispatch_semaphore_create(0);
  /* Metal calls this for a command buffer that failed too. The state stays until the count is 0. The
   * thread that calls it may serve every program, so it takes no lock that a thread of one may hold. */
  [(id<MTLCommandBuffer>)cmdbuf addCompletedHandler:^(id<MTLCommandBuffer> _) {
    dispatch_semaphore_signal(completed);
    atomic_fetch_sub_explicit(&process->committed, 1, memory_order_release);
  }];
  /* Second, since the first raises an exception for a command buffer that is committed already. */
  atomic_fetch_add_explicit(&process->committed, 1, memory_order_relaxed);
  objc_setAssociatedObject((id)cmdbuf, &completed_key, completed, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
  dispatch_release(completed);
}

bool
wait_for_command_buffer(uint64_t cmdbuf) {
  static const int64_t step_ms = 250;
  struct winemetal_process *process = current_process();
  dispatch_semaphore_t completed = objc_getAssociatedObject((id)cmdbuf, &completed_key);
  if (!completed)
    return false;
  while (dispatch_semaphore_wait(completed, dispatch_time(DISPATCH_TIME_NOW, step_ms * NSEC_PER_MSEC)))
    if (atomic_load_explicit(&process->ends, memory_order_acquire))
      return true;
  /* for the next one that waits for this command buffer */
  dispatch_semaphore_signal(completed);
  return true;
}

void
set_shares_events(void) {
  atomic_store_explicit(&current_process()->shares_events, true, memory_order_relaxed);
}

/* What a program left. */
struct left_objects {
  unsigned long buffers, textures, heaps;
  unsigned long long buffer_bytes, texture_bytes, heap_bytes;
  NSMutableArray *parents; /* heaps and command queues, which stay until all else but the devices is gone */
  NSMutableArray *devices;
};

static void
release_left_object(const void *key, const void *value, void *context) {
  struct left_objects *left = context;
  id object = (id)key;
  uintptr_t references = (uintptr_t)value;
  @try {
    if ([object conformsToProtocol:@protocol(MTLTexture)]) {
      id<MTLTexture> texture = object;
      left->textures++;
      /* The memory of a view, or of a texture in a heap, is its parent's. */
      if (![texture parentTexture] && ![texture buffer] && ![texture heap])
        left->texture_bytes += [texture allocatedSize];
    } else if ([object conformsToProtocol:@protocol(MTLBuffer)]) {
      id<MTLBuffer> buffer = object;
      left->buffers++;
      if (![buffer heap])
        left->buffer_bytes += [buffer allocatedSize];
    } else if ([object conformsToProtocol:@protocol(MTLHeap)]) {
      left->heaps++;
      left->heap_bytes += [(id<MTLHeap>)object currentAllocatedSize];
      [left->parents addObject:object];
    } else if ([object conformsToProtocol:@protocol(MTLCommandQueue)]) {
      [left->parents addObject:object];
    } else if ([object conformsToProtocol:@protocol(MTLDevice)]) {
      [left->devices addObject:object];
    }
    while (references--)
      [object release];
  } @catch (...) {
    fprintf(stderr, "[winemetal] an object that a program left raised an exception\n");
  }
}

static void
destroy_converted(const void *key, const void *value, void *context) {
  ((converted_destroy_t *)value)((void *)key);
}

static void
end_left_encoder(struct open_encoder *open) {
  @try {
    [open->encoder endEncoding];
    release_open_encoder(open);
  } @catch (...) {
    fprintf(stderr, "[winemetal] an encoder that a program left raised an exception\n");
  }
}

/* A command buffer may wait for a value of an event that only a thread of the program would have
 * signaled. */
static void
signal_left_event(const void *key, const void *value, void *context) {
  id object = (id)key;
  @try {
    if ([object conformsToProtocol:@protocol(MTLSharedEvent)])
      [(id<MTLSharedEvent>)object setSignaledValue:UINT64_MAX];
  } @catch (...) {
    fprintf(stderr, "[winemetal] an event that a program left raised an exception\n");
  }
}

static void
release_all_left(struct winemetal_process *process, unsigned int slot) {
  long objects = CFDictionaryGetCount(process->references), converted = CFDictionaryGetCount(process->converted);
  struct left_objects left = {0};
  struct open_encoder *open;
  left.parents = [[NSMutableArray alloc] init];
  left.devices = [[NSMutableArray alloc] init];
  @autoreleasepool {
    while ((open = process->open_encoders)) {
      process->open_encoders = open->next;
      end_left_encoder(open);
    }
    CFDictionaryApplyFunction(process->references, release_left_object, &left);
  }
  @autoreleasepool {
    [left.parents release];
  }
  @autoreleasepool {
    [left.devices release];
  }
  CFDictionaryApplyFunction(process->converted, destroy_converted, NULL);
  fprintf(
      stderr,
      "[winemetal] the program in slot %u left %ld objects of Metal, among them %lu buffers of %llu KiB, %lu textures "
      "of %llu KiB and %lu heaps of %llu KiB, and %ld objects of the shader converter\n",
      slot, objects, left.buffers, left.buffer_bytes / 1024, left.textures, left.texture_bytes / 1024, left.heaps,
      left.heap_bytes / 1024, converted
  );
}

/* The reaper calls again every 250 ms. */
#define WAITS_BEFORE_SIGNAL 4

bool
release_left_objects(struct winemetal_process *process, unsigned int slot) {
  unsigned int committed;
  if (process->releasing)
    return atomic_load_explicit(&process->released, memory_order_acquire);
  /* The GPU may still use what the program left. A command buffer keeps the objects that were
   * encoded into it, but not those that a shader reaches through an address, nor the program's own
   * memory, which ntdll frees after this. */
  if ((committed = atomic_load_explicit(&process->committed, memory_order_acquire))) {
    if (++process->waits == WAITS_BEFORE_SIGNAL) {
      fprintf(
          stderr, "[winemetal] the GPU still has %u command buffers of the program in slot %u a second after its end\n",
          committed, slot
      );
      if (!atomic_load_explicit(&process->shares_events, memory_order_relaxed))
        CFDictionaryApplyFunction(process->references, signal_left_event, NULL);
    }
    return false;
  }
  if (!process->open_encoders && !CFDictionaryGetCount(process->references) &&
      !CFDictionaryGetCount(process->converted))
    return true;
  /* Elsewhere, since thousands of objects take a while, and the reaper has other work. */
  process->releasing = true;
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
    release_all_left(process, slot);
    atomic_store_explicit(&process->released, true, memory_order_release);
  });
  return false;
}
