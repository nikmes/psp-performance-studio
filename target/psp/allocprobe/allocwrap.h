#pragma once

/* Counters exposed by the allocator wrappers. They describe linker-visible
 * calls only; allocations made inside libc are outside this scope. */
typedef struct {
  unsigned int malloc_calls;
  unsigned int calloc_calls;
  unsigned int realloc_calls;
  unsigned int free_calls;
  unsigned long long requested_bytes;
  unsigned long long live_bytes;
  unsigned long long peak_live_bytes;
  unsigned int table_overflow;
  unsigned int bucket_calls[16];
  unsigned long long bucket_live[16];
} AllocCounters;

/* Snapshot the counters. Call after alloc_freeze() when the numbers must
 * describe a finished pattern rather than the reporting code. */
void alloc_snapshot(AllocCounters *out);

/* Zero the counters and the pointer table, and start accounting. Called at the
 * start of the pattern so libc startup allocations are outside the report. */
void alloc_reset(void);

/* Stop accounting. Wrappers keep forwarding to the real allocator. */
void alloc_freeze(void);
