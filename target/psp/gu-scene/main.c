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
 * Triggered capture: with host0:/gu-scene/capture_request present, an
 * iteration whose elapsed time reaches threshold_us has its display list
 * copied before the next sceGuStart overwrites the buffer. At most max_lists
 * are kept; further crossings are counted as dropped. sceGuFinish() returns
 * bytes — the SDK's doublelist sample feeds it to a dcache range — so the
 * copy divides by four and rejects a size that is not a multiple of four.
 *
 * The per-iteration records and captured lists are buffered as integers and
 * written once after the loop; formatting inside the loop would put itself in
 * the measurement.
 */

#include <pspkernel.h>
#include <pspgu.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

#include "pspstudio/instr.h"

PSP_MODULE_INFO("GuScene", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#ifndef DRAWS_PER_ITERATION
#define DRAWS_PER_ITERATION 10
#endif

/* A planted stall: every STALL_EVERY-th iteration sleeps STALL_US before the
 * list is built, so the delay lands inside build_us. 0 disables it. */
#ifndef STALL_EVERY
#define STALL_EVERY 0
#endif
#ifndef STALL_US
#define STALL_US 5000
#endif

#define ITERATIONS 200
#define UNINSTRUMENTED 0xFFFFFFFFu
#define MAX_LISTS 2
#define LIST_WORDS 4096

typedef struct {
  unsigned int index;
  unsigned int elapsed_us;
  unsigned int bytes;
  unsigned int words;
} CaptureMeta;

static unsigned int g_list[LIST_WORDS] __attribute__((aligned(16)));
static short g_vertices[9] = {0, 0, 64, 0, 0, 64};
static unsigned short g_texture[64 * 64] __attribute__((aligned(16)));

/* index, elapsed_us, build_us, wait_us, draws, vertices, teximages */
static unsigned int g_records[ITERATIONS][7];
static char g_text[ITERATIONS * 64 + 224];

static unsigned int g_capture[MAX_LISTS][LIST_WORDS];
static CaptureMeta g_capture_meta[MAX_LISTS];
static unsigned int g_capture_count;
static unsigned int g_capture_dropped;
static int g_capture_on;
static unsigned int g_threshold_us;
static unsigned int g_max_lists = MAX_LISTS;

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return;
  }
  sceIoWrite(fd, text, (SceSize)strlen(text));
  sceIoClose(fd);
}

#if PSPSTUDIO_INSTRUMENT
static void report_counters(long long elapsed_us) {
  pspstudio_instr_counts totals;
  pspstudio_instr_totals(&totals);
  char line[192];
  snprintf(line, sizeof(line),
           "elapsed_us=%lld draws=%u vertices=%u teximages=%u multidraws=%u\n", elapsed_us,
           totals.draws, totals.vertices, totals.teximages, totals.multidraws);
  write_text("host0:/gu-scene/counters.txt", line);
}
#endif

static unsigned int parse_number(const char *text) {
  unsigned int value = 0;
  while (*text >= '0' && *text <= '9') {
    value = value * 10 + (unsigned int)(*text - '0');
    ++text;
  }
  return value;
}

static int starts_with(const char *text, const char *prefix) {
  while (*prefix != '\0') {
    if (*text++ != *prefix++) return 0;
  }
  return 1;
}

/* Line-oriented like the sampler's request file: substring searches match
 * "duration" for "rat" and quietly produce the wrong rate. */
static void read_capture_request(void) {
  SceUID fd = sceIoOpen("host0:/gu-scene/capture_request", PSP_O_RDONLY, 0);
  if (fd < 0) {
    return;
  }
  char text[128];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return;
  }
  text[len] = '\0';

  char *line = text;
  while (*line != '\0') {
    char *eol = line;
    while (*eol != '\0' && *eol != '\n' && *eol != '\r') ++eol;
    const char saved = *eol;
    *eol = '\0';

    if (starts_with(line, "threshold_us=")) {
      g_threshold_us = parse_number(line + 13);
      g_capture_on = 1;
    } else if (starts_with(line, "max_lists=")) {
      const unsigned int value = parse_number(line + 10);
      if (value > 0 && value <= MAX_LISTS) {
        g_max_lists = value;
      }
    }

    *eol = saved;
    line = eol;
    while (*line == '\n' || *line == '\r') ++line;
  }
}

static void write_capture_file(void) {
  if (!g_capture_on) {
    return;
  }
  SceUID fd =
      sceIoOpen("host0:/gu-scene/lists.bin", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return;
  }
  unsigned char header[12];
  const char magic[8] = {'P', 'S', 'P', 'G', 'E', '1', '\0', '\0'};
  for (int i = 0; i < 8; ++i) header[i] = (unsigned char)magic[i];
  header[8] = (unsigned char)(g_capture_count & 0xFF);
  header[9] = (unsigned char)((g_capture_count >> 8) & 0xFF);
  header[10] = 0;
  header[11] = 0;
  sceIoWrite(fd, header, sizeof(header));

  for (unsigned int i = 0; i < g_capture_count; ++i) {
    unsigned char meta[12];
    const unsigned int values[3] = {g_capture_meta[i].index, g_capture_meta[i].elapsed_us,
                                    g_capture_meta[i].bytes};
    for (int field = 0; field < 3; ++field) {
      for (int k = 0; k < 4; ++k) {
        meta[field * 4 + k] = (unsigned char)((values[field] >> (8 * k)) & 0xFF);
      }
    }
    sceIoWrite(fd, meta, sizeof(meta));
    sceIoWrite(fd, g_capture[i], (SceSize)g_capture_meta[i].bytes);
  }
  sceIoClose(fd);
}

