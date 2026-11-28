/*
 * telemetry agent v2 - live path.
 *
 * Adopted channel (S3-01): one file per frame under host0:/telemetry/out/.
 * A file that exists is a complete frame, so the host never has to rebuild a
 * boundary or guard against a slot being rewritten.
 *
 * Control is a file the agent polls at 10 Hz: the host writes
 * host0:/telemetry/control.txt, the agent applies it and acknowledges with an
 * ACK frame. That is a limitation of the PSPLink path, not a choice to hide.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("TelemetrySpike", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define CONTROL_PATH "host0:/telemetry/control.txt"
#define OUT_DIR "host0:/telemetry/out"
#define RING_CAPACITY 64
#define MAX_FRAME_PAYLOAD 4096
#define CONTROL_POLL_MS 100

#define FRAME_HELLO_ACK 0x02
#define FRAME_CAPS 0x03
#define FRAME_STREAM_INFO 0x0B
#define FRAME_ACK 0x0E
#define FRAME_TELEMETRY 0x10
#define FRAME_DROP_REPORT 0x12

#define PROVENANCE_MEASURED 1
#define PROVENANCE_SYNTHETIC 2

typedef struct {
  int rate_hz;
  int duration_ms;
  int batch_samples;
  int stop;
  /* Fault injection: emulates a slow medium so the drop path can be tested.
   * Zero in every normal run; recorded as injected in the measurement. */
  int write_delay_us;
} Config;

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

static unsigned char g_frame[MAX_FRAME_PAYLOAD + 64];
static unsigned int g_frame_files;
static unsigned long long g_write_us;
static int g_write_delay_us;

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

/* One complete frame per file: create, write, close. */
static int write_frame(unsigned char type, unsigned short stream_id, unsigned int seq,
                       unsigned long long ts_us, const unsigned char *payload, int payload_len) {
  const long long t0 = sceKernelGetSystemTimeWide();
  char path[64];
  snprintf(path, sizeof(path), OUT_DIR "/f-%06u.bin", ++g_frame_files);
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return -1;
  }

  unsigned char *frame = g_frame;
  frame[0] = 'P';
  frame[1] = 'S';
  frame[2] = 'P';
  frame[3] = '1';
  frame[4] = 1;
  frame[5] = 1;
  frame[6] = type;
  frame[7] = 0;
  put_u16(frame + 8, 36);
  put_u16(frame + 10, stream_id);
  put_u32(frame + 12, seq);
  put_u64(frame + 16, ts_us);
  put_u32(frame + 24, (unsigned int)payload_len);
  put_u32(frame + 28, crc32c(frame, 28));
  put_u32(frame + 32, payload_len > 0 ? crc32c(payload, payload_len) : 0u);

  int ok = sceIoWrite(fd, frame, 36) == 36;
  if (ok && payload_len > 0) {
    ok = sceIoWrite(fd, payload, payload_len) == payload_len;
  }
  sceIoClose(fd);
  g_write_us += (unsigned long long)(sceKernelGetSystemTimeWide() - t0);
  if (g_write_delay_us > 0) {
    sceKernelDelayThread((SceUInt)g_write_delay_us);
  }
  return ok ? 0 : -1;
}

static int write_hello_ack(unsigned long long ts_us) {
  unsigned char payload[64];
  payload[0] = 1; /* major */
  payload[1] = 1; /* minor */
  put_u32(payload + 2, 0); /* nonce */
  put_u16(payload + 6, 1); /* PSP */
  put_u32(payload + 8, 2); /* backend version */
  const char *model = "PSP";
  const char *firmware = "6.60";
  put_u16(payload + 12, (unsigned int)strlen(model));
  memcpy(payload + 14, model, strlen(model));
  int at = 14 + (int)strlen(model);
  put_u16(payload + at, (unsigned int)strlen(firmware));
  memcpy(payload + at + 2, firmware, strlen(firmware));
  at += 2 + (int)strlen(firmware);
  return write_frame(FRAME_HELLO_ACK, 0, 1, ts_us, payload, at);
}

static int write_caps(unsigned long long ts_us, int ring_bytes) {
  unsigned char payload[24];
  put_u64(payload, (1ull << 0) | (1ull << 1) | (1ull << 6));
  put_u32(payload + 8, 1);
  put_u32(payload + 12, 4096);
  put_u32(payload + 16, 64 * 1024);
  put_u32(payload + 20, (unsigned int)ring_bytes);
  return write_frame(FRAME_CAPS, 0, 2, ts_us, payload, 24);
}

static int write_ack(unsigned long long ts_us, unsigned short status) {
  unsigned char payload[2];
  put_u16(payload, status);
  return write_frame(FRAME_ACK, 0, 3, ts_us, payload, 2);
}

