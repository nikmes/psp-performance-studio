/*
 * allocprobe - a known allocation pattern, counted at link time.
 *
 * The pattern is fixed: 1 000 mallocs of 64 B, then free 500 of them. Any
 * deviation in the reported numbers is a wrapper defect, not a workload
 * difference. The control build (ALLOC_INSTRUMENT=0) runs the same pattern
 * with no wrappers and writes nothing.
 *
 * Counters are frozen before the file is formatted: snprintf may allocate, and
 * those allocations must not land in the numbers the file reports.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ALLOC_INSTRUMENT
#include "allocwrap.h"
#endif

PSP_MODULE_INFO("AllocProbe", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUT_DIR "host0:/allocprobe"
#define BLOCKS 1000
#define BLOCK_SIZE 64
#define FREED 500

static void *g_blocks[BLOCKS];

#ifdef ALLOC_INSTRUMENT
static void write_report(void) {
  AllocCounters counters;
  alloc_freeze();
  alloc_snapshot(&counters);

  static char text[4096];
  int at = snprintf(text, sizeof(text),
                    "module=allocprobe\n"
                    "scope=pattern\n"
                    "pattern=%dx%d_free_half\n"
                    "malloc_calls=%u\n"
                    "calloc_calls=%u\n"
                    "realloc_calls=%u\n"
                    "free_calls=%u\n"
                    "requested_bytes=%llu\n"
                    "live_bytes=%llu\n"
                    "peak_live_bytes=%llu\n"
                    "table_overflow=%u\n",
                    BLOCKS, BLOCK_SIZE, counters.malloc_calls, counters.calloc_calls,
                    counters.realloc_calls, counters.free_calls, counters.requested_bytes,
                    counters.live_bytes, counters.peak_live_bytes, counters.table_overflow);
  for (int bucket = 0; bucket < 16 && at > 0 && (size_t)at < sizeof(text); ++bucket) {
    const int written = snprintf(text + at, sizeof(text) - (size_t)at,
                                 "bucket_%d_calls=%u\nbucket_%d_live=%llu\n", bucket,
                                 counters.bucket_calls[bucket], bucket,
                                 counters.bucket_live[bucket]);
    if (written <= 0 || (size_t)written >= sizeof(text) - (size_t)at) {
      break;
    }
    at += written;
  }
  if (at > 0 && (size_t)at < sizeof(text)) {
    snprintf(text + at, sizeof(text) - (size_t)at, "done=1\n");
  }

  SceUID fd = sceIoOpen(OUT_DIR "/allocations.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}
#endif

static void write_elapsed(long long elapsed_us) {
  char line[48];
  snprintf(line, sizeof(line), "elapsed_us=%lld\n", elapsed_us);
  SceUID fd = sceIoOpen(OUT_DIR "/result.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, line, (SceSize)strlen(line));
    sceIoClose(fd);
  }
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);

#ifdef ALLOC_INSTRUMENT
  /* libc startup allocates before main; the report describes the pattern. */
  alloc_reset();
#endif

  const long long start = sceKernelGetSystemTimeWide();
  for (int i = 0; i < BLOCKS; ++i) {
    g_blocks[i] = malloc(BLOCK_SIZE);
  }
  for (int i = 0; i < FREED; ++i) {
    free(g_blocks[i]);
    g_blocks[i] = NULL;
  }
  const long long elapsed_us = sceKernelGetSystemTimeWide() - start;

#ifdef ALLOC_INSTRUMENT
  write_report();
#endif
  write_elapsed(elapsed_us);

  for (int i = FREED; i < BLOCKS; ++i) {
    free(g_blocks[i]);
    g_blocks[i] = NULL;
  }
  return 0;
}
