/*
 * bench-raylib - the raylib-psp adapter for B01, B05 and B10.
 *
 * raylib needs a display: InitWindow opens one and EndDrawing swaps. The three
 * timings the window experiment needs are recorded per frame:
 *
 *   preswap  t0 .. immediately before EndDrawing
 *   swap     EndDrawing alone
 *   frame    t0 .. after EndDrawing
 *
 * Whether raylib flushes its batch before EndDrawing is exactly what the
 * experiment measures; this adapter does not assume an answer. Draw counts are
 * not available here (the library submits its own geometry), so the frames
 * carry 0xFFFFFFFF and the result says counts=partial.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspmodulemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

#include <raylib.h>

#if PSPSTUDIO_INSTRUMENT
#include "pspstudio/instr.h"
#endif
#include "geCap.h"

PSP_MODULE_INFO("BenchRaylib", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define OUT_DIR "host0:/bench"
#define FRAMES 200
#define UNINSTRUMENTED 0xFFFFFFFFu

static char g_text[FRAMES * 48 + 160];
static unsigned int g_index[FRAMES];
static unsigned int g_frame_us[FRAMES];
static unsigned int g_preswap_us[FRAMES];
static unsigned int g_swap_us[FRAMES];
static unsigned int g_draws[FRAMES];
static unsigned int g_vertices[FRAMES];
static unsigned int g_teximages[FRAMES];

/* The sampler's kernel-mode QueryModuleInfo can refuse user modules; the app
 * reports its own text range so attribution never depends on that call. */
static void write_text(const char *path, const char *text);

static void report_self(void) {
  sceIoMkdir("host0:/sampler", 0777);
  SceUID ids[64];
  int count = 0;
  if (sceKernelGetModuleIdList(ids, (int)(sizeof(ids) / sizeof(ids[0])), &count) < 0) {
    return;
  }
  for (int i = 0; i < count; ++i) {
    SceKernelModuleInfo info;
    info.size = sizeof(info);
    if (sceKernelQueryModuleInfo(ids[i], &info) < 0) {
      continue;
    }
    if (strcmp(info.name, "BenchRaylib") != 0) {
      continue;
    }
    char line[128];
    snprintf(line, sizeof(line), "name=%s\nbase=%u\nsize=%u\n", info.name,
             (unsigned int)info.text_addr, (unsigned int)info.text_size);
    write_text("host0:/sampler/app.txt", line);
    return;
  }
}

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

static void scene_frame(const char *bench, int frame) {
  if (strcmp(bench, "B01") == 0) {
    ClearBackground(BLACK);
    return;
  }
  if (strcmp(bench, "B05") == 0) {
    for (int i = 0; i < 64; ++i) {
      DrawRectangle(16 + (i % 8) * 56, 16 + (i / 8) * 32, 48, 24, RAYWHITE);
    }
    return;
  }
  /* B10: 100 triangles */
  for (int i = 0; i < 100; ++i) {
    const float x = (float)(16 + (i % 10) * 44);
    const float y = (float)(16 + (i / 10) * 24);
    DrawTriangle((Vector2){x, y + 20}, (Vector2){x + 20, y + 20}, (Vector2){x + 10, y},
                 RAYWHITE);
  }
  (void)frame;
}

static void mark(int stage) {
  char line[24];
  snprintf(line, sizeof(line), "stage=%d\n", stage);
  write_text(OUT_DIR "/raylib-stage.txt", line);
}

static void write_one(const char *bench, const char *suffix, const unsigned int *times,
                      const unsigned int *draws, const unsigned int *vertices,
                      const unsigned int *teximages) {
  int at = snprintf(g_text, sizeof(g_text), "# bench=%s adapter=raylib timing=%s\n", bench, suffix);
  for (int i = 0; i < FRAMES; ++i) {
    const int written = snprintf(g_text + at, sizeof(g_text) - (size_t)at,
                                 "%u %u %u %u %u\n", g_index[i], times[i], draws[i], vertices[i],
                                 teximages[i]);
    if (written <= 0 || (size_t)written >= sizeof(g_text) - (size_t)at) {
      break;
    }
    at += written;
  }
  char path[80];
  snprintf(path, sizeof(path), OUT_DIR "/%s-raylib-%s.txt", bench, suffix);
  write_text(path, g_text);
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);

  char bench[8];
  read_bench_id(bench, sizeof(bench));
  if (strcmp(bench, "B01") != 0 && strcmp(bench, "B05") != 0 && strcmp(bench, "B10") != 0) {
    write_text(OUT_DIR "/error.txt", "error=unsupported_bench\n");
    return 0;
  }

  mark(1);
  InitWindow(480, 272, "bench");
  mark(2);
  SetTargetFPS(60);
  report_self();

  for (int i = 0; i < FRAMES; ++i) {
    g_draws[i] = UNINSTRUMENTED;
    g_vertices[i] = UNINSTRUMENTED;
    g_teximages[i] = UNINSTRUMENTED;
  }
#if PSPSTUDIO_INSTRUMENT
  {
    /* Window, font and texture setup belong to init, not frame 0. */
    pspstudio_instr_counts discard;
    pspstudio_instr_take(&discard);
  }
#endif

#if GE_CAPTURE
  {
    /* Window and font setup happen before the first marked frame. */
    pspstudio_gecap_begin(OUT_DIR "/lists.bin");
  }
#endif

  for (int i = 0; i < FRAMES; ++i) {
    if (WindowShouldClose()) break;
#if GE_CAPTURE
    pspstudio_gecap_frame(i);
#endif
    const unsigned int start = sceKernelGetSystemTimeLow();
    BeginDrawing();
    scene_frame(bench, i);
    const unsigned int pre = sceKernelGetSystemTimeLow();
    EndDrawing();
    const unsigned int end = sceKernelGetSystemTimeLow();

    g_index[i] = (unsigned int)i;
    g_preswap_us[i] = pre - start;
    g_swap_us[i] = end - pre;
    g_frame_us[i] = end - start;
#if PSPSTUDIO_INSTRUMENT
    {
      pspstudio_instr_counts counts;
      pspstudio_instr_take(&counts);
      g_draws[i] = counts.draws;
      g_vertices[i] = counts.vertices;
      g_teximages[i] = counts.teximages;
    }
#endif
  }

  mark(4);
#if GE_CAPTURE
  pspstudio_gecap_end();
#endif
  /* Files are written before any teardown: CloseWindow faulted after 200
   * frames on this build, and a crash after the data is on disk costs nothing
   * while a crash before it loses the run. The module ends here; the next run
   * starts from a reset. */
  write_one(bench, "frame", g_frame_us, g_draws, g_vertices, g_teximages);
  mark(5);
  write_one(bench, "preswap", g_preswap_us, g_draws, g_vertices, g_teximages);
  write_one(bench, "swap", g_swap_us, g_draws, g_vertices, g_teximages);

  char line[192];
  snprintf(line, sizeof(line),
           "bench=%s\nadapter=raylib\ndisplay=on\nlibrary=raylib\ncounts=partial\n"
           "count_source=gu_submission\nframes=%d\n",
           bench, FRAMES);
  write_text(OUT_DIR "/result.txt", line);
  mark(6);
  return 0;
}

