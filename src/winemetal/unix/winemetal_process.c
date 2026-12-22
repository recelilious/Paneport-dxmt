/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The state of each Windows process, which winemetal_process.h describes. DXMT without Wine is built
 * without this file. */

#include <stdlib.h>
#include "winemetal_process.h"

struct winemetal_process *
create_winemetal_process(void) {
  struct winemetal_process *process = calloc(1, sizeof(*process));
  if (!process)
    return NULL;
  process->lock = OS_UNFAIR_LOCK_INIT;
  /* Without callbacks it compares its keys as pointers, retains nothing, and holds numbers as values. */
  process->references = CFDictionaryCreateMutable(NULL, 0, NULL, NULL);
  if (!process->references) {
    free(process);
    return NULL;
  }
  return process;
}

void
free_winemetal_process(struct winemetal_process *process) {
  CFRelease(process->references);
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
