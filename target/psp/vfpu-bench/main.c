/*
 * vfpu-bench - the canonical 4x4 matrix multiply, scalar versus VFPU.
 *
 * Inputs are integers 0..7 held as floats, so every partial product and sum is
 * exact in float32: a bit-for-bit comparison then tests the kernel, not
 * rounding order. B is stored transposed before the timed loop, so transpose
 * cost is excluded and stated in the report.
 *
 * The benchmark runs in a thread created with PSP_THREAD_ATTR_VFPU. The main
 * thread is not VFPU-attributed; running VFPU code there corrupts state across
 * switches without an error, so there is no fallback path.
 *
 * A single known dot product is checked before the loops: if the assembly is
 * wrong, the run stops with a mismatch instead of producing a fast wrong number.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("VfpuBench", 0, 1, 0);

#define OUT_DIR "host0:/vfpu"
#define ITERATIONS 100000
#define FLOPS_PER_MATMUL 112  /* 4x4: 64 multiplies + 48 adds */
#define CPU_MHZ 333           /* documented clock, used only for derived values */

static float A[4][4] __attribute__((aligned(16)));
static float B[4][4] __attribute__((aligned(16)));
static float Bt[4][4] __attribute__((aligned(16)));
static float out_scalar[4][4] __attribute__((aligned(16)));
static float out_vfpu[4][4] __attribute__((aligned(16)));

static volatile float g_sink;

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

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

__attribute__((noinline)) static float scalar_dot(const float *a, const float *b) {
  float sum = 0.0f;
  for (int k = 0; k < 4; ++k) {
    sum += a[k] * b[k];
  }
  return sum;
}

__attribute__((noinline)) static void matmul_scalar(void) {
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      out_scalar[i][j] = scalar_dot(A[i], Bt[j]);
    }
  }
}

__attribute__((noinline)) static void matmul_vfpu(void) {
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      out_vfpu[i][j] = vfpu_dot(A[i], Bt[j]);
    }
  }
}

static void write_error(const char *reason) {
  char text[160];
  snprintf(text, sizeof(text), "module=vfpu-bench\nerror=%s\ndone=1\n", reason);
  write_text(OUT_DIR "/result.txt", text);
}

static int bench_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      A[i][j] = (float)((i * 4 + j) % 8);
      B[i][j] = (float)((i * 3 + j * 5) % 8);
    }
  }
  /* Transpose outside every timed region. */
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      Bt[j][i] = B[i][j];
    }
  }

  const float smoke_scalar = scalar_dot(A[0], Bt[0]);
  const float smoke_vfpu = vfpu_dot(A[0], Bt[0]);
  if (memcmp(&smoke_scalar, &smoke_vfpu, sizeof(float)) != 0) {
    write_error("vfpu_smoke_mismatch");
    return 0;
  }

  matmul_scalar();
  matmul_vfpu();
  if (memcmp(out_scalar, out_vfpu, sizeof(out_scalar)) != 0) {
    write_error("matmul_mismatch");
    return 0;
  }

  const unsigned int t0 = sceKernelGetSystemTimeLow();
  for (int n = 0; n < ITERATIONS; ++n) {
    matmul_scalar();
    g_sink += out_scalar[n & 3][(n >> 2) & 3];
  }
  const unsigned int scalar_us = sceKernelGetSystemTimeLow() - t0;

  const unsigned int t1 = sceKernelGetSystemTimeLow();
  for (int n = 0; n < ITERATIONS; ++n) {
    matmul_vfpu();
    g_sink += out_vfpu[n & 3][(n >> 2) & 3];
  }
  const unsigned int vfpu_us = sceKernelGetSystemTimeLow() - t1;

  char text[512];
  const double scalar_s = (double)scalar_us / 1000000.0;
  const double vfpu_s = (double)vfpu_us / 1000000.0;
  snprintf(text, sizeof(text),
           "module=vfpu-bench\n"
           "transpose=excluded\n"
           "iterations=%d\n"
           "flops_per_matmul=%d\n"
           "thread_attr_vfpu=1\n"
           "scalar_us=%u\n"
           "vfpu_us=%u\n"
           "ratio=%.2f\n"
           "scalar_flops_per_s=%.0f\n"
           "vfpu_flops_per_s=%.0f\n"
           "scalar_cycles_per_matmul=%.1f\n"
           "vfpu_cycles_per_matmul=%.1f\n"
           "clock_mhz=%d\n"
           "clock_source=documented\n"
           "done=1\n",
           ITERATIONS, FLOPS_PER_MATMUL, scalar_us, vfpu_us,
           vfpu_us == 0 ? 0.0 : (double)scalar_us / (double)vfpu_us,
           scalar_s > 0 ? (double)FLOPS_PER_MATMUL * ITERATIONS / scalar_s : 0.0,
           vfpu_s > 0 ? (double)FLOPS_PER_MATMUL * ITERATIONS / vfpu_s : 0.0,
           scalar_us > 0 ? (double)scalar_us * CPU_MHZ / ITERATIONS : 0.0,
           vfpu_us > 0 ? (double)vfpu_us * CPU_MHZ / ITERATIONS : 0.0, CPU_MHZ);
  write_text(OUT_DIR "/result.txt", text);
  return 0;
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  SceUID thread = sceKernelCreateThread("vfpu-bench", bench_thread, 0x18, 0x4000,
                                        PSP_THREAD_ATTR_VFPU, 0);
  if (thread < 0) {
    write_error("thread_create_failed");
    return 0;
  }
  sceKernelStartThread(thread, 0, 0);
  sceKernelWaitThreadEnd(thread, NULL);
  return 0;
}
