/*
 * oslib-bench (EBOOT) - does OSLib work when it owns the application, which a
 * PSPLink-loaded PRX does not let it do?
 *
 * Runs two scenes, 200 frames each, and writes three timings per frame to the
 * memory stick, because host0: is not available to an application launched from
 * the XMB:
 *
 *   B01  oslClearScreen
 *   B05  64 filled rectangles (not textured sprites; the result says so)
 *
 * The result directory is ms0:/BENCH/. Launch from the XMB, let it finish
 * (about seven seconds), quit, and the files can be pulled through PSPLink.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

#include <oslib/oslib.h>

PSP_MODULE_INFO("OSLibBench", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define OUT_DIR "ms0:/BENCH"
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

static void scene_frame(int rects) {
  if (!rects) {
    oslClearScreen(RGB(0, 0, 0));
    return;
  }
  for (int i = 0; i < 64; ++i) {
    const int x = 16 + (i % 8) * 56;
    const int y = 16 + (i / 8) * 32;
    oslDrawFillRect(x, y, x + 48, y + 24, RGB(255, 255, 255));
  }
}

static void write_one(const char *name, const char *suffix, const unsigned int *times) {
  int at = snprintf(g_text, sizeof(g_text), "# bench=%s adapter=oslib timing=%s\n", name, suffix);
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
  snprintf(path, sizeof(path), OUT_DIR "/%s-oslib-%s.txt", name, suffix);
  write_text(path, g_text);
}

static void run_scene(const char *name, const char *scene, int rects) {
  for (int i = 0; i < FRAMES; ++i) {
    const unsigned int start = sceKernelGetSystemTimeLow();
    oslStartDrawing();
    scene_frame(rects);
    oslEndDrawing();
    const unsigned int pre = sceKernelGetSystemTimeLow();
    oslSyncFrameEx(0, 0, 0);
    const unsigned int end = sceKernelGetSystemTimeLow();

    g_index[i] = (unsigned int)i;
    g_preswap_us[i] = pre - start;
    g_swap_us[i] = end - pre;
    g_frame_us[i] = end - start;
  }

  write_one(name, "frame", g_frame_us);
  write_one(name, "preswap", g_preswap_us);
  write_one(name, "swap", g_swap_us);

  char line[160];
  snprintf(line, sizeof(line),
           "bench=%s\nadapter=oslib\nmode=eboot\ndisplay=on\nlibrary=oslib\nscene=%s\n"
           "counts=partial\nvsync_requested=off\nframes=%d\ndone=1\n",
           name, scene, FRAMES);
  char path[80];
  snprintf(path, sizeof(path), OUT_DIR "/%s-oslib-result.txt", name);
  write_text(path, line);
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  write_text(OUT_DIR "/started.txt", "started\n");

  oslInit(0);
  oslInitGfx(OSL_PF_8888, 1);
  oslSetVSync(0); /* S17-03: ask for a non-blocking sync */

  run_scene("B01", "clear", 0);
  run_scene("B05", "rects", 1);

  write_text(OUT_DIR "/finished.txt", "finished\n");

  oslEndGfx();
  oslQuit();
  return 0;
}
