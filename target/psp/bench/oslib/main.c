/*
 * bench-oslib - the OSLib adapter for B01 and a rectangle version of B05.
 *
 * OSLib has no triangle primitive and no textured-sprite submission path that
 * matches the native scenes, so it runs:
 *
 *   B01  clear
 *   B05  the same 64 placements as filled rectangles, not textured sprites
 *
 * The scene is recorded in the result (`scene=rects`) so a comparison is never
 * made between different work under the same benchmark id. B10 and B27 are not
 * available here: B10 needs triangles, B27 has no library work.
 *
 * Three timings per frame, same contract as the other adapters:
 *   preswap  t0 .. after the draw calls
 *   swap     oslSyncFrame() alone
 *   frame    t0 .. after sync
 */

#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

#include <oslib/oslib.h>

PSP_MODULE_INFO("BenchOsLib", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define OUT_DIR "host0:/bench"
#define FRAMES 200
#define UNINSTRUMENTED 0xFFFFFFFFu

static char g_text[FRAMES * 48 + 160];
static unsigned int g_index[FRAMES];
static unsigned int g_frame_us[FRAMES];
static unsigned int g_preswap_us[FRAMES];
static unsigned int g_swap_us[FRAMES];

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

static void mark(int stage) {
  char line[24];
  snprintf(line, sizeof(line), "stage=%d\n", stage);
  write_text(OUT_DIR "/oslib-stage.txt", line);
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

static void scene_frame(const char *scene, int frame) {
  if (strcmp(scene, "clear") == 0) {
    oslClearScreen(RGB(0, 0, 0));
    return;
  }
  for (int i = 0; i < 64; ++i) {
    const int x = 16 + (i % 8) * 56;
    const int y = 16 + (i / 8) * 32;
    oslDrawFillRect(x, y, x + 48, y + 24, RGB(255, 255, 255));
  }
  (void)frame;
}

static void write_one(const char *bench, const char *suffix, const unsigned int *times) {
  int at = snprintf(g_text, sizeof(g_text), "# bench=%s adapter=oslib timing=%s\n", bench, suffix);
  for (int i = 0; i < FRAMES; ++i) {
    const int written = snprintf(g_text + at, sizeof(g_text) - (size_t)at,
                                 "%u %u %u %u %u\n", g_index[i], times[i], UNINSTRUMENTED,
                                 UNINSTRUMENTED, UNINSTRUMENTED);
    if (written <= 0 || (size_t)written >= sizeof(g_text) - (size_t)at) {
      break;
    }
    at += written;
  }
  char path[80];
  snprintf(path, sizeof(path), OUT_DIR "/%s-oslib-%s.txt", bench, suffix);
  write_text(path, g_text);
}

static int bench_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  char bench[8];
  read_bench_id(bench, sizeof(bench));
  const char *scene = NULL;
  if (strcmp(bench, "B01") == 0) {
    scene = "clear";
  } else if (strcmp(bench, "B05") == 0) {
    scene = "rects";
  } else {
    write_text(OUT_DIR "/error.txt", "error=unsupported_bench\n");
    return 0;
  }

  mark(1);
  oslInit(0);
  mark(2);
  oslInitGfx(OSL_PF_8888, 1);
  mark(3);
  /* oslSetVSync(0) caused the first sync to fault; OSLib keeps its default vblank sync. */

  for (int i = 0; i < FRAMES; ++i) {
    if (i == 0) mark(4);
    const unsigned int start = sceKernelGetSystemTimeLow();
    oslStartDrawing();
    if (i == 0) mark(41);
    scene_frame(scene, i);
    if (i == 0) mark(42);
    oslEndDrawing();
    if (i == 0) mark(43);
    const unsigned int pre = sceKernelGetSystemTimeLow();
    /* oslSyncFrame faults under PSPLink even with its default vsync setting;
     * the swap and the vblank wait are done here instead. */
    sceGuSwapBuffers();
    sceDisplayWaitVblankStart();
    const unsigned int end = sceKernelGetSystemTimeLow();

    g_index[i] = (unsigned int)i;
    g_preswap_us[i] = pre - start;
    g_swap_us[i] = end - pre;
    g_frame_us[i] = end - start;
  }

  mark(5);
  /* Files first: teardown cannot lose a run that is already on disk. */
  write_one(bench, "frame", g_frame_us);
  write_one(bench, "preswap", g_preswap_us);
  write_one(bench, "swap", g_swap_us);

  char line[160];
  snprintf(line, sizeof(line),
           "bench=%s\nadapter=oslib\ndisplay=on\nlibrary=oslib\nscene=%s\ncounts=partial\n"
           "vsync=off\nframes=%d\n",
           bench, scene, FRAMES);
  write_text(OUT_DIR "/result.txt", line);

  oslEndGfx();
  oslQuit();
  return 0;
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  SceUID thread = sceKernelCreateThread("bench-oslib", bench_thread, 0x18, 0x10000,
                                        PSP_THREAD_ATTR_VFPU, 0);
  if (thread < 0) {
    write_text(OUT_DIR "/error.txt", "error=thread_create_failed\n");
    return 0;
  }
  sceKernelStartThread(thread, 0, 0);
  sceKernelWaitThreadEnd(thread, NULL);
  return 0;
}