int main(void) {
  sceIoMkdir("host0:/gu-scene", 0777);
  read_capture_request();

  sceGuInit();
  sceGuStart(GU_DIRECT, g_list);
  sceGuTexImage(0, 64, 64, 64, g_texture);
  sceGuFinish();
  sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

#if PSPSTUDIO_INSTRUMENT
  /* The setup teximage happened before the loop; discard it so the first
   * recorded iteration reports one, not two. */
  {
    pspstudio_instr_counts discard;
    pspstudio_instr_take(&discard);
  }
#endif

  const long long start = sceKernelGetSystemTimeWide();
  for (int iteration = 0; iteration < ITERATIONS; ++iteration) {
    const unsigned int t0 = sceKernelGetSystemTimeLow();
#if STALL_EVERY > 0
    if (iteration % STALL_EVERY == 0) {
      sceKernelDelayThread(STALL_US);
    }
#endif
    sceGuStart(GU_DIRECT, g_list);
    for (int draw = 0; draw < DRAWS_PER_ITERATION; ++draw) {
      sceGuDrawArray(GU_TRIANGLES, GU_VERTEX_16BIT | GU_TRANSFORM_2D | GU_TEXTURE_16BIT, 3, 0,
                     g_vertices);
    }
    sceGuTexImage(0, 64, 64, 64, g_texture);
    const int finished_bytes = sceGuFinish();
    const unsigned int t_finish = sceKernelGetSystemTimeLow();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    const unsigned int t1 = sceKernelGetSystemTimeLow();
    const unsigned int elapsed_us = t1 - t0;
    const unsigned int build_us = t_finish - t0;
    const unsigned int wait_us = t1 - t_finish;

    if (g_capture_on && elapsed_us >= g_threshold_us) {
      const unsigned int bytes = (unsigned int)finished_bytes;
      const unsigned int words = bytes / 4u;
      if (g_capture_count < g_max_lists && bytes > 0 && bytes % 4u == 0 &&
          words <= LIST_WORDS) {
        for (unsigned int w = 0; w < words; ++w) {
          g_capture[g_capture_count][w] = g_list[w];
        }
        g_capture_meta[g_capture_count].index = (unsigned int)iteration;
        g_capture_meta[g_capture_count].elapsed_us = elapsed_us;
        g_capture_meta[g_capture_count].bytes = bytes;
        g_capture_meta[g_capture_count].words = words;
        ++g_capture_count;
      } else {
        ++g_capture_dropped;
      }
    }

    unsigned int draws = UNINSTRUMENTED;
    unsigned int vertices = UNINSTRUMENTED;
    unsigned int teximages = UNINSTRUMENTED;
#if PSPSTUDIO_INSTRUMENT
    {
      pspstudio_instr_counts counts;
      pspstudio_instr_take(&counts);
      draws = counts.draws;
      vertices = counts.vertices;
      teximages = counts.teximages;
    }
#endif

    g_records[iteration][0] = (unsigned int)iteration;
    g_records[iteration][1] = elapsed_us;
    g_records[iteration][2] = build_us;
    g_records[iteration][3] = wait_us;
    g_records[iteration][4] = draws;
    g_records[iteration][5] = vertices;
    g_records[iteration][6] = teximages;
  }
  const long long elapsed = sceKernelGetSystemTimeWide() - start;
  sceGuTerm();

  char line[96];
  snprintf(line, sizeof(line), "elapsed_us=%lld iterations=%d draws_per_iteration=%d\n", elapsed,
           ITERATIONS, DRAWS_PER_ITERATION);
  write_text("host0:/gu-scene/result.txt", line);

#if PSPSTUDIO_INSTRUMENT
  const int instrumented = 1;
#else
  const int instrumented = 0;
#endif
  int at = snprintf(g_text, sizeof(g_text),
                    "# gu-scene iterations=%d instrumented=%d capture=%s threshold_us=%u "
                    "max_lists=%u captured=%u dropped=%u stall_every=%d stall_us=%d\n",
                    ITERATIONS, instrumented, g_capture_on ? "on" : "off", g_threshold_us,
                    g_max_lists, g_capture_count, g_capture_dropped, STALL_EVERY, STALL_US);
  for (int iteration = 0; iteration < ITERATIONS; ++iteration) {
    const int written =
        snprintf(g_text + at, sizeof(g_text) - (size_t)at, "%u %u %u %u %u %u %u\n",
                 g_records[iteration][0], g_records[iteration][1], g_records[iteration][2],
                 g_records[iteration][3], g_records[iteration][4], g_records[iteration][5],
                 g_records[iteration][6]);
    if (written <= 0 || (size_t)written >= sizeof(g_text) - (size_t)at) {
      break;
    }
    at += written;
  }
  write_text("host0:/gu-scene/iterations.txt", g_text);

  write_capture_file();

#if PSPSTUDIO_INSTRUMENT
  report_counters(elapsed);
#endif
  return 0;
}
