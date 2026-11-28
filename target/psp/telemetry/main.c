/*
 * telemetry spike - the smallest agent that can prove the wire format.
 *
 * Emits real PSP1 frames to host0: for two streams, batches 60 Hz scalar
 * samples into one frame per second, reports induced drops explicitly, and
 * writes a RESULT line. User-mode only, no kernel imports, no
 * sceKernelExitGame.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("TelemetrySpike", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define REQUEST_PATH "host0:/telemetry/request.txt"
#define RING_CAPACITY 64
#define MAX_FRAME_PAYLOAD 4096

#define FRAME_STREAM_INFO 0x0B
#define FRAME_TELEMETRY 0x10
#define FRAME_DROP_REPORT 0x12

#define PROVENANCE_MEASURED 1
#define PROVENANCE_SYNTHETIC 2

typedef struct {
  unsigned long long ts_us;
  unsigned int seq;
  unsigned char quality;
  unsigned char provenance;
  unsigned int value;
} Slot;

typedef struct {
  unsigned short id;
  unsigned int metric_id;
  unsigned char provenance;
  const char *name;
  unsigned int sample_seq;
  unsigned int frame_seq;
  unsigned int drop_first_seq;
  unsigned int dropped;
  Slot ring[RING_CAPACITY];
  int head;
  int count;
} Stream;

typedef struct {
  int rate_hz;
  int duration_ms;
  int batch_samples;
  int stall_at_ms;
  int stall_ms;
  char out_path[128];
} Config;

static unsigned char g_frame[MAX_FRAME_PAYLOAD + 64];

static unsigned long long g_write_us;

static unsigned int crc_table[256];
static int g_crc_ready;

static void crc_init(void) {
  for (unsigned int i = 0; i < 256; ++i) {
    unsigned int value = i;
    for (int bit = 0; bit < 8; ++bit) {
      value = (value >> 1) ^ (0x82F63B78u & (0u - (value & 1u)));
    }
    crc_table[i] = value;
  }
  g_crc_ready = 1;
}

static unsigned int crc32c(const unsigned char *data, int len) {
  if (!g_crc_ready) {
    crc_init();
  }
  unsigned int crc = 0xFFFFFFFFu;
  for (int i = 0; i < len; ++i) {
    crc = crc_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  }
  return crc ^ 0xFFFFFFFFu;
}

static void put_u16(unsigned char *out, unsigned int value) {
  out[0] = (unsigned char)(value & 0xFF);
  out[1] = (unsigned char)((value >> 8) & 0xFF);
}

static void put_u32(unsigned char *out, unsigned int value) {
  for (int i = 0; i < 4; ++i) {
    out[i] = (unsigned char)((value >> (8 * i)) & 0xFF);
  }
}

static void put_u64(unsigned char *out, unsigned long long value) {
  for (int i = 0; i < 8; ++i) {
    out[i] = (unsigned char)((value >> (8 * i)) & 0xFF);
  }
}

static int write_frame(SceUID fd, unsigned char type, unsigned short stream_id,
                       unsigned int seq, unsigned long long ts_us, const unsigned char *payload,
                       int payload_len) {
  unsigned char *frame = g_frame;
  frame[0] = 'P';
  frame[1] = 'S';
  frame[2] = 'P';
  frame[3] = '1';
  frame[4] = 1; /* major */
  frame[5] = 0; /* minor */
  frame[6] = type;
  frame[7] = 0;
  put_u16(frame + 8, 36);
  put_u16(frame + 10, stream_id);
  put_u32(frame + 12, seq);
  put_u64(frame + 16, ts_us);
  put_u32(frame + 24, (unsigned int)payload_len);
  put_u32(frame + 28, crc32c(frame, 28));
  put_u32(frame + 32, payload_len > 0 ? crc32c(payload, payload_len) : 0u);

  const long long t0 = sceKernelGetSystemTimeWide();
  int ok = sceIoWrite(fd, frame, 36) == 36;
  if (ok && payload_len > 0) {
    ok = sceIoWrite(fd, payload, payload_len) == payload_len;
  }
  g_write_us += (unsigned long long)(sceKernelGetSystemTimeWide() - t0);
  return ok ? 0 : -1;
}

