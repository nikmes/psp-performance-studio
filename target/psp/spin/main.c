/*
 * spin - a workload whose hot function is known, for validating sampling.
 *
 * hot_loop is noinline and dominates the run, so a correct sampler must rank it
 * first among user-mode symbols. Anything else at the top is a finding.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("Spin", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

__attribute__((noinline)) unsigned int hot_loop(unsigned int seed) {
  unsigned int x = seed;
  for (int i = 0; i < 20000; ++i) {
    x = x * 1664525u + 1013904223u;
  }
  return x;
}

int main(void) {
  const long long start = sceKernelGetSystemTimeWide();
  unsigned int x = 1;
  unsigned int rounds = 0;
  while (sceKernelGetSystemTimeWide() - start < 20000000) { /* 20 s */
    x = hot_loop(x);
    ++rounds;
  }

  char line[96];
  snprintf(line, sizeof(line), "rounds=%u result=%u\n", rounds, x);
  SceUID fd = sceIoOpen("host0:/spin/result.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, line, (SceSize)strlen(line));
    sceIoClose(fd);
  }
  return 0;
}
