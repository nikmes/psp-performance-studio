/*
 * gu-scene - a fixed GU workload, optionally instrumented at link time.
 *
 * Build with INSTRUMENT=1 to wrap sceGuDrawArray, sceGuDrawArrayN and
 * sceGuTexImage. The scene is the same either way; only what is counted
 * differs, which is what makes the overhead number meaningful.
 *
 * Each of the 200 iterations is timed from before sceGuStart to after
 * sceGuSync, so the number is CPU submission plus the wait. This is an
 * offscreen loop: there is no display, no swap and no vsync, which is why the
 * records are called iterations and not frames.
 *
 * The per-iteration records are buffered as integers and formatted once after
 * the loop; formatting inside the loop would put itself in the measurement.
 * Without instrumentation every counter is 0xFFFFFFFF, an explicit "not
 * measured" rather than a zero that could be averaged with real values.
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
#define UNINSTRUMENTED 0xFFFFFFFFu

static unsigned int g_list[4096] __attribute__((aligned(16)));
static short g_vertices[9] = {0, 0, 64, 0, 0, 64};
static unsigned short g_texture[64 * 64] __attribute__((aligned(16)));

/* index, elapsed_us, draws, vertices, teximages */
static unsigned int g_records[ITERATIONS][5];
static char g_text[ITERATIONS * 48 + 64];

#ifdef GU_INSTRUMENT
void instruments_take(unsigned int *draws, unsigned int *vertices, unsigned int *teximages);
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
  sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

#ifdef GU_INSTRUMENT
  /* The setup teximage happened before the loop; discard it so the first
   * recorded iteration reports one, not two. */
  {
    unsigned int discard_draws = 0;
    unsigned int discard_vertices = 0;
    unsigned int discard_teximages = 0;
    instruments_take(&discard_draws, &discard_vertices, &discard_teximages);
  }
#endif

  const long long start = sceKernelGetSystemTimeWide();
  for (int iteration = 0; iteration < ITERATIONS; ++iteration) {
    const unsigned int t0 = sceKernelGetSystemTimeLow();
    sceGuStart(GU_DIRECT, g_list);
    for (int draw = 0; draw < DRAWS_PER_ITERATION; ++draw) {
      sceGuDrawArray(GU_TRIANGLES, GU_VERTEX_16BIT | GU_TRANSFORM_2D | GU_TEXTURE_16BIT, 3, 0,
                     g_vertices);
    }
    sceGuTexImage(0, 64, 64, 64, g_texture);
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    const unsigned int t1 = sceKernelGetSystemTimeLow();

    unsigned int draws = UNINSTRUMENTED;
    unsigned int vertices = UNINSTRUMENTED;
    unsigned int teximages = UNINSTRUMENTED;
#ifdef GU_INSTRUMENT
    instruments_take(&draws, &vertices, &teximages);
#endif

    g_records[iteration][0] = (unsigned int)iteration;
    g_records[iteration][1] = t1 - t0;
    g_records[iteration][2] = draws;
    g_records[iteration][3] = vertices;
    g_records[iteration][4] = teximages;
  }
  const long long elapsed = sceKernelGetSystemTimeWide() - start;
  sceGuTerm();

  char line[96];
  snprintf(line, sizeof(line), "elapsed_us=%lld iterations=%d draws_per_iteration=%d\n", elapsed,
           ITERATIONS, DRAWS_PER_ITERATION);
  write_text("host0:/gu-scene/result.txt", line);

#ifdef GU_INSTRUMENT
  const int instrumented = 1;
#else
  const int instrumented = 0;
#endif
  int at = snprintf(g_text, sizeof(g_text), "# gu-scene iterations=%d instrumented=%d\n",
                    ITERATIONS, instrumented);
  for (int iteration = 0; iteration < ITERATIONS; ++iteration) {
    const int written = snprintf(g_text + at, sizeof(g_text) - (size_t)at,
                                 "%u %u %u %u %u\n", g_records[iteration][0],
                                 g_records[iteration][1], g_records[iteration][2],
                                 g_records[iteration][3], g_records[iteration][4]);
    if (written <= 0 || (size_t)written >= sizeof(g_text) - (size_t)at) {
      break;
    }
    at += written;
  }
  write_text("host0:/gu-scene/iterations.txt", g_text);

#ifdef GU_INSTRUMENT
  instruments_report(elapsed);
#endif
  return 0;
}
