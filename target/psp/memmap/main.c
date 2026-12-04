/*
 * memmap - what memory does this module's context have, and what does the GE
 * expose?
 *
 * sceKernelTotalFreeMemSize() and sceKernelMaxFreeMemSize() take no partition
 * argument: they report the calling module's heap context, so the file says
 * context=module rather than pretending to map every partition.
 *
 * The ladder allocates in powers of two from 4 KiB and frees each block
 * immediately, so the result is the largest single allocation that succeeds,
 * not the sum that fits. Every step is recorded, including the failure code,
 * so a partial ladder is still readable.
 *
 * The Media Engine has no host-visible memory API. It appears as
 * edram_me=not_exposed; this tool does not invent a second eDRAM pool.
 */

#include <pspkernel.h>
#include <pspge.h>
#include <pspiofilemgr.h>
#include <pspmodulemgr.h>
#include <pspsysmem.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("MemMap", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUT_DIR "host0:/memmap"
#define OUTPUT OUT_DIR "/memory.txt"

static char g_text[4096];
static int g_len;

static void add(const char *text) {
  const int n = (int)strlen(text);
  if (g_len + n >= (int)sizeof(g_text)) {
    return;
  }
  memcpy(g_text + g_len, text, (size_t)n);
  g_len += n;
}

static void addf(const char *format, unsigned int value) {
  char line[96];
  snprintf(line, sizeof(line), format, value);
  add(line);
}

static void write_report(void) {
  SceUID fd = sceIoOpen(OUTPUT, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return;
  }
  sceIoWrite(fd, g_text, (SceSize)g_len);
  sceIoClose(fd);
}

static int try_block(int size) {
  SceUID block =
      sceKernelAllocPartitionMemory(PSP_MEMORY_PARTITION_USER, "memmap", PSP_SMEM_Low, size, NULL);
  if (block < 0) {
    return (int)block;
  }
  sceKernelFreePartitionMemory(block);
  return 0;
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);

  const int free_before = sceKernelTotalFreeMemSize();
  const int max_before = sceKernelMaxFreeMemSize();

  add("module=memmap\ncontext=module\n");
  addf("free_before=%u\n", (unsigned int)free_before);
  addf("max_block_before=%u\n", (unsigned int)max_before);

  int largest_ok = 0;
  char ladder[1024];
  int at = 0;
  for (int size = 4 * 1024; size <= 2048 * 1024; size *= 2) {
    const int rc = try_block(size);
    if (rc == 0) {
      largest_ok = size;
    }
    const int written = snprintf(ladder + at, sizeof(ladder) - (size_t)at,
                                 "%s%d:%s", at == 0 ? "" : ",", size,
                                 rc == 0 ? "ok" : "fail");
    if (written <= 0 || (size_t)written >= sizeof(ladder) - (size_t)at) {
      break;
    }
    at += written;
    if (rc != 0) {
      break;
    }
  }
  add("ladder=");
  add(ladder);
  add("\n");
  addf("largest_ok=%u\n", (unsigned int)largest_ok);

  addf("free_after=%u\n", (unsigned int)sceKernelTotalFreeMemSize());
  addf("max_block_after=%u\n", (unsigned int)sceKernelMaxFreeMemSize());

  addf("edram_ge_size=%u\n", sceGeEdramGetSize());
  char base[32];
  snprintf(base, sizeof(base), "edram_ge_base=0x%08X\n",
           (unsigned int)(uintptr_t)sceGeEdramGetAddr());
  add(base);
  add("edram_me=not_exposed\n");

  SceUID ids[64];
  int id_count = 0;
  const int status = sceKernelGetModuleIdList(ids, 64, &id_count);
  addf("modules=%u\n", status < 0 ? 0u : (unsigned int)id_count);

  add("done=1\n");
  write_report();
  return 0;
}
