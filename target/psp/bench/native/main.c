/*
 * bench-native - the GU adapter for the four benchmark scenes.
 *
 * One PRX, scene chosen by host0:/bench/request.txt (bench=B05). The whole run
 * happens in a thread created with PSP_THREAD_ATTR_VFPU because B27 uses the
 * VFPU; GU calls from that thread are fine.
 *
 * GU scenes are timed from before sceGuStart to after sceGuSync, the same
 * window as Sprint 9. B27 has no GE work and is timed over its matmul loop
 * alone; its file says ge=none instead of pretending a sync happened.
 *
 * Frames are written as 5-field lines (index elapsed_us draws vertices
 * teximages) so capture --frame-times and trace-analyzer frames read them
 * unchanged. Without INSTRUMENT=1 the counters are 0xFFFFFFFF: not measured.
 */

#include <pspkernel.h>
#include <pspgu.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

#include "../bench.h"

PSP_MODULE_INFO("BenchNative", 0, 1, 0);

#define OUT_DIR "host0:/bench"
#define MAX_FRAMES 200
#define UNINSTRUMENTED 0xFFFFFFFFu

static unsigned int g_list[8192] __attribute__((aligned(16)));
static unsigned int g_records[MAX_FRAMES][5];
static char g_text[MAX_FRAMES * 48 + 160];

#ifdef BENCH_INSTRUMENT
void instruments_take(unsigned int *draws, unsigned int *vertices, unsigned int *teximages);
#endif

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

static void read_bench_id(char *out, int width) {
  strcpy(out, "B01");
  SceUID fd = sceIoOpen(OUT_DIR "/request.txt", PSP_O_RDONLY, 0);
  if (fd < 0) {
    return;
  }
  char text[64];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return;
  }
  text[len] = '\0';
  const char *at = text;
  while (*at != '\0') {
    if (strncmp(at, "bench=", 6) == 0) {
      int i = 0;
      at += 6;
      while (*at != '\0' && *at != '\n' && *at != '\r' && i < width - 1) {
        out[i++] = *at++;
      }
      out[i] = '\0';
      return;
    }
    while (*at != '\0' && *at != '\n') ++at;
    if (*at == '\n') ++at;
  }
}

static void write_frames(const Bench *bench) {
  int at = snprintf(g_text, sizeof(g_text), "# bench=%s adapter=native frames=%d ge=%s\n",
                    bench->id, bench->frames, bench->uses_gu ? "gu" : "none");
  for (int i = 0; i < bench->frames; ++i) {
    const int written = snprintf(g_text + at, sizeof(g_text) - (size_t)at, "%u %u %u %u %u\n",
                                 g_records[i][0], g_records[i][1], g_records[i][2],
                                 g_records[i][3], g_records[i][4]);
    if (written <= 0 || (size_t)written >= sizeof(g_text) - (size_t)at) {
      break;
    }
    at += written;
  }
  char path[64];
  snprintf(path, sizeof(path), OUT_DIR "/%s-native-frames.txt", bench->id);
  write_text(path, g_text);
}

static int bench_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  char id[8];
  read_bench_id(id, sizeof(id));
  const Bench *bench = bench_by_id(id);
  if (bench == 0) {
    write_text(OUT_DIR "/error.txt", "error=unknown_bench\n");
    return 0;
  }

  if (bench->uses_gu) {
    sceGuInit();
    sceGuStart(GU_DIRECT, g_list);
    bench->setup();
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
#ifdef BENCH_INSTRUMENT
    {
      /* The setup texture belongs to setup, not to frame 0. */
      unsigned int discard_draws = 0;
      unsigned int discard_vertices = 0;
      unsigned int discard_teximages = 0;
      instruments_take(&discard_draws, &discard_vertices, &discard_teximages);
    }
#endif
  } else {
    bench->setup();
  }

  for (int i = 0; i < bench->frames; ++i) {
    const unsigned int t0 = sceKernelGetSystemTimeLow();
    if (bench->uses_gu) {
      sceGuStart(GU_DIRECT, g_list);
      bench->frame(i);
      sceGuFinish();
      sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    } else {
      bench->frame(i);
    }
    const unsigned int t1 = sceKernelGetSystemTimeLow();

    unsigned int draws = UNINSTRUMENTED;
    unsigned int vertices = UNINSTRUMENTED;
    unsigned int teximages = UNINSTRUMENTED;
#ifdef BENCH_INSTRUMENT
    instruments_take(&draws, &vertices, &teximages);
#endif

    g_records[i][0] = (unsigned int)i;
    g_records[i][1] = t1 - t0;
    g_records[i][2] = draws;
    g_records[i][3] = vertices;
    g_records[i][4] = teximages;
  }

  if (bench->uses_gu) {
    sceGuTerm();
  }

  write_frames(bench);

  char line[96];
  snprintf(line, sizeof(line), "bench=%s\nadapter=native\ndisplay=off\nge=%s\nframes=%d\n",
           bench->id, bench->uses_gu ? "gu" : "none", bench->frames);
  write_text(OUT_DIR "/result.txt", line);
  return 0;
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  SceUID thread =
      sceKernelCreateThread("bench-native", bench_thread, 0x18, 0x4000, PSP_THREAD_ATTR_VFPU, 0);
  if (thread < 0) {
    write_text(OUT_DIR "/error.txt", "error=thread_create_failed\n");
    return 0;
  }
  sceKernelStartThread(thread, 0, 0);
  sceKernelWaitThreadEnd(thread, NULL);
  return 0;
}
