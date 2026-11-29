/*
 * spin - a workload whose hot function is known, for validating sampling.
 *
 * hot_loop is noinline and dominates the run, so a correct sampler must rank it
 * first among user-mode symbols. Anything else at the top is a finding.
 *
 * The thread is created in module_start explicitly. A PRX loaded with
 * `pspsh -e` does not run `main`, and an earlier version of this workload
 * loaded and never executed — so every sample taken "beside spin" described an
 * idle kernel and the mode split looked like a sampler defect.
 *
 * host0:/spin/started.txt appears when the loop begins; result.txt at the end.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("Spin", 0, 1, 0);

#define OUT_DIR "host0:/spin"
#define DEFAULT_MS 20000

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

static int duration_ms(void) {
  SceUID fd = sceIoOpen(OUT_DIR "/duration_ms", PSP_O_RDONLY, 0);
  if (fd < 0) {
    return DEFAULT_MS;
  }
  char text[16];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return DEFAULT_MS;
  }
  text[len] = '\0';
  int value = 0;
  for (int i = 0; i < len && text[i] >= '0' && text[i] <= '9'; ++i) {
    value = value * 10 + (text[i] - '0');
  }
  return value > 0 ? value : DEFAULT_MS;
}

__attribute__((noinline)) unsigned int hot_loop(unsigned int seed) {
  unsigned int x = seed;
  for (int i = 0; i < 20000; ++i) {
    x = x * 1664525u + 1013904223u;
  }
  return x;
}

static int spin_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  write_text(OUT_DIR "/started.txt", "started\n");

  /* The probe samples this thread by UID; asking the host to parse thlist
   * would make the run depend on a shell command. */
  char uid[24];
  snprintf(uid, sizeof(uid), "%d\n", (int)sceKernelGetThreadId());
  write_text(OUT_DIR "/uid.txt", uid);

  const int ms = duration_ms();
  const long long start = sceKernelGetSystemTimeWide();
  unsigned int x = 1;
  unsigned int rounds = 0;
  while (sceKernelGetSystemTimeWide() - start < (long long)ms * 1000) {
    x = hot_loop(x);
    ++rounds;
  }

  char line[96];
  snprintf(line, sizeof(line), "rounds=%u result=%u ms=%d\n", rounds, x, ms);
  write_text(OUT_DIR "/result.txt", line);
  return 0;
}

/* crt0_prx defines module_start and calls main from it, so the loop lives in
 * its own thread and main returns at once — otherwise the loader's thread is
 * occupied for the whole run and the workload is invisible to thlist. */
int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  SceUID th = sceKernelCreateThread("spin-main", spin_thread, 0x18, 0x4000,
                                    PSP_THREAD_ATTR_USER, 0);
  if (th < 0) {
    return 1;
  }
  sceKernelStartThread(th, 0, 0);
  return 0;
}