static int write_stream_info(SceUID fd, Stream *stream, unsigned long long ts_us) {
  unsigned char payload[64];
  size_t name_len = strlen(stream->name);
  payload[0] = (unsigned char)(stream->id & 0xFF);
  payload[1] = (unsigned char)((stream->id >> 8) & 0xFF);
  put_u32(payload + 2, stream->metric_id);
  put_u16(payload + 6, 1); /* source: CPU-side agent */
  payload[8] = 4;          /* unit: bytes/count, see the host registry */
  payload[9] = 3;          /* value type: u32 */
  put_u32(payload + 10, 60);
  payload[14] = stream->provenance;
  put_u32(payload + 15, 1);
  put_u16(payload + 19, (unsigned int)name_len);
  memcpy(payload + 21, stream->name, name_len);
  return write_frame(fd, FRAME_STREAM_INFO, stream->id, 0, ts_us, payload,
                     (int)(21 + name_len));
}

static void push_sample(Stream *stream, unsigned long long ts_us, unsigned int value) {
  ++stream->sample_seq;
  Slot slot;
  slot.ts_us = ts_us;
  slot.seq = stream->sample_seq;
  slot.quality = 0;
  slot.provenance = stream->provenance;
  slot.value = value;

  if (stream->count == RING_CAPACITY) {
    /* Drop the oldest sample and remember where the gap starts. */
    if (stream->dropped == 0) {
      stream->drop_first_seq = stream->ring[stream->head].seq;
    }
    ++stream->dropped;
    stream->head = (stream->head + 1) % RING_CAPACITY;
    --stream->count;
  }
  const int index = (stream->head + stream->count) % RING_CAPACITY;
  stream->ring[index] = slot;
  ++stream->count;
}

static int flush_stream(SceUID fd, Stream *stream, unsigned long long ts_us) {
  if (stream->count == 0 && stream->dropped == 0) {
    return 0;
  }

  if (stream->count > 0) {
    unsigned char *payload = g_frame + 64;
    put_u16(payload, (unsigned int)stream->count);
    put_u16(payload + 2, 4); /* fixed 4-byte samples */
    int at = 4;
    unsigned long long first_ts = 0;
    unsigned long long last_ts = 0;
    for (int i = 0; i < stream->count; ++i) {
      const Slot *slot = &stream->ring[(stream->head + i) % RING_CAPACITY];
      put_u64(payload + at, slot->ts_us);
      put_u32(payload + at + 8, slot->seq);
      payload[at + 12] = slot->quality;
      payload[at + 13] = slot->provenance;
      put_u32(payload + at + 14, slot->value);
      at += 18;
      if (first_ts == 0) {
        first_ts = slot->ts_us;
      }
      last_ts = slot->ts_us;
    }
    ++stream->frame_seq;
    if (write_frame(fd, FRAME_TELEMETRY, stream->id, stream->frame_seq,
                    last_ts != 0 ? last_ts : ts_us, payload, at) != 0) {
      return -1;
    }
    stream->head = (stream->head + stream->count) % RING_CAPACITY;
    stream->count = 0;
  }

  if (stream->dropped > 0) {
    unsigned char report[11];
    put_u16(report, stream->id);
    put_u32(report + 2, stream->drop_first_seq);
    put_u32(report + 6, stream->dropped);
    report[10] = 1; /* ring overflow */
    ++stream->frame_seq;
    if (write_frame(fd, FRAME_DROP_REPORT, stream->id, stream->frame_seq, ts_us, report, 11) !=
        0) {
      return -1;
    }
    stream->dropped = 0;
  }
  return 0;
}

