/*
 * memprobe - establishes which allocations a PSPLink-loaded module can make.
 *
 * The usbmark probe could allocate a 512 KiB block on a console whose
 * partition 1 reported a 298 KiB largest free block, and failed at 1 MiB with
 * SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED. Those two facts cannot both be
 * explained by "the buffer comes from partition 1", so the ladder below
 * measures what actually succeeds, where the ceiling is, and what the free
 * sizes look like before and after.
 *
 * Writes key=value lines to host0:/usbmark/memprobe.txt and prints a summary.
 * Never calls sceKernelExitGame.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspsysmem.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("MemProbe", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUTPUT_PATH "host0:/usbmark/memprobe.txt"

static const int kSizes[] = {64 * 1024,      128 * 1024,     192 * 1024,     256 * 1024,
                             320 * 1024,     384 * 1024,     448 * 1024,     512 * 1024,
                             640 * 1024,     768 * 1024,     1024 * 1024,    2048 * 1024};

/* One open/append/close per line: a file's size is only recorded on close, and
 * an instrument that writes everything at the end leaves nothing when the
 * module dies part way through the ladder. */
static void append_line(const char *text) {
  SceUID fd = sceIoOpen(OUTPUT_PATH, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0666);
  if (fd < 0) {
    return;
  }
  sceIoWrite(fd, text, (SceSize)strlen(text));
  sceIoClose(fd);
}

static int try_alloc(int partition, int size, int *free_before) {
  *free_before = sceKernelTotalFreeMemSize();
  SceUID block = sceKernelAllocPartitionMemory(partition, "memprobe", PSP_SMEM_Low, size, NULL);
  if (block < 0) {
    return (int)block;
  }
  sceKernelFreePartitionMemory(block);
  return 0;
}

int main(void) {
  char line[128];
  const int free_start = sceKernelTotalFreeMemSize();
  const int max_start = sceKernelMaxFreeMemSize();
  SceUID truncate_fd = sceIoOpen(OUTPUT_PATH, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (truncate_fd >= 0) {
    sceIoClose(truncate_fd);
  }
  append_line("probe=memprobe\npartition=user\n");
  snprintf(line, sizeof(line), "free_before=%d\nmax_block_before=%d\n", free_start, max_start);
  append_line(line);

  int largest_ok = 0;
  int first_fail = 0;
  int first_fail_code = 0;
  for (unsigned i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); ++i) {
    int free_before = 0;
    const int rc = try_alloc(PSP_MEMORY_PARTITION_USER, kSizes[i], &free_before);
    snprintf(line, sizeof(line), "size=%d,rc=%d,free=%d\n", kSizes[i], rc, free_before);
    append_line(line);
    if (rc == 0) {
      largest_ok = kSizes[i];
    } else if (first_fail == 0) {
      first_fail = kSizes[i];
      first_fail_code = rc;
    }
  }

  snprintf(line, sizeof(line),
           "largest_ok=%d\nfirst_fail=%d\nfirst_fail_code=%08X\nfree_after=%d\n",
           largest_ok, first_fail, (unsigned int)first_fail_code,
           sceKernelTotalFreeMemSize());
  append_line(line);
  snprintf(line, sizeof(line), "max_block_after=%d\ndone=1\n",
           sceKernelMaxFreeMemSize());
  append_line(line);
  printf("MEMPROBE largest_ok=%d first_fail=%d code=%08X free_before=%d\n", largest_ok,
         first_fail, (unsigned int)first_fail_code, free_start);
  return 0;
}
