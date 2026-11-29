/*
 * kernelprobe - the smallest kernel module that proves the privilege is usable.
 *
 * Built with USE_KERNEL_LIBS: no libc, no main, entry is module_start. A kernel
 * flag on a user-mode build loads and then faults with 0xDEADBEEF registers,
 * which is what happened on the first attempt.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>

PSP_MODULE_INFO("KernelProbe", 0x1000, 1, 1);

#define PROBE_BASE 0xBC400000u

static char *append_hex(char *out, unsigned int value) {
  static const char digits[] = "0123456789ABCDEF";
  for (int shift = 28; shift >= 0; shift -= 4) {
    *out++ = digits[(value >> shift) & 0xF];
  }
  return out;
}

int module_start(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  const char message[] = "kernel module ran\n";
  SceUID fd =
      sceIoOpen("host0:/kernelprobe/ok.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, message, sizeof(message) - 1);
    sceIoClose(fd);
  }

  /* Read a small block twice with a delay: a live counter changes, a dead
   * block reads zero both times, and that difference is the verdict. */
  volatile unsigned int *base = (volatile unsigned int *)PROBE_BASE;
  unsigned int first[16];
  unsigned int second[16];
  for (int i = 0; i < 16; ++i) {
    first[i] = base[i];
  }
  sceKernelDelayThread(200 * 1000);
  for (int i = 0; i < 16; ++i) {
    second[i] = base[i];
  }

  char line[64];
  char *p = line;
  const char header[] = "block 0xBC400000, 16 words, 200 ms apart\n";
  SceUID out =
      sceIoOpen("host0:/kernelprobe/block.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (out >= 0) {
    sceIoWrite(out, header, sizeof(header) - 1);
    for (int i = 0; i < 16; ++i) {
      p = line;
      const char index[] = "+0x00=0x";
      for (unsigned int k = 0; k < sizeof(index) - 1; ++k) {
        *p++ = index[k];
      }
      p[-5] = "0123456789ABCDEF"[(i >> 4) & 0xF];
      p[-4] = "0123456789ABCDEF"[i & 0xF];
      p = append_hex(p, first[i]);
      *p++ = ' ';
      *p++ = '-';
      *p++ = '>';
      *p++ = ' ';
      p = append_hex(p, second[i]);
      *p++ = '\n';
      sceIoWrite(out, line, (SceSize)(p - line));
    }
    sceIoClose(out);
  }
  return 0;
}

int module_stop(SceSize args, void *argp) {
  (void)args;
  (void)argp;
  return 0;
}