static int read_config(Config *config) {
  config->rate_hz = 60;
  config->duration_ms = 20000;
  config->batch_samples = 60;
  config->stall_at_ms = 0;
  config->stall_ms = 0;
  strcpy(config->out_path, "host0:/telemetry/frames.bin");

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
      char *value = eq + 1;
      size_t value_len = strlen(value);
      while (value_len > 0 && (value[value_len - 1] == '\r' || value[value_len - 1] == ' ')) {
        value[--value_len] = '\0';
      }
      if (strcmp(line, "rate_hz") == 0) {
        config->rate_hz = atoi(value);
      } else if (strcmp(line, "duration_ms") == 0) {
        config->duration_ms = atoi(value);
      } else if (strcmp(line, "batch_samples") == 0) {
        config->batch_samples = atoi(value);
      } else if (strcmp(line, "stall_at_ms") == 0) {
        config->stall_at_ms = atoi(value);
      } else if (strcmp(line, "stall_ms") == 0) {
        config->stall_ms = atoi(value);
      } else if (strcmp(line, "out_path") == 0) {
        strncpy(config->out_path, value, sizeof(config->out_path) - 1);
      }
    }
    line = strtok(NULL, "\n");
  }
  return 0;
}

int main(void) {
  Config config;
  if (read_config(&config) < 0) {
    printf("TELEMETRY fail reason=no_request\n");
    return 1;
  }
  if (config.rate_hz <= 0 || config.rate_hz > 1000 || config.batch_samples <= 0 ||
      config.batch_samples > RING_CAPACITY) {
    printf("TELEMETRY fail reason=bad_config\n");
    return 1;
  }

  SceUID fd = sceIoOpen(config.out_path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    printf("TELEMETRY fail reason=open %08X\n", (unsigned int)fd);
    return 1;
  }

  Stream counter = {1, 0x1000, PROVENANCE_SYNTHETIC, "spike.counter", 0, 0, 0, 0, {{0}}, 0, 0};
  Stream memory = {2, 0x0101, PROVENANCE_MEASURED, "mem.main_free", 0, 0, 0, 0, {{0}}, 0, 0};

  const unsigned long long start = sceKernelGetSystemTimeWide();
  if (write_stream_info(fd, &counter, start) != 0 || write_stream_info(fd, &memory, start) != 0) {
    printf("TELEMETRY fail reason=write_info\n");
    sceIoClose(fd);
    return 1;
  }

  const long long interval_us = 1000000 / config.rate_hz;
  const long long duration_us = (long long)config.duration_ms * 1000;
  const long long stall_at_us = (long long)config.stall_at_ms * 1000;
  const long long stall_end_us = stall_at_us + (long long)config.stall_ms * 1000;

  unsigned int tick = 0;
  unsigned int written_samples = 0;
  unsigned int total_dropped = 0;
  unsigned int frames = 0;

  for (;;) {
    const long long now = sceKernelGetSystemTimeWide();
    const long long elapsed = now - start;
    if (elapsed >= duration_us) {
      break;
    }

    /* Monotonic device time at send, as the protocol defines it. Mixing this
     * with time-since-start made the first trace claim 3.4 hours. */
    push_sample(&counter, (unsigned long long)now, tick);
    ++written_samples;
    if (tick % (unsigned int)config.rate_hz == 0) {
      push_sample(&memory, (unsigned long long)now,
                  (unsigned int)sceKernelTotalFreeMemSize());
    }

    const int stalling = config.stall_ms > 0 && elapsed >= stall_at_us && elapsed < stall_end_us;
    if (!stalling && (tick + 1) % (unsigned int)config.batch_samples == 0) {
      total_dropped += counter.dropped + memory.dropped;
      if (flush_stream(fd, &counter, (unsigned long long)now) != 0 ||
          flush_stream(fd, &memory, (unsigned long long)now) != 0) {
        printf("TELEMETRY fail reason=write_frame\n");
        sceIoClose(fd);
        return 1;
      }
      frames += 2;
    }

    ++tick;
    const long long next = start + (long long)tick * interval_us;
    const long long wait = next - sceKernelGetSystemTimeWide();
    if (wait > 0) {
      sceKernelDelayThread((SceUInt)wait);
    }
  }

  total_dropped += counter.dropped + memory.dropped;
  flush_stream(fd, &counter, sceKernelGetSystemTimeWide());
  flush_stream(fd, &memory, sceKernelGetSystemTimeWide());
  sceIoClose(fd);

  printf("RESULT ok ticks=%u samples=%u frames=%u dropped=%u write_us=%llu\n", tick,
         written_samples, frames, total_dropped, g_write_us);
  return 0;
}
