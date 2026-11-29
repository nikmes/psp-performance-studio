/* Link-time wrappers: the application's own GU calls are counted without
 * changing the application's source or the SDK's library. */

#include <pspgu.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

/* Two sets: cumulative for the run total, and per-iteration deltas that
 * instruments_take() hands to the caller and clears. Counting both costs one
 * increment each and keeps counters.txt comparable with Sprint 6. */
static unsigned int g_draws;
static unsigned int g_vertices;
static unsigned int g_teximages;
static unsigned int g_multidraws;
static unsigned int g_frame_draws;
static unsigned int g_frame_vertices;
static unsigned int g_frame_teximages;

void __real_sceGuDrawArray(int prim, int vtype, int count, const void *indices,
                           const void *vertices);
void __real_sceGuDrawArrayN(int prim, int vtype, int count, int primcount, const void *indices,
                            const void *vertices);
void __real_sceGuTexImage(int mipmap, int width, int height, int tbw, const void *tbp);

void __wrap_sceGuDrawArray(int prim, int vtype, int count, const void *indices,
                           const void *vertices) {
  ++g_draws;
  ++g_frame_draws;
  g_vertices += (unsigned int)count;
  g_frame_vertices += (unsigned int)count;
  __real_sceGuDrawArray(prim, vtype, count, indices, vertices);
}

void __wrap_sceGuDrawArrayN(int prim, int vtype, int count, int primcount, const void *indices,
                            const void *vertices) {
  ++g_multidraws;
  g_vertices += (unsigned int)count;
  __real_sceGuDrawArrayN(prim, vtype, count, primcount, indices, vertices);
}

void __wrap_sceGuTexImage(int mipmap, int width, int height, int tbw, const void *tbp) {
  ++g_teximages;
  ++g_frame_teximages;
  __real_sceGuTexImage(mipmap, width, height, tbw, tbp);
}

void instruments_take(unsigned int *draws, unsigned int *vertices, unsigned int *teximages) {
  *draws = g_frame_draws;
  *vertices = g_frame_vertices;
  *teximages = g_frame_teximages;
  g_frame_draws = 0;
  g_frame_vertices = 0;
  g_frame_teximages = 0;
}

void instruments_report(long long elapsed_us) {
  char line[192];
  snprintf(line, sizeof(line),
           "elapsed_us=%lld draws=%u vertices=%u teximages=%u multidraws=%u\n", elapsed_us,
           g_draws, g_vertices, g_teximages, g_multidraws);
  SceUID fd =
      sceIoOpen("host0:/gu-scene/counters.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, line, (SceSize)strlen(line));
    sceIoClose(fd);
  }
}