static int write_stream_info(Stream *stream, unsigned long long ts_us) {
  unsigned char payload[64];
  size_t name_len = strlen(stream->name);
  put_u16(payload, stream->id);
  put_u32(payload + 2, stream->metric_id);
  put_u16(payload + 6, 1);
  payload[8] = 4;
  payload[9] = 3;
  put_u32(payload + 10, 60);
  payload[14] = stream->provenance;
  put_u32(payload + 15, 1);
  put_u16(payload + 19, (unsigned int)name_len);
  memcpy(payload + 21, stream->name, name_len);
  return write_frame(FRAME_STREAM_INFO, stream->id, 0, ts_us, payload, (int)(21 + name_len));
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

static int flush_stream(Stream *stream, unsigned long long ts_us) {
  if (stream->count == 0 && stream->dropped == 0) {
    return 0;
  }
  if (stream->count > 0) {
    unsigned char *payload = g_frame + 64;
    put_u16(payload, (unsigned int)stream->count);
    put_u16(payload + 2, 4);
    int at = 4;
    unsigned long long last_ts = 0;
    for (int i = 0; i < stream->count; ++i) {
      const Slot *slot = &stream->ring[(stream->head + i) % RING_CAPACITY];
      put_u64(payload + at, slot->ts_us);
      put_u32(payload + at + 8, slot->seq);
      payload[at + 12] = slot->quality;
      payload[at + 13] = slot->provenance;
      put_u32(payload + at + 14, slot->value);
      at += 18;
      last_ts = slot->ts_us;
    }
    ++stream->frame_seq;
    if (write_frame(FRAME_TELEMETRY, stream->id, stream->frame_seq,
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
    report[10] = 1;
    ++stream->frame_seq;
    if (write_frame(FRAME_DROP_REPORT, stream->id, stream->frame_seq, ts_us, report, 11) != 0) {
      return -1;
    }
    stream->dropped = 0;
  }
  return 0;
}

static int read_control(Config *config, char *raw, size_t raw_size) {
  SceUID fd = sceIoOpen(CONTROL_PATH, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return -1;
  }
  const int len = sceIoRead(fd, raw, (SceSize)(raw_size - 1));
  sceIoClose(fd);
  if (len <= 0) {
    raw[0] = '\0';
    return -1;
  }
  raw[len] = '\0';

  config->stop = 0;
  char *line = strtok(raw, "\n");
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
      } else if (strcmp(line, "batch_samples") == 0) {
        config->batch_samples = atoi(value);
      } else if (strcmp(line, "duration_ms") == 0) {
        config->duration_ms = atoi(value);
      } else if (strcmp(line, "write_delay_us") == 0) {
        config->write_delay_us = atoi(value);
      } else if (strcmp(line, "command") == 0 && strcmp(value, "stop") == 0) {
        config->stop = 1;
      }
    }
    line = strtok(NULL, "\n");
  }
  return 0;
}

int main(void) {
  Config config = {60, 20000, 60, 0, 0};
  char raw[256];
  char previous[256] = "";
  int have_config = read_control(&config, raw, sizeof(raw)) == 0;
  if (have_config) {
    snprintf(previous, sizeof(previous), "%s", raw);
  }
  if (!have_config) {
    printf("TELEMETRY fail reason=no_control\n");
    return 1;
  }
  g_write_delay_us = config.write_delay_us;

  sceIoMkdir(OUT_DIR, 0777);

  const long long start = sceKernelGetSystemTimeWide();
  if (write_hello_ack(start) != 0 || write_caps(start, RING_CAPACITY * (int)sizeof(Slot)) != 0) {
    printf("TELEMETRY fail reason=write_identity\n");
    return 1;
  }
  if (write_ack(start, 0) != 0) {
    printf("TELEMETRY fail reason=write_ack\n");
    return 1;
  }

  Stream counter = {1, 0x1000, PROVENANCE_SYNTHETIC, "spike.counter", 0, 0, 0, 0, {{0}}, 0, 0};
  Stream memory = {2, 0x0101, PROVENANCE_MEASURED, "mem.main_free", 0, 0, 0, 0, {{0}}, 0, 0};
  write_stream_info(&counter, start);
  write_stream_info(&memory, start);

  const long long duration_us = (long long)config.duration_ms * 1000;
  unsigned int tick = 0;
  unsigned int total_dropped = 0;
  long long last_poll = start;

  for (;;) {
    const long long now = sceKernelGetSystemTimeWide();
    if (now - start >= duration_us) {
      break;
    }

    if (now - last_poll >= CONTROL_POLL_MS * 1000) {
      last_poll = now;
      char polled[256];
      if (read_control(&config, polled, sizeof(polled)) == 0) {
        if (strcmp(polled, previous) != 0) {
          snprintf(previous, sizeof(previous), "%s", polled);
          write_ack((unsigned long long)now, 0);
        }
      }
      if (config.stop) {
        break;
      }
    }

    push_sample(&counter, (unsigned long long)now, tick);
    if (tick % (unsigned int)config.rate_hz == 0) {
      push_sample(&memory, (unsigned long long)now, (unsigned int)sceKernelTotalFreeMemSize());
    }

    if ((tick + 1) % (unsigned int)config.batch_samples == 0) {
      total_dropped += counter.dropped + memory.dropped;
      if (flush_stream(&counter, (unsigned long long)now) != 0 ||
          flush_stream(&memory, (unsigned long long)now) != 0) {
        printf("TELEMETRY fail reason=write_frame\n");
        return 1;
      }
    }

    ++tick;
    const long long interval_us = 1000000 / config.rate_hz;
    const long long next = (long long)start + (long long)tick * interval_us;
    const long long wait = next - sceKernelGetSystemTimeWide();
    if (wait > 0) {
      sceKernelDelayThread((SceUInt)wait);
    }
  }

  total_dropped += counter.dropped + memory.dropped;
  flush_stream(&counter, sceKernelGetSystemTimeWide());
  flush_stream(&memory, sceKernelGetSystemTimeWide());
  write_ack(sceKernelGetSystemTimeWide(), 0);

  printf("RESULT ok ticks=%u frames=%u dropped=%u write_us=%llu\n", tick, g_frame_files,
         total_dropped, g_write_us);
  return 0;
}
