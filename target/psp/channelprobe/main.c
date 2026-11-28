/*
 * channelprobe - compares three ways to get bytes off the console through
 * host0:, because a hostfs file's size is only recorded on close.
 *
 *   a  one file, close and reopen per frame (append)
 *   b  one file per frame (create, write, close)
 *   c  a ring of fixed slot files, overwritten in turn
 *
 * Each strategy writes the same number of equally sized frames with the same
 * pacing, so the differences are the mechanism, not the payload. The host
 * measures how long until the first frame is readable; the probe measures the
 * device's own time in open/close versus write.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspsysmem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("ChannelProbe", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define REQUEST_PATH "host0:/channel/request.txt"
#define MAX_FRAME_BYTES (64 * 1024)
#define RING_SLOTS 8

typedef struct {
  char strategy;
  int frames;
  int frame_bytes;
  int interval_ms;
} Config;

static unsigned char g_buffer[MAX_FRAME_BYTES];

static int read_config(Config *config) {
  config->strategy = 'a';
  config->frames = 32;
  config->frame_bytes = 64 * 1024;
  config->interval_ms = 10;

  SceUID fd = sceIoOpen(REQUEST_PATH, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return -1;
  }
  char text[256];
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
      char *value = eq + 1;
      size_t value_len = strlen(value);
      while (value_len > 0 && (value[value_len - 1] == '\r' || value[value_len - 1] == ' ')) {
        value[--value_len] = '\0';
      }
      if (strcmp(line, "strategy") == 0 && value[0] != '\0') {
        config->strategy = value[0];
      } else if (strcmp(line, "frames") == 0) {
        config->frames = atoi(value);
      } else if (strcmp(line, "frame_bytes") == 0) {
        config->frame_bytes = atoi(value);
      } else if (strcmp(line, "interval_ms") == 0) {
        config->interval_ms = atoi(value);
      }
    }
    line = strtok(NULL, "\n");
  }
  return 0;
}

static void frame_path(char strategy, int index, char *out, size_t out_size) {
  if (strategy == 'a') {
    snprintf(out, out_size, "host0:/channel/stream-a.bin");
  } else if (strategy == 'b') {
    snprintf(out, out_size, "host0:/channel/frame-%03d.bin", index);
  } else {
    snprintf(out, out_size, "host0:/channel/slot-%d.bin", index % RING_SLOTS);
  }
}

int main(void) {
  Config config;
  if (read_config(&config) < 0) {
    printf("CHANNEL fail reason=no_request\n");
    return 1;
  }
  if (config.frame_bytes <= 0 || config.frame_bytes > MAX_FRAME_BYTES || config.frames <= 0 ||
      config.frames > 1000) {
    printf("CHANNEL fail reason=bad_config\n");
    return 1;
  }
  for (int i = 0; i < config.frame_bytes; ++i) {
    g_buffer[i] = (unsigned char)((i * 31 + 7) & 0xFF);
  }

  /* The host measures first-readable latency from this marker, so module
   * load time is not counted as channel latency. */
  SceUID start = sceIoOpen("host0:/channel/start.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (start >= 0) {
    sceIoClose(start);
  }

  unsigned long long open_us = 0;
  unsigned long long write_us = 0;
  int opens = 0;
  int failures = 0;
  char path[64];

  for (int frame = 0; frame < config.frames; ++frame) {
    frame_path(config.strategy, frame, path, sizeof(path));

    const int flags = (config.strategy == 'a')
                          ? (PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND)
                          : (PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC);

    const long long t0 = sceKernelGetSystemTimeWide();
    SceUID fd = sceIoOpen(path, flags, 0666);
    const long long t1 = sceKernelGetSystemTimeWide();
    if (fd < 0) {
      ++failures;
      continue;
    }
    const int moved = sceIoWrite(fd, g_buffer, config.frame_bytes);
    const long long t2 = sceKernelGetSystemTimeWide();
    sceIoClose(fd);
    const long long t3 = sceKernelGetSystemTimeWide();

    open_us += (unsigned long long)(t1 - t0) + (unsigned long long)(t3 - t2);
    write_us += (unsigned long long)(t2 - t1);
    ++opens;
    if (moved != config.frame_bytes) {
      ++failures;
    }
    if (config.interval_ms > 0) {
      sceKernelDelayThread((SceUInt)(config.interval_ms * 1000));
    }
  }

  /* A done marker that the host can poll without racing a frame write. */
  SceUID done = sceIoOpen("host0:/channel/done.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (done >= 0) {
    char text[128];
    int len = snprintf(text, sizeof(text), "frames=%d\nopens=%d\nfailures=%d\n", config.frames,
                       opens, failures);
    sceIoWrite(done, text, (SceSize)len);
    sceIoClose(done);
  }

  printf("RESULT strategy=%c frames=%d opens=%d failures=%d open_us=%llu write_us=%llu\n",
         config.strategy, config.frames, opens, failures, open_us, write_us);
  return 0;
}
