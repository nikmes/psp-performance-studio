/*
 * telemetry agent v3 - sampler thread plus writer thread.
 *
 * v2 was single-threaded: a slow write blocked the sampler, so samples were
 * silently thinned and dropped stayed at zero. That violates the "no silent
 * gaps" rule, so sampling and writing are now separate threads joined by a
 * bounded ring.
 *
 * The sampler never blocks on I/O. When the ring is full it drops the oldest
 * sample, remembers where the gap starts, and the writer turns that into one
 * DROP_REPORT per gap. A slow medium therefore costs reported samples, not
 * unrecorded ones.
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
#define RING_SLOTS 256
#define MAX_BATCH 64
#define MAX_FRAME_PAYLOAD 4096
#define CONTROL_POLL_MS 100
#define WRITER_SLEEP_MS 15

#define FRAME_HELLO_ACK 0x02
#define FRAME_CAPS 0x03
#define FRAME_STREAM_INFO 0x0B
#define FRAME_ACK 0x0E
#define FRAME_TELEMETRY 0x10
#define FRAME_DROP_REPORT 0x12

#define STREAM_COUNT 3

typedef struct {
  unsigned short stream;
  unsigned long long ts_us;
  unsigned int seq;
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
  unsigned int dropped;
  unsigned int drop_first_seq;
} StreamInfo;

typedef struct {
  int rate_hz;
  int duration_ms;
  int batch_samples;
  int stop;
  int write_delay_us;
  unsigned int hello_nonce;
} Config;

typedef struct {
  Slot ring[RING_SLOTS];
  int head;
  int count;
  int stop;
  Config config;
  StreamInfo streams[STREAM_COUNT];
  SceUID lock;
  /* Serialises complete frame writes: the writer thread and the control ACK
   * both use one frame buffer, and racing them corrupts a frame. */
  SceUID write_lock;
  unsigned int frame_files;
  unsigned long long write_us;
  unsigned int ticks;
  unsigned int total_dropped;
} Shared;

static Shared g_shared;
static char g_out_dir[64];
static unsigned char g_frame[MAX_FRAME_PAYLOAD + 64];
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

static void lock(Shared *shared) { sceKernelWaitSema(shared->lock, 1, NULL); }
static void unlock(Shared *shared) { sceKernelSignalSema(shared->lock, 1); }

static int write_frame(Shared *shared, unsigned char type, unsigned short stream_id,
                       unsigned int seq, unsigned long long ts_us, const unsigned char *payload,
                       int payload_len) {
  sceKernelWaitSema(shared->write_lock, 1, NULL);
  const long long t0 = sceKernelGetSystemTimeWide();
  char path[96];
  snprintf(path, sizeof(path), "%s/f-%06u.bin", g_out_dir, ++shared->frame_files);
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    sceKernelSignalSema(shared->write_lock, 1);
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
  shared->write_us += (unsigned long long)(sceKernelGetSystemTimeWide() - t0);
  if (shared->config.write_delay_us > 0) {
    sceKernelDelayThread((SceUInt)shared->config.write_delay_us);
  }
  sceKernelSignalSema(shared->write_lock, 1);
  return ok ? 0 : -1;
}

static int write_hello_ack(Shared *shared, unsigned long long ts_us) {
  unsigned char payload[64];
  payload[0] = 1;
  payload[1] = 1;
  put_u32(payload + 2, shared->config.hello_nonce);
  put_u16(payload + 6, 1);
  put_u32(payload + 8, 3);
  const char *model = "PSP";
  const char *firmware = "6.60";
  put_u16(payload + 12, (unsigned int)strlen(model));
  memcpy(payload + 14, model, strlen(model));
  int at = 14 + (int)strlen(model);
  put_u16(payload + at, (unsigned int)strlen(firmware));
  memcpy(payload + at + 2, firmware, strlen(firmware));
  at += 2 + (int)strlen(firmware);
  return write_frame(shared, FRAME_HELLO_ACK, 0, 1, ts_us, payload, at);
}

