/*
 * usbmark probe - measures the PSPLink/USBHostFS link from the console side.
 *
 * Driven by tools/usbmark on the host: the host writes request.txt, launches
 * this module over the existing bridge, and reads result.txt back. Nothing
 * here talks to the USB driver directly; every number comes from timing
 * file I/O on host0:.
 *
 * Never call sceKernelExitGame: it ends the PSPLink session and takes the
 * console to the XMB. Returning from main is enough for a psplink module.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspsysmem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("USBMark", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define REQUEST_PATH "host0:/usbmark/request.txt"
#define MAX_SAMPLES 8192
#define FREE_MEM_PROBE_BYTES (1024 * 1024)

typedef struct {
  char direction[16];
  int block_bytes;
  int total_bytes;
  int duration_ms;
  int warmup_ms;
  int verify;
  char data_path[128];
  char result_path[128];
} Request;

static unsigned int latencies[MAX_SAMPLES];

/* Deterministic pattern so a corrupted or reordered block is visible. */
static unsigned char expected_byte(unsigned int offset) {
  return (unsigned char)((offset * 31u + 7u) & 0xFFu);
}

static void fill_pattern(unsigned char *buf, int len, unsigned int offset) {
  for (int i = 0; i < len; ++i) {
    buf[i] = expected_byte(offset + (unsigned int)i);
  }
}

static int verify_pattern(const unsigned char *buf, int len, unsigned int offset) {
  int bad = 0;
  for (int i = 0; i < len; ++i) {
    if (buf[i] != expected_byte(offset + (unsigned int)i)) {
      ++bad;
    }
  }
  return bad;
}

static void trim(char *text) {
  size_t len = strlen(text);
  while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r' || text[len - 1] == ' ')) {
    text[--len] = '\0';
  }
}

static int read_request(Request *req) {
  memset(req, 0, sizeof(*req));
  strcpy(req->direction, "read");
  req->block_bytes = 64 * 1024;
  req->duration_ms = 30000;
  req->warmup_ms = 1000;
  req->verify = 1;
  strcpy(req->data_path, "host0:/usbmark/data.bin");
  strcpy(req->result_path, "host0:/usbmark/result.txt");

  SceUID fd = sceIoOpen(REQUEST_PATH, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return -1;
  }
  char text[512];
  int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return -1;
  }
  text[len] = '\0';

  char *line = strtok(text, "\n");
  while (line != NULL) {
    char *eq = strchr(line, '=');
    if (eq != NULL) {
      *eq = '\0';
      char *key = line;
      char *value = eq + 1;
      trim(value);
      if (strcmp(key, "direction") == 0) {
        snprintf(req->direction, sizeof(req->direction), "%s", value);
      } else if (strcmp(key, "block_bytes") == 0) {
        req->block_bytes = atoi(value);
      } else if (strcmp(key, "total_bytes") == 0) {
        req->total_bytes = atoi(value);
      } else if (strcmp(key, "duration_ms") == 0) {
        req->duration_ms = atoi(value);
      } else if (strcmp(key, "warmup_ms") == 0) {
        req->warmup_ms = atoi(value);
      } else if (strcmp(key, "verify") == 0) {
        req->verify = atoi(value);
      } else if (strcmp(key, "data_path") == 0) {
        snprintf(req->data_path, sizeof(req->data_path), "%s", value);
      } else if (strcmp(key, "result_path") == 0) {
        snprintf(req->result_path, sizeof(req->result_path), "%s", value);
      }
    }
    line = strtok(NULL, "\n");
  }
  return 0;
}

static void write_result(const char *path, const char *body) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    printf("usbmark: cannot write %s (%08X)\n", path, (unsigned int)fd);
    return;
  }
  sceIoWrite(fd, body, (SceSize)strlen(body));
  sceIoClose(fd);
}

static int compare_uint(const void *a, const void *b) {
  unsigned int x = *(const unsigned int *)a;
  unsigned int y = *(const unsigned int *)b;
  return (x > y) - (x < y);
}

static unsigned int percentile(const unsigned int *sorted, int count, int pct) {
  if (count <= 0) {
    return 0;
  }
  int index = (count - 1) * pct / 100;
  return sorted[index];
}

