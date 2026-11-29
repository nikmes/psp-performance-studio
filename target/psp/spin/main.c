/*
 * spin - a workload with two functions whose costs and call counts are known.
 *
 * hot_loop is heavy (20 000 LCG steps), light_loop is cheap (1 000 adds). Each
 * round calls hot_loop once and light_loop four times, so a ranking by cost
 * must put hot_loop first even though light_loop has four times the calls.
 *
 * Instrumentation is explicit counters, not a linker wrapper: both functions
 * are called from this translation unit, where --wrap cannot see the call.
 * A -DSPIN_PLAIN build has the counters compiled out and reports none.
 *
 * The thread is created in main and main returns at once: a PRX loaded with
 * `pspsh -e` runs main inside the loader's thread, and a 20-second loop there
 * blocks invisibly (an earlier version of this workload never ran at all).
 *
 * host0:/spin/: uid.txt, started.txt at start; counters.txt and result.txt at
 * the end. Duration comes from host0:/spin/duration_ms.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("Spin", 0, 1, 0);

#define OUT_DIR "host0:/spin"
#define DEFAULT_MS 20000
#define LIGHT_PER_ROUND 4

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

/* A dependent recurrence: `x += i` is folded by GCC into x + n(n-1)/2, which
 * measured 0.2 cycles per iteration — a loop that no longer existed. Shifts and
 * xors have no closed form, so this one really runs. */
__attribute__((noinline)) unsigned int light_loop(unsigned int seed) {
  unsigned int x = seed;
  for (int i = 0; i < 1000; ++i) {
    x ^= x << 3;
    x += (unsigned int)i;
  }
  return x;
}

#ifndef SPIN_PLAIN
static volatile unsigned int g_hot_calls;
static volatile unsigned int g_hot_ticks;
static volatile unsigned int g_light_calls;
static volatile unsigned int g_light_ticks;

/* Two clock syscalls per call. The overhead that buys is measured, not
 * assumed — it is the point of S7-04. */
static unsigned int call_hot(unsigned int seed) {
  const unsigned int start = sceKernelGetSystemTimeLow();
  const unsigned int result = hot_loop(seed);
  g_hot_ticks += sceKernelGetSystemTimeLow() - start;
  ++g_hot_calls;
  return result;
}

static unsigned int call_light(unsigned int seed) {
  const unsigned int start = sceKernelGetSystemTimeLow();
  const unsigned int result = light_loop(seed);
  g_light_ticks += sceKernelGetSystemTimeLow() - start;
  ++g_light_calls;
  return result;
}

static void write_counters(unsigned int rounds) {
  char text[256];
  snprintf(text, sizeof(text),
           "# spin rounds=%u hot_per_round=1 light_per_round=%d\n"
           "hot_loop %u %u\n"
           "light_loop %u %u\n",
           rounds, LIGHT_PER_ROUND, g_hot_calls, g_hot_ticks, g_light_calls, g_light_ticks);
  write_text(OUT_DIR "/counters.txt", text);
}
#else
static unsigned int call_hot(unsigned int seed) { return hot_loop(seed); }
static unsigned int call_light(unsigned int seed) { return light_loop(seed); }
static void write_counters(unsigned int rounds) { (void)rounds; }
#endif

static int spin_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  write_text(OUT_DIR "/started.txt", "started\n");

  char uid[24];
  snprintf(uid, sizeof(uid), "%d\n", (int)sceKernelGetThreadId());
  write_text(OUT_DIR "/uid.txt", uid);

  const int ms = duration_ms();
  const long long start = sceKernelGetSystemTimeWide();
  unsigned int x = 1;
  unsigned int rounds = 0;
  while (sceKernelGetSystemTimeWide() - start < (long long)ms * 1000) {
    x = call_hot(x);
    for (int i = 0; i < LIGHT_PER_ROUND; ++i) {
      x = call_light(x);
    }
    ++rounds;
  }

  write_counters(rounds);

  const unsigned int elapsed_us =
      (unsigned int)(sceKernelGetSystemTimeWide() - start);
  char line[128];
  snprintf(line, sizeof(line), "rounds=%u result=%u ms=%d elapsed_us=%u\n", rounds, x, ms,
           elapsed_us);
  write_text(OUT_DIR "/result.txt", line);
  return 0;
}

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