static int write_caps(Shared *shared, unsigned long long ts_us) {
  unsigned char payload[24];
  put_u64(payload, (1ull << 0) | (1ull << 1) | (1ull << 6));
  put_u32(payload + 8, 1);
  put_u32(payload + 12, 4096);
  put_u32(payload + 16, 64 * 1024);
  put_u32(payload + 20, (unsigned int)(RING_SLOTS * sizeof(Slot)));
  return write_frame(shared, FRAME_CAPS, 0, 2, ts_us, payload, 24);
}

static int write_ack(Shared *shared, unsigned long long ts_us, unsigned short status) {
  unsigned char payload[2];
  put_u16(payload, status);
  return write_frame(shared, FRAME_ACK, 0, 3, ts_us, payload, 2);
}

static int write_stream_info(Shared *shared, const StreamInfo *stream, unsigned long long ts_us) {
  unsigned char payload[64];
  const size_t name_len = strlen(stream->name);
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
  return write_frame(shared, FRAME_STREAM_INFO, stream->id, 0, ts_us, payload,
                     (int)(21 + name_len));
}

/* Sampler side: never blocks on I/O. Drops the oldest sample when full and
 * records where the gap began. */
static void push_sample(Shared *shared, int stream_index, unsigned long long ts_us,
                        unsigned int value) {
  StreamInfo *stream = &shared->streams[stream_index];
  lock(shared);
  ++stream->sample_seq;

  if (shared->count == RING_SLOTS) {
    /* The victim belongs to whichever stream owns the oldest slot, not to the
     * stream being pushed: attributing it to the pusher would report the gap
     * against the wrong sequence. */
    const Slot *oldest = &shared->ring[shared->head];
    StreamInfo *victim =
        &shared->streams[oldest->stream < STREAM_COUNT ? oldest->stream : 1];
    if (victim->dropped == 0) {
      victim->drop_first_seq = oldest->seq;
    }
    ++victim->dropped;
    shared->head = (shared->head + 1) % RING_SLOTS;
    --shared->count;
  }
  const int index = (shared->head + shared->count) % RING_SLOTS;
  Slot *slot = &shared->ring[index];
  slot->stream = (unsigned short)stream->id;
  slot->ts_us = ts_us;
  slot->seq = stream->sample_seq;
  slot->provenance = stream->provenance;
  slot->value = value;
  ++shared->count;
  unlock(shared);
}

static int flush_batch(Shared *shared, int stream_index, const Slot *batch, int count,
                       unsigned long long now) {
  StreamInfo *stream = &shared->streams[stream_index];
  if (count > 0) {
    unsigned char *payload = g_frame + 64;
    put_u16(payload, (unsigned int)count);
    put_u16(payload + 2, 4);
    int at = 4;
    unsigned long long last_ts = 0;
    for (int i = 0; i < count; ++i) {
      put_u64(payload + at, batch[i].ts_us);
      put_u32(payload + at + 8, batch[i].seq);
      payload[at + 12] = 0;
      payload[at + 13] = batch[i].provenance;
      put_u32(payload + at + 14, batch[i].value);
      at += 18;
      last_ts = batch[i].ts_us;
    }
    ++stream->frame_seq;
    if (write_frame(shared, FRAME_TELEMETRY, stream->id, stream->frame_seq,
                    last_ts != 0 ? last_ts : now, payload, at) != 0) {
      return -1;
    }
  }

  unsigned int dropped = 0;
  unsigned int first_missing = 0;
  lock(shared);
  dropped = stream->dropped;
  first_missing = stream->drop_first_seq;
  shared->total_dropped += dropped;
  stream->dropped = 0;
  unlock(shared);

  if (dropped > 0) {
    unsigned char report[11];
    put_u16(report, stream->id);
    put_u32(report + 2, first_missing);
    put_u32(report + 6, dropped);
    report[10] = 1;
    ++stream->frame_seq;
    if (write_frame(shared, FRAME_DROP_REPORT, stream->id, stream->frame_seq, now, report, 11) !=
        0) {
      return -1;
    }
  }
  return 0;
}

