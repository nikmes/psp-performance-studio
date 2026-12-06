/* Link-time wrappers and the frame split, packaged for both probes.
 *
 * The counters keep two sets: cumulative for the run and per-frame deltas that
 * pspstudio_instr_take() hands to the caller and clears. Counting both costs
 * one increment each and keeps counters.txt comparable with the earlier
 * local copies.
 */

#include <pspgu.h>
#include <pspkernel.h>

#include "pspstudio/instr.h"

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
  g_frame_vertices += (unsigned int)count;
  __real_sceGuDrawArrayN(prim, vtype, count, primcount, indices, vertices);
}

void __wrap_sceGuTexImage(int mipmap, int width, int height, int tbw, const void *tbp) {
  ++g_teximages;
  ++g_frame_teximages;
  __real_sceGuTexImage(mipmap, width, height, tbw, tbp);
}

void pspstudio_instr_take(pspstudio_instr_counts *out) {
  if (out == 0) {
    return;
  }
  out->draws = g_frame_draws;
  out->vertices = g_frame_vertices;
  out->teximages = g_frame_teximages;
  out->multidraws = g_multidraws;
  g_frame_draws = 0;
  g_frame_vertices = 0;
  g_frame_teximages = 0;
}

void pspstudio_instr_totals(pspstudio_instr_counts *out) {
  if (out == 0) {
    return;
  }
  out->draws = g_draws;
  out->vertices = g_vertices;
  out->teximages = g_teximages;
  out->multidraws = g_multidraws;
}
