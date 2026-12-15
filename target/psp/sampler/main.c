/*
 * sampler - PC sampling as a kernel module.
 *
 * The alarm handler captures EPC from COP0 and pushes an 8-byte record into a
 * ring. It does no I/O: writing to host0: from interrupt context is not safe.
 * A kernel thread drains the ring to host0:/sampler/samples.bin and patches the
 * counts at the end.
 *
 * File layout, little-endian:
 *   header  32 bytes: "PSPSAMP1", rate_hz, start_ts, module_count,
 *                     sample_count, dropped, reserved
 *   modules 36 bytes each: name[28], base, size
 *   samples  8 bytes each: epc, mode (1 user, 2 kernel), flags, reserved
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psptypes.h>
#include <psploadcore.h>
#include <pspmodulemgr.h>
#include <pspthreadman.h>

PSP_MODULE_INFO("Sampler", 0x1000, 1, 1);

#define OUT_DIR "host0:/sampler"
#define REQUEST OUT_DIR "/request.txt"
#define OUTPUT OUT_DIR "/samples.bin"
#define RING 4096

typedef struct {
  unsigned int epc;
  unsigned char mode;
  unsigned char flags;
  unsigned short reserved;
} Sample;

static Sample g_ring[RING];
static volatile unsigned int g_head;
static volatile unsigned int g_tail;
static volatile unsigned int g_dropped;
static volatile unsigned int g_samples;
static volatile int g_running;
static unsigned int g_interval_us;
static int g_duration_ms;
static SceUID g_thread;

static unsigned int alarm_handler(void *common) {
  (void)common;
  unsigned int epc;
  asm volatile("mfc0 %0, $14" : "=r"(epc));

  const unsigned int next = (g_head + 1) % RING;
  if (next == g_tail) {
    ++g_dropped;
  } else {
    g_ring[g_head].epc = epc;
    /* Status.KSU shows the handler's own kernel mode, not the interrupted one,
     * so the address range decides: user code lives below 0x88000000, kernel
     * modules at 0x88000000 and above. */
    g_ring[g_head].mode = epc < 0x88000000u ? 1 : 2;
    g_ring[g_head].flags = 0;
    g_ring[g_head].reserved = 0;
    g_head = next;
    ++g_samples;
  }

  if (g_running) {
    sceKernelSetAlarm(g_interval_us, alarm_handler, 0);
  }
  return 0;
}

static void put_u32(unsigned char *out, unsigned int value) {
  for (int i = 0; i < 4; ++i) {
    out[i] = (unsigned char)((value >> (8 * i)) & 0xFF);
  }
}

static void put_text(char *out, const char *text, int width) {
  int i = 0;
  for (; text[i] != '\0' && i < width - 1; ++i) {
    out[i] = text[i];
  }
  for (; i < width; ++i) {
    out[i] = '\0';
  }
}

static int starts_with(const char *text, const char *prefix) {
  while (*prefix != '\0') {
    if (*text++ != *prefix++) return 0;
  }
  return 1;
}

static unsigned int parse_number(const char *text) {
  unsigned int value = 0;
  while (*text >= '0' && *text <= '9') {
    value = value * 10 + (unsigned int)(*text - '0');
    ++text;
  }
  return value;
}

/* The app reports its own text base/size; kernel-mode QueryModuleInfo is
 * documented as broken on old firmware and can refuse user modules. */
static int read_app_report(char *name, int name_size, unsigned int *base, unsigned int *size) {
  SceUID fd = sceIoOpen(OUT_DIR "/app.txt", PSP_O_RDONLY, 0);
  if (fd < 0) {
    return 0;
  }
  char text[192];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return 0;
  }
  text[len] = '\0';
  int have_name = 0;
  int have_base = 0;
  char *line = text;
  while (*line != '\0') {
    char *eol = line;
    while (*eol != '\0' && *eol != '\n' && *eol != '\r') ++eol;
    const char saved = *eol;
    *eol = '\0';
    if (starts_with(line, "name=")) {
      put_text(name, line + 5, name_size);
      have_name = 1;
    } else if (starts_with(line, "base=")) {
      *base = parse_number(line + 5);
      have_base = 1;
    } else if (starts_with(line, "size=")) {
      *size = parse_number(line + 5);
    }
    *eol = saved;
    line = eol;
    while (*line == '\n' || *line == '\r') ++line;
  }
  return have_name && have_base && *base != 0;
}

