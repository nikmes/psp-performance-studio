/*
 * Four benchmark scenes. Each is the same visual or arithmetic work whichever
 * adapter draws it; the adapter owns the loop and the timing, the scene owns
 * only what is submitted.
 *
 * B27 uses the VFPU, so the adapter runs every benchmark in a thread created
 * with PSP_THREAD_ATTR_VFPU.
 */

#include "bench.h"

#include <pspgu.h>
#include <string.h>

static short g_triangles[6] __attribute__((aligned(16))) = {0, 0, 64, 0, 0, 64};
static unsigned short g_texture[64 * 64] __attribute__((aligned(16)));

static float g_matrix_a[4] __attribute__((aligned(16)));
static float g_matrix_b[4] __attribute__((aligned(16)));
static volatile float g_sink;

/* ---- B01 clear ---------------------------------------------------------- */

static void clear_setup(void) {}

static void clear_frame(int index) {
  (void)index;
  sceGuClear(GU_COLOR_BUFFER_BIT);
}

/* ---- B05 sprites -------------------------------------------------------- */

static void sprites_setup(void) {
  sceGuTexImage(0, 64, 64, 64, g_texture);
}

static void sprites_frame(int index) {
  for (int sprite = 0; sprite < 64; ++sprite) {
    for (int triangle = 0; triangle < 2; ++triangle) {
      sceGuDrawArray(GU_TRIANGLES, GU_VERTEX_16BIT | GU_TRANSFORM_2D | GU_TEXTURE_16BIT, 3,
                     NULL, g_triangles);
    }
  }
  (void)index;
}

/* ---- B10 textured triangles -------------------------------------------- */

static void triangles_setup(void) {
  sceGuTexImage(0, 64, 64, 64, g_texture);
}

#ifndef BENCH_DRAWS
#define BENCH_DRAWS 100
#endif

static void triangles_frame(int index) {
  for (int draw = 0; draw < BENCH_DRAWS; ++draw) {
    sceGuDrawArray(GU_TRIANGLES, GU_VERTEX_16BIT | GU_TRANSFORM_2D | GU_TEXTURE_16BIT, 3, NULL,
                   g_triangles);
  }
  (void)index;
}

/* ---- B27 matrix transforms --------------------------------------------- */

static inline float vfpu_dot(const float *a, const float *b) {
  unsigned int bits = 0;
  asm volatile(
      "lv.q C000, 0(%1)\n\t"
      "lv.q C010, 0(%2)\n\t"
      "vdot.q S000, C000, C010\n\t"
      "mfv %0, S000\n\t"
      : "=r"(bits)
      : "r"(a), "r"(b)
      : "memory");
  float value;
  memcpy(&value, &bits, sizeof(value));
  return value;
}

static void matmul_setup(void) {
  for (int i = 0; i < 4; ++i) {
    g_matrix_a[i] = (float)(i + 1);
    g_matrix_b[i] = (float)(4 - i);
  }
}

__attribute__((noinline)) static void matmul_once(void) {
  float out[4] __attribute__((aligned(16)));
  for (int i = 0; i < 4; ++i) {
    out[i] = vfpu_dot(g_matrix_a, g_matrix_b);
  }
  g_sink += out[0];
}

static void matmul_frame(int index) {
  for (int n = 0; n < 100000; ++n) {
    matmul_once();
  }
  (void)index;
}

/* ---- registry ----------------------------------------------------------- */

/* This GU implements sceGuClear as a two-vertex draw (sceGuClear.o references
 * sceGuDrawArray), so a "no draws" clear still counts one draw and two
 * vertices. Measured, not assumed; see the Sprint 14 measurement. */
static const Bench kB01 = {"B01", 200, 1, 1, 2, 0, clear_setup, clear_frame};
static const Bench kB05 = {"B05", 200, 1, 128, 384, 0, sprites_setup, sprites_frame};
static const Bench kB10 = {"B10", 200, 1, BENCH_DRAWS, BENCH_DRAWS * 3, 0, triangles_setup,
                           triangles_frame};
static const Bench kB27 = {"B27", 100, 0, 0, 0, 0, matmul_setup, matmul_frame};

const Bench* bench_by_id(const char* id) {
  if (strcmp(id, kB01.id) == 0) return &kB01;
  if (strcmp(id, kB05.id) == 0) return &kB05;
  if (strcmp(id, kB10.id) == 0) return &kB10;
  if (strcmp(id, kB27.id) == 0) return &kB27;
  return 0;
}