int main(void) {
  Request req;
  int free_start = sceKernelTotalFreeMemSize();

  if (read_request(&req) < 0) {
    char body[256];
    snprintf(body, sizeof(body),
             "result=fail\nreason=no_request\nrequest=%s\nfree_mem_start=%d\n", REQUEST_PATH,
             free_start);
    write_result("host0:/usbmark/result.txt", body);
    printf("usbmark: request file missing\n");
    return 1;
  }

  /* Measured: requesting PSP_MEMORY_PARTITION_USER still allocates from the
   * calling partition, which holds only a few hundred kilobytes once PSPLink
   * is loaded. That is the real block-size ceiling (512 KiB works, 1 MiB does
   * not), not the USB stack. */
  SceUID block_id =
      sceKernelAllocPartitionMemory(PSP_MEMORY_PARTITION_USER, "usbmark-buf",
                                    PSP_SMEM_Low, req.block_bytes, NULL);
  if (block_id < 0) {
    char body[512];
    snprintf(body, sizeof(body),
             "result=fail\nreason=alloc\nblock_bytes=%d\nfree_mem_start=%d\nalloc_error=%08X\n",
             req.block_bytes, free_start, (unsigned int)block_id);
    write_result(req.result_path, body);
    printf("usbmark: buffer allocation failed (%08X) for %d bytes, %d free\n",
           (unsigned int)block_id, req.block_bytes, free_start);
    return 1;
  }
  unsigned char *buf = (unsigned char *)sceKernelGetBlockHeadAddr(block_id);
  free_start = sceKernelTotalFreeMemSize();

  int is_write = strcmp(req.direction, "write") == 0;
  int flags = is_write ? (PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC) : PSP_O_RDONLY;
  SceUID fd = sceIoOpen(is_write ? "host0:/usbmark/out.bin" : req.data_path, flags, 0666);
  if (fd < 0) {
    char body[512];
    snprintf(body, sizeof(body),
             "result=fail\nreason=open\ndirection=%s\nblock_bytes=%d\nfree_mem_start=%d\n"
             "open_error=%08X\n",
             req.direction, req.block_bytes, free_start, (unsigned int)fd);
    write_result(req.result_path, body);
    printf("usbmark: open failed (%08X)\n", (unsigned int)fd);
    sceKernelFreePartitionMemory(block_id);
    return 1;
  }

  const long long warmup_us = (long long)req.warmup_ms * 1000;
  /* A short run can finish inside the warm-up window. Cap warm-up at one
   * eighth of the planned blocks so a fast transfer still has samples. */
  int warmup_cap_blocks = 2147483647;
  if (req.total_bytes > 0) {
    int planned = req.total_bytes / req.block_bytes;
    if (planned < 1) {
      planned = 1;
    }
    warmup_cap_blocks = planned / 8;
    if (warmup_cap_blocks < 1) {
      warmup_cap_blocks = 1;
    }
  }
  const long long duration_us = (long long)req.duration_ms * 1000;
  const long long loop_start = sceKernelGetSystemTimeWide();

  int recorded = 0;
  int warm_blocks = 0;
  int blocks = 0;
  long long bytes = 0;
  long long bytes_all = 0;
  int errors = 0;
  int gaps = 0;
  int short_ios = 0;
  int mismatches = 0;
  long long first_start = 0;
  long long last_end = 0;
  char fail_reason[32] = "";

  for (;;) {
    long long offset = (long long)blocks * req.block_bytes;
    if (req.total_bytes > 0 && offset >= req.total_bytes) {
      break;
    }
    int want = req.block_bytes;
    if (req.total_bytes > 0 && offset + want > req.total_bytes) {
      want = (int)(req.total_bytes - offset);
    }

    if (is_write) {
      fill_pattern(buf, want, (unsigned int)offset);
    }

    long long t0 = sceKernelGetSystemTimeWide();
    int moved = is_write ? sceIoWrite(fd, buf, want) : sceIoRead(fd, buf, want);
    long long t1 = sceKernelGetSystemTimeWide();

    if (moved < 0) {
      errors++;
      snprintf(fail_reason, sizeof(fail_reason), "io_error");
      break;
    }
    if (moved > 0 && moved != want) {
      short_ios++;
    }
    if (!is_write && req.verify && moved > 0) {
      int bad = verify_pattern(buf, moved, (unsigned int)offset);
      if (bad > 0) {
        mismatches += bad;
        gaps++;
      }
    }

    int warming = blocks < warmup_cap_blocks && (t0 - loop_start) < warmup_us;
    if (recorded < MAX_SAMPLES) {
      latencies[recorded] = (unsigned int)(t1 - t0);
    }
    recorded++;
    if (warming) {
      warm_blocks = recorded;
    } else {
      if (first_start == 0) {
        first_start = t0;
      }
      last_end = t1;
      bytes += moved;
    }
    bytes_all += moved;

    blocks++;
    if (moved == 0) {
      /* A duration-bound read wraps to the start of the source so the load
       * lasts the requested window instead of ending at EOF. That EOF read is
       * not a short transfer and must not be counted as one. */
      if (req.total_bytes <= 0 && !is_write && sceIoLseek(fd, 0, PSP_SEEK_SET) >= 0) {
        continue;
      }
      short_ios++;
      break;
    }
    if (req.total_bytes <= 0 && (t1 - loop_start) >= duration_us) {
      break;
    }
  }
  sceIoClose(fd);

  int stored = recorded < MAX_SAMPLES ? recorded : MAX_SAMPLES;
  int warmup_applied = 1;
  if (warm_blocks >= stored) {
    /* The run finished inside the warm-up window. Report every block and say
     * so, rather than returning an empty result. */
    warm_blocks = 0;
    warmup_applied = 0;
    bytes = bytes_all;
    first_start = loop_start;
    last_end = sceKernelGetSystemTimeWide();
  }
  int valid = stored - warm_blocks;
  unsigned int *samples = latencies + warm_blocks;
  qsort(samples, (size_t)valid, sizeof(unsigned int), compare_uint);
  long long elapsed = last_end > first_start ? (last_end - first_start) : 0;
  double mib_per_s = elapsed > 0 ? ((double)bytes / 1048576.0) / ((double)elapsed / 1000000.0) : 0.0;

  char body[1024];
  int body_len;
  int ok = elapsed > 0 && bytes > 0;
  if (!ok) {
    body_len = snprintf(body, sizeof(body),
                        "result=fail\nreason=%s\ndirection=%s\nblock_bytes=%d\nbytes_moved=%lld\n"
                        "blocks=%d\nerrors=%d\nshort_ios=%d\nfree_mem_start=%d\n",
                        fail_reason[0] ? fail_reason : "no_data", req.direction, req.block_bytes,
                        bytes, blocks, errors, short_ios, free_start);
  } else {
    body_len = snprintf(
        body, sizeof(body),
        "result=ok\ndirection=%s\nblock_bytes=%d\ntotal_bytes=%d\nbytes_moved=%lld\n"
        "blocks=%d\nsamples=%d\nelapsed_us=%lld\nmib_per_s=%.3f\nmin_us=%u\np50_us=%u\n"
        "p95_us=%u\np99_us=%u\nmax_us=%u\nerrors=%d\nsequence_gaps=%d\nshort_ios=%d\n"
        "warmup_applied=%d\nmismatch_bytes=%d\nwarmup_ms=%d\nverify=%d\nfree_mem_start=%d\n"
        "buffer_bytes=%d\n"
        "done=1\n",
        req.direction, req.block_bytes, req.total_bytes, bytes, blocks, valid, elapsed,
        mib_per_s, percentile(samples, valid, 0), percentile(samples, valid, 50),
        percentile(samples, valid, 95), percentile(samples, valid, 99),
        valid > 0 ? samples[valid - 1] : 0, errors, gaps, short_ios, warmup_applied, mismatches,
        req.warmup_ms, req.verify, free_start, req.block_bytes);
  }
  (void)body_len;
  write_result(req.result_path, body);
  printf("RESULT %s %s %d bytes=%lld blocks=%d elapsed_us=%lld mib_s=%.3f errors=%d\n",
         ok ? "ok" : "fail", req.direction, req.block_bytes, bytes, blocks, elapsed, mib_per_s,
         errors);

  sceKernelFreePartitionMemory(block_id);
  return 0;
}
