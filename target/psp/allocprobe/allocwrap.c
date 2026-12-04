/*
 * Allocator wrappers: counts at link time, no changes to the pattern's source.
 *
 * free() carries no size, so a static pointer->size table is the only way to
 * subtract the right number. The table is fixed at 8192 slots and uses linear
 * probing; exhaustion is counted rather than hidden.
 *
 * A wrapper must not allocate, print or open a file: snprintf may allocate, and
 * an allocation inside malloc recurses. Everything here touches the table and
 * the counters only.
 */

#include "allocwrap.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SLOTS 8192

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *pointer, size_t size);
void __real_free(void *pointer);

static void *g_ptr[SLOTS];
static unsigned int g_size[SLOTS];
static unsigned char g_used[SLOTS];

static AllocCounters g_counters;
static int g_frozen;

static unsigned int slot_for(const void *pointer) {
  return (unsigned int)(((uintptr_t)pointer >> 4) & (SLOTS - 1));
}

static int bucket_of(size_t size) {
  int bucket = 0;
  size_t value = size;
  while (value > 1 && bucket < 15) {
    value >>= 1;
    ++bucket;
  }
  return bucket;
}

static void record(void *pointer, unsigned int size) {
  if (g_frozen) {
    return;
  }
  unsigned int slot = slot_for(pointer);
  for (int step = 0; step < SLOTS; ++step) {
    const unsigned int at = (slot + (unsigned int)step) & (SLOTS - 1);
    if (!g_used[at] || g_ptr[at] == pointer) {
      g_ptr[at] = pointer;
      g_size[at] = size;
      g_used[at] = 1;
      g_counters.requested_bytes += size;
      g_counters.live_bytes += size;
      if (g_counters.live_bytes > g_counters.peak_live_bytes) {
        g_counters.peak_live_bytes = g_counters.live_bytes;
      }
      const int bucket = bucket_of(size);
      ++g_counters.bucket_calls[bucket];
      g_counters.bucket_live[bucket] += size;
      return;
    }
  }
  ++g_counters.table_overflow;
}

static unsigned int release(void *pointer) {
  if (g_frozen || pointer == NULL) {
    return 0;
  }
  const unsigned int slot = slot_for(pointer);
  for (int step = 0; step < SLOTS; ++step) {
    const unsigned int at = (slot + (unsigned int)step) & (SLOTS - 1);
    if (!g_used[at]) {
      return 0;
    }
    if (g_ptr[at] == pointer) {
      const unsigned int size = g_size[at];
      g_used[at] = 0;
      if (g_counters.live_bytes >= size) {
        g_counters.live_bytes -= size;
      } else {
        g_counters.live_bytes = 0;
      }
      const int bucket = bucket_of(size);
      if (g_counters.bucket_live[bucket] >= size) {
        g_counters.bucket_live[bucket] -= size;
      }
      return size;
    }
  }
  return 0;
}

void *__wrap_malloc(size_t size) {
  void *pointer = __real_malloc(size);
  if (pointer != NULL) {
    if (!g_frozen) {
      ++g_counters.malloc_calls;
    }
    record(pointer, (unsigned int)size);
  }
  return pointer;
}

void *__wrap_calloc(size_t count, size_t size) {
  void *pointer = __real_calloc(count, size);
  if (pointer != NULL) {
    if (!g_frozen) {
      ++g_counters.calloc_calls;
    }
    record(pointer, (unsigned int)(count * size));
  }
  return pointer;
}

void *__wrap_realloc(void *pointer, size_t size) {
  const unsigned int previous = release(pointer);
  void *result = __real_realloc(pointer, size);
  if (result != NULL) {
    if (!g_frozen) {
      ++g_counters.realloc_calls;
    }
    /* release() already subtracted the old size; record() adds the new one. */
    record(result, (unsigned int)size);
    if (previous == 0 && pointer != NULL && !g_frozen) {
      /* realloc of a pointer we never saw: counted, but nothing to subtract. */
      ++g_counters.table_overflow;
    }
  } else if (pointer != NULL) {
    /* Failed realloc leaves the old block alive. */
    record(pointer, previous);
  }
  return result;
}

void __wrap_free(void *pointer) {
  if (pointer != NULL && !g_frozen) {
    ++g_counters.free_calls;
  }
  release(pointer);
  __real_free(pointer);
}

void alloc_reset(void) {
  for (int i = 0; i < SLOTS; ++i) {
    g_used[i] = 0;
    g_ptr[i] = 0;
    g_size[i] = 0;
  }
  memset(&g_counters, 0, sizeof(g_counters));
  g_frozen = 0;
}

void alloc_snapshot(AllocCounters *out) {
  *out = g_counters;
}

void alloc_freeze(void) {
  g_frozen = 1;
}