/* Line-oriented: a substring search for "rat" also matches "du[rat]ion", which
 * made the first run sample at 5 kHz because it read the duration as the rate. */
static int read_request(unsigned int *rate_hz, int *duration_ms) {
  *rate_hz = 1000;
  *duration_ms = 5000;

  SceUID fd = sceIoOpen(REQUEST, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return -1;
  }
  char text[128];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return -1;
  }
  text[len] = '\0';

  char *line = text;
  while (*line != '\0') {
    char *eol = line;
    while (*eol != '\0' && *eol != '\n' && *eol != '\r') ++eol;
    char saved = *eol;
    *eol = '\0';

    if (starts_with(line, "rate_hz=")) {
      *rate_hz = parse_number(line + 8);
    } else if (starts_with(line, "duration_ms=")) {
      *duration_ms = (int)parse_number(line + 12);
    }

    *eol = saved;
    line = eol;
    while (*line == '\n' || *line == '\r') ++line;
  }
  return 0;
}

static int sampler_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  sceIoMkdir(OUT_DIR, 0777);
  SceUID fd = sceIoOpen(OUTPUT, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return 1;
  }

  /* Module table, so attribution never depends on a shell command. The
   * ForKernel list can see user modules; the user list is the fallback.
   * QueryModuleInfo is documented as broken in kernel mode on old firmware,
   * so an unresolved app is covered by the app's own report. */
  SceUID ids[64];
  char names[64][28];
  unsigned int bases[64];
  unsigned int sizes[64];
  u32 id_count = 0;
  int status = sceKernelGetModuleIdListForKernel(ids, (u32)(sizeof(ids) / sizeof(ids[0])),
                                                 &id_count, 0);
  if (status < 0) {
    int fallback = 0;
    status = sceKernelGetModuleIdList(ids, (int)(sizeof(ids) / sizeof(ids[0])), &fallback);
    id_count = (u32)fallback;
  }
  int module_count = status < 0 ? 0 : (int)id_count;
  if (module_count > 64) {
    module_count = 64;
  }
  for (int i = 0; i < module_count; ++i) {
    SceKernelModuleInfo info;
    info.size = sizeof(info);
    if (sceKernelQueryModuleInfo(ids[i], &info) < 0) {
      put_text(names[i], "?", 28);
      bases[i] = 0;
      sizes[i] = 0;
      continue;
    }
    put_text(names[i], info.name, 28);
    bases[i] = info.text_addr;
    sizes[i] = info.text_size;
  }
  {
    char app_name[28];
    unsigned int app_base = 0;
    unsigned int app_size = 0;
    if (read_app_report(app_name, (int)sizeof(app_name), &app_base, &app_size)) {
      int known = 0;
      for (int i = 0; i < module_count; ++i) {
        if (bases[i] == app_base) {
          known = 1;
          break;
        }
      }
      if (!known && module_count < 64) {
        put_text(names[module_count], app_name, 28);
        bases[module_count] = app_base;
        sizes[module_count] = app_size;
        ++module_count;
      }
    }
  }

  unsigned char header[32];
  for (int i = 0; i < 8; ++i) header[i] = (unsigned char)"PSPSAMP1"[i];
  put_u32(header + 8, 1000000 / g_interval_us);
  put_u32(header + 12, (unsigned int)sceKernelGetSystemTimeLow());
  put_u32(header + 16, (unsigned int)module_count);
  put_u32(header + 20, 0);
  put_u32(header + 24, 0);
  put_u32(header + 28, 0);
  sceIoWrite(fd, header, sizeof(header));

  for (int i = 0; i < module_count; ++i) {
    unsigned char entry[36];
    for (int k = 0; k < 28; ++k) entry[k] = (unsigned char)names[i][k];
    put_u32(entry + 28, bases[i]);
    put_u32(entry + 32, sizes[i]);
    sceIoWrite(fd, entry, sizeof(entry));
  }

  const long long start = sceKernelGetSystemTimeWide();
  const long long duration_us = (long long)g_duration_ms * 1000;
  unsigned char batch[8 * 256];
  unsigned int written = 0;
  int ended = 0;
  while (!ended) {
    int n = 0;
    while ((g_tail != g_head) && (n < 256)) {
      const Sample *sample = &g_ring[g_tail];
      unsigned char *record = batch + n * 8;
      put_u32(record, sample->epc);
      record[4] = sample->mode;
      record[5] = sample->flags;
      record[6] = 0;
      record[7] = 0;
      g_tail = (g_tail + 1) % RING;
      ++n;
    }
    if (n > 0) {
      sceIoWrite(fd, batch, (SceSize)(n * 8));
      written += (unsigned int)n;
    }
    if (sceKernelGetSystemTimeWide() - start >= duration_us) {
      ended = 1;
    } else if (n == 0) {
      sceKernelDelayThread(10 * 1000);
    }
  }

  g_running = 0;
  sceKernelSetAlarm(0, 0, 0);
  /* Let an in-flight alarm handler finish before the final drain so the record
   * count always equals the bytes written. */
  sceKernelDelayThread(2 * 1000);
  while (g_tail != g_head) {
    int n = 0;
    while ((g_tail != g_head) && (n < 256)) {
      const Sample *sample = &g_ring[g_tail];
      unsigned char *record = batch + n * 8;
      put_u32(record, sample->epc);
      record[4] = sample->mode;
      record[5] = sample->flags;
      record[6] = 0;
      record[7] = 0;
      g_tail = (g_tail + 1) % RING;
      ++n;
    }
    if (n > 0) {
      sceIoWrite(fd, batch, (SceSize)(n * 8));
      written += (unsigned int)n;
    }
  }

  sceIoLseek(fd, 20, PSP_SEEK_SET);
  unsigned char counts[8];
  put_u32(counts, written);
  put_u32(counts + 4, g_dropped);
  sceIoWrite(fd, counts, sizeof(counts));
  sceIoClose(fd);

  SceUID done = sceIoOpen(OUT_DIR "/done.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (done >= 0) {
    sceIoClose(done);
  }
  return 0;
}