static int writer_thread(SceSize argc, void *arg) {
  (void)argc;
  (void)arg;
  /* sceKernelStartThread hands the entry a pointer to the copied argument
   * block, not the argument itself; the shared state is a single global, so
   * do not dereference it through that pointer. */
  Shared *shared = &g_shared;
  Slot taken[RING_SLOTS];
  Slot batches[STREAM_COUNT][MAX_BATCH];
  int batch_counts[STREAM_COUNT] = {0, 0, 0};
  unsigned long long last_flush[STREAM_COUNT] = {0, 0, 0};

  for (;;) {
    int drained = 0;
    lock(shared);
    const int stop = shared->stop;
    while (shared->count > 0) {
      taken[drained] = shared->ring[shared->head];
      shared->head = (shared->head + 1) % RING_SLOTS;
      --shared->count;
      ++drained;
    }
    unlock(shared);

    for (int i = 0; i < drained; ++i) {
      const int stream_index = taken[i].stream < STREAM_COUNT ? taken[i].stream : 0;
      /* A single drain can take the whole ring (256) while the batch buffer
       * holds 64; flush before appending or the array is overrun. */
      if (batch_counts[stream_index] >= MAX_BATCH) {
        flush_batch(shared, stream_index, batches[stream_index], batch_counts[stream_index],
                    taken[i].ts_us);
        batch_counts[stream_index] = 0;
      }
      batches[stream_index][batch_counts[stream_index]++] = taken[i];
    }

    /* Flush when the batch is full or when a second has passed, so a slow
     * rate still delivers within a bounded delay instead of waiting for a
     * batch that would take minutes to fill. */
    const unsigned long long now = (unsigned long long)sceKernelGetSystemTimeWide();
    for (int s = 0; s < STREAM_COUNT; ++s) {
      if (batch_counts[s] == 0) {
        continue;
      }
      const int full = batch_counts[s] >= shared->config.batch_samples || batch_counts[s] >= MAX_BATCH;
      const int due = last_flush[s] == 0 || now - last_flush[s] >= 1000000ull;
      if (full || due || stop) {
        flush_batch(shared, s, batches[s], batch_counts[s], now);
        batch_counts[s] = 0;
        last_flush[s] = now;
      }
    }

    if (stop && drained == 0) {
      break;
    }
    if (drained == 0) {
      sceKernelDelayThread(WRITER_SLEEP_MS * 1000);
    }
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
      } else if (strcmp(line, "hello_nonce") == 0) {
        config->hello_nonce = (unsigned int)strtoul(value, NULL, 0);
      } else if (strcmp(line, "command") == 0 && strcmp(value, "stop") == 0) {
        config->stop = 1;
      }
    }
    line = strtok(NULL, "\n");
  }
  return 0;
}

