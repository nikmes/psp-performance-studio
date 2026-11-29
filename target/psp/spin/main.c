/*
 * spin - a workload with functions whose costs and call counts are known.
 *
 * hot_loop is heavy (20 000 LCG steps); light_loop is cheap (1 000 shift/xor
 * steps) and is called four times per round, so a ranking by call count would
 * be wrong and a ranking by cost must put hot_loop first.
 *
 * outer_loop -> mid_loop -> inner_loop is a three-level chain, one call each
 * per round, added beside the other two functions so earlier numbers stay
 * comparable. Two edges are counted where the call happens: `outer_loop>mid_loop`
 * and `mid_loop>inner_loop`. Edge rows carry zero ticks — the callee's time is
 * already counted on the callee's own row, and adding it again would double it.
 *
 * Instrumentation is explicit counters, not a linker wrapper: these functions
 * are called from this translation unit, where --wrap cannot see the call.
 * A -DSPIN_PLAIN build has the counters compiled out and reports none.
 *
 * The thread is created in main and main returns at once: a PRX loaded with
 * `pspsh -e` runs main inside the loader's thread, and a long loop there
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

__attribute__((noinline)) unsigned int inner_loop(unsigned int seed) {
  unsigned int x = seed;
  for (int i = 0; i < 64; ++i) {
    x ^= x << 5;
    x += (unsigned int)i;
  }
  return x;
}

#ifndef SPIN_PLAIN
static volatile unsigned int g_hot_calls;
static volatile unsigned int g_hot_ticks;
static volatile unsigned int g_light_calls;
static volatile unsigned int g_light_ticks;
static volatile unsigned int g_outer_calls;
static volatile unsigned int g_outer_ticks;
static volatile unsigned int g_mid_calls;
static volatile unsigned int g_mid_ticks;
static volatile unsigned int g_inner_calls;
static volatile unsigned int g_inner_ticks;
static volatile unsigned int g_edge_outer_mid;
static volatile unsigned int g_edge_mid_inner;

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

static unsigned int call_inner(unsigned int seed) {
  const unsigned int start = sceKernelGetSystemTimeLow();
  const unsigned int result = inner_loop(seed);
  g_inner_ticks += sceKernelGetSystemTimeLow() - start;
  ++g_inner_calls;
  return result;
}
#else
static unsigned int call_hot(unsigned int seed) { return hot_loop(seed); }
static unsigned int call_light(unsigned int seed) { return light_loop(seed); }
static unsigned int call_inner(unsigned int seed) { return inner_loop(seed); }
#endif

/* mid_loop's time includes inner_loop's: the chain is nested, and the edge row
 * carries no ticks so the inner time is counted once, on inner_loop. */
__attribute__((noinline)) unsigned int mid_loop(unsigned int seed) {
  unsigned int x = seed + 0x9e3779b9u;
#ifndef SPIN_PLAIN
  ++g_edge_mid_inner;
#endif
  x = call_inner(x);
  return x;
}

#ifndef SPIN_PLAIN
static unsigned int call_mid(unsigned int seed) {
  const unsigned int start = sceKernelGetSystemTimeLow();
  const unsigned int result = mid_loop(seed);
  g_mid_ticks += sceKernelGetSystemTimeLow() - start;
  ++g_mid_calls;
  return result;
}
#else
static unsigned int call_mid(unsigned int seed) { return mid_loop(seed); }
#endif

__attribute__((noinline)) unsigned int outer_loop(unsigned int seed) {
  unsigned int x = seed ^ 0x5bd1e995u;
#ifndef SPIN_PLAIN
  ++g_edge_outer_mid;
#endif
  x = call_mid(x);
  return x;
}

#ifndef SPIN_PLAIN
static unsigned int call_outer(unsigned int seed) {
  const unsigned int start = sceKernelGetSystemTimeLow();
  const unsigned int result = outer_loop(seed);
  g_outer_ticks += sceKernelGetSystemTimeLow() - start;
  ++g_outer_calls;
  return result;
}

static void write_counters(unsigned int rounds) {
  char text[512];
  snprintf(text, sizeof(text),
           "# spin rounds=%u hot_per_round=1 light_per_round=%d chain_per_round=1\n"
           "hot_loop %u %u\n"
           "light_loop %u %u\n"
           "outer_loop %u %u\n"
           "mid_loop %u %u\n"
           "inner_loop %u %u\n"
           "outer_loop>mid_loop %u 0\n"
           "mid_loop>inner_loop %u 0\n",
           rounds, LIGHT_PER_ROUND, g_hot_calls, g_hot_ticks, g_light_calls, g_light_ticks,
           g_outer_calls, g_outer_ticks, g_mid_calls, g_mid_ticks, g_inner_calls, g_inner_ticks,
           g_edge_outer_mid, g_edge_mid_inner);
  write_text(OUT_DIR "/counters.txt", text);
}
#else
static unsigned int call_outer(unsigned int seed) { return outer_loop(seed); }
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
    x = call_outer(x);
    ++rounds;
  }

  write_counters(rounds);

  const unsigned int elapsed_us = (unsigned int)(sceKernelGetSystemTimeWide() - start);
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