int module_start(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  unsigned int rate_hz = 1000;
  read_request(&rate_hz, &g_duration_ms);
  {
    char echo[64];
    int at = 0;
    const char *label = "rate_hz=";
    while (*label) echo[at++] = *label++;
    unsigned int v = rate_hz;
    char digits[12];
    int d = 0;
    if (v == 0) digits[d++] = '0';
    while (v > 0) { digits[d++] = (char)('0' + v % 10); v /= 10; }
    while (d > 0) echo[at++] = digits[--d];
    echo[at++] = '\n';
    SceUID fd = sceIoOpen(OUT_DIR "/request-echo.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
    if (fd >= 0) { sceIoWrite(fd, echo, (SceSize)at); sceIoClose(fd); }
  }
  g_interval_us = rate_hz > 0 ? 1000000 / rate_hz : 0;

  g_thread = sceKernelCreateThread("sampler-drain", sampler_thread, 0x20, 0x4000, 0, 0);
  if (g_thread < 0) {
    return 1;
  }
  sceKernelStartThread(g_thread, 0, 0);

  if (g_interval_us > 0) {
    g_running = 1;
    sceKernelSetAlarm(g_interval_us, alarm_handler, 0);
  }
  return 0;
}

int module_stop(SceSize args, void *argp) {
  (void)args;
  (void)argp;
  g_running = 0;
  sceKernelSetAlarm(0, 0, 0);
  return 0;
}
