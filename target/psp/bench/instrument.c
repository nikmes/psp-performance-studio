/* Per-frame GU counters for the benchmark adapter: cumulative and frame delta,
 * the same two-set pattern as gu-scene. The adapter owns the file writing. */

#include <pspgu.h>

static unsigned int g_draws;
static unsigned int g_vertices;
static unsigned int g_teximages;
static unsigned int g_frame_draws;
static unsigned int g_frame_vertices;
static unsigned int g_frame_teximages;

void __real_sceGuDrawArray(int prim, int vtype, int count, const void *indices,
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
