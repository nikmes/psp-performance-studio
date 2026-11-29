/*
 * gu-scene - a fixed GU workload, optionally instrumented at link time.
 *
 * Build with INSTRUMENT=1 to wrap sceGuDrawArray, sceGuDrawArrayN and
 * sceGuTexImage. The scene is the same either way; only what is counted
 * differs, which is what makes the overhead number meaningful.
 */

#include <pspkernel.h>
#include <pspgu.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("GuScene", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define ITERATIONS 200
#define DRAWS_PER_ITERATION 10

static unsigned int g_list[4096] __attribute__((aligned(16)));
static short g_vertices[9] = {0, 0, 64, 0, 0, 64};
static unsigned short g_texture[64 * 64] __attribute__((aligned(16)));

#ifdef GU_INSTRUMENT
void instruments_report(long long elapsed_us);
#endif

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return;
  }
  sceIoWrite(fd, text, (SceSize)strlen(text));
  sceIoClose(fd);
}

int main(void) {
  sceIoMkdir("host0:/gu-scene", 0777);

  sceGuInit();
  sceGuStart(GU_DIRECT, g_list);
  sceGuTexImage(0, 64, 64, 64, g_texture);
  sceGuFinish();
  sceGuSync(0, 0);

  const long long start = sceKernelGetSystemTimeWide();
  for (int iteration = 0; iteration < ITERATIONS; ++iteration) {
    sceGuStart(GU_DIRECT, g_list);
    for (int draw = 0; draw < DRAWS_PER_ITERATION; ++draw) {
      sceGuDrawArray(GU_TRIANGLES, GU_VERTEX_16BIT | GU_TRANSFORM_2D | GU_TEXTURE_16BIT, 3, 0,
                     g_vertices);
    }
    sceGuTexImage(0, 64, 64, 64, g_texture);
    sceGuFinish();
    sceGuSync(0, 0);
  }
  const long long elapsed = sceKernelGetSystemTimeWide() - start;
  sceGuTerm();

  char line[96];
  snprintf(line, sizeof(line), "elapsed_us=%lld iterations=%d draws_per_iteration=%d\n", elapsed,
           ITERATIONS, DRAWS_PER_ITERATION);
  write_text("host0:/gu-scene/result.txt", line);

#ifdef GU_INSTRUMENT
  instruments_report(elapsed);
#endif
  return 0;
}