int main(void) {
  Shared *shared = &g_shared;
  memset(shared, 0, sizeof(*shared));
  shared->config.rate_hz = 60;
  shared->config.duration_ms = 20000;
  shared->config.batch_samples = 60;
  shared->config.write_delay_us = 0;

  char raw[256];
  char previous[256] = "";
  if (read_control(&shared->config, raw, sizeof(raw)) != 0) {
    printf("TELEMETRY fail reason=no_control\n");
    return 1;
  }
  snprintf(previous, sizeof(previous), "%s", raw);
  if (shared->config.batch_samples <= 0 || shared->config.batch_samples > MAX_BATCH) {
    shared->config.batch_samples = MAX_BATCH;
  }
  if (shared->config.rate_hz <= 0 || shared->config.rate_hz > 1000) {
    printf("TELEMETRY fail reason=bad_rate\n");
    return 1;
  }

  shared->streams[1].id = 1;
  shared->streams[1].metric_id = 0x1000;
  shared->streams[1].provenance = 2;
  shared->streams[1].name = "spike.counter";
  shared->streams[2].id = 2;
  shared->streams[2].metric_id = 0x0101;
  shared->streams[2].provenance = 1;
  shared->streams[2].name = "mem.main_free";

  shared->write_lock = sceKernelCreateSema("tel-write", 0, 1, 1, NULL);
  shared->lock = sceKernelCreateSema("tel-lock", 0, 1, 1, NULL);
  if (shared->lock < 0 || shared->write_lock < 0) {
    printf("TELEMETRY fail reason=sema %08X\n", (unsigned int)shared->lock);
    return 1;
  }

  sceIoMkdir(OUT_DIR, 0777);
  /* One directory per session: the frame counter restarts at 1 on every run,
   * so shared names would collide with the host's record of consumed files. */
  snprintf(g_out_dir, sizeof(g_out_dir), OUT_DIR "/s%08x", shared->config.hello_nonce);
  sceIoMkdir(g_out_dir, 0777);

  const long long start = sceKernelGetSystemTimeWide();
  if (write_hello_ack(shared, (unsigned long long)start) != 0 ||
      write_caps(shared, (unsigned long long)start) != 0 ||
      write_ack(shared, (unsigned long long)start, 0) != 0) {
    printf("TELEMETRY fail reason=write_identity\n");
    return 1;
  }
  write_stream_info(shared, &shared->streams[1], (unsigned long long)start);
  write_stream_info(shared, &shared->streams[2], (unsigned long long)start);

  SceUID writer = sceKernelCreateThread("tel-writer", writer_thread, 0x18, 0x8000, 0, NULL);
  if (writer < 0) {
    printf("TELEMETRY fail reason=thread %08X\n", (unsigned int)writer);
    return 1;
  }
  sceKernelStartThread(writer, 0, NULL);

  const long long duration_us = (long long)shared->config.duration_ms * 1000;
  long long last_poll = start;
  unsigned int tick = 0;

  for (;;) {
    const long long now = sceKernelGetSystemTimeWide();
    if (now - start >= duration_us) {
      break;
    }

    if (now - last_poll >= CONTROL_POLL_MS * 1000) {
      last_poll = now;
      char polled[256];
      if (read_control(&shared->config, polled, sizeof(polled)) == 0) {
        if (strcmp(polled, previous) != 0) {
          snprintf(previous, sizeof(previous), "%s", polled);
          write_ack(shared, (unsigned long long)now, 0);
        }
      }
      if (shared->config.stop) {
        break;
      }
    }

    push_sample(shared, 1, (unsigned long long)now, tick);
    if (tick % (unsigned int)shared->config.rate_hz == 0) {
      push_sample(shared, 2, (unsigned long long)now, (unsigned int)sceKernelTotalFreeMemSize());
    }
    ++tick;
    shared->ticks = tick;

    const long long interval_us = 1000000 / shared->config.rate_hz;
    const long long next = start + (long long)tick * interval_us;
    const long long wait = next - sceKernelGetSystemTimeWide();
    if (wait > 0) {
      sceKernelDelayThread((SceUInt)wait);
    }
  }

  lock(shared);
  shared->stop = 1;
  unlock(shared);
  sceKernelWaitThreadEnd(writer, NULL);
  sceKernelDeleteThread(writer);

  /* Written to a file, not printed: at this point the agent may be sharing the
   * partition with a workload, and stdio needs heap it may no longer have. */
  char result[160];
  snprintf(result, sizeof(result), "RESULT ok ticks=%u frames=%u dropped=%u write_us=%llu\n",
           tick, shared->frame_files, shared->total_dropped, shared->write_us);
  SceUID result_fd = sceIoOpen("host0:/telemetry/result.txt",
                               PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (result_fd >= 0) {
    sceIoWrite(result_fd, result, (SceSize)strlen(result));
    sceIoClose(result_fd);
  }
  return 0;
}
