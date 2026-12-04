/*
 * cacheprobe - does any cache method give a miss count?
 *
 * Two kernel utilities answer a narrower question than a profiler needs:
 * sceKernelDcacheProbe and sceKernelIcacheProbe report whether an address is
 * currently cached. That is residency, not misses. This module measures what
 * they return, before and after an invalidate, so the verdict rests on a run
 * rather than on a claim.
 *
 * The verdict is cache_misses=unavailable unless a method below produces a
 * counter. No number is inferred from residency.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psputilsforkernel.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("CacheProbe", 0x1000, 1, 0);

#define OUT_DIR "host0:/cache"

static unsigned char g_buffer[256] __attribute__((aligned(64)));

__attribute__((noinline)) static int probe_target(int x) { return x + 1; }

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

static void mark(int stage) {
  char line[32];
  snprintf(line, sizeof(line), "stage=%d\n", stage);
  write_text(OUT_DIR "/stage.txt", line);
}

int module_start(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  sceIoMkdir(OUT_DIR, 0777);
  mark(1);

  /* Touch the buffer so it is plausibly resident, then ask. */
  for (unsigned int i = 0; i < sizeof(g_buffer); ++i) {
    g_buffer[i] = (unsigned char)i;
  }
  mark(2);
  const int dcache_before = sceKernelDcacheProbe(g_buffer);
  mark(3);
  sceKernelDcacheInvalidateAll();
  const int dcache_after = sceKernelDcacheProbe(g_buffer);
  mark(4);

  const int icache_before = sceKernelIcacheProbe((const void *)probe_target);
  mark(5);
  (void)probe_target(1);  /* execute it, then ask again */
  const int icache_after = sceKernelIcacheProbe((const void *)probe_target);
  mark(6);

  char text[384];
  snprintf(text, sizeof(text),
           "module=cacheprobe\n"
           "dcache_probe_before=%d\n"
           "dcache_probe_after_invalidate=%d\n"
           "icache_probe_before=%d\n"
           "icache_probe_after_execute=%d\n"
           "maintenance_calls=available_not_a_counter\n"
           "cop0_perf_counters=not_exposed\n"
           "cache_misses=unavailable\n"
           "residency_probe=measured\n"
           "done=1\n",
           dcache_before, dcache_after, icache_before, icache_after);
  write_text(OUT_DIR "/cache.txt", text);
  mark(7);
  return 0;
}

int module_stop(SceSize args, void *argp) {
  (void)args;
  (void)argp;
  return 0;
}
