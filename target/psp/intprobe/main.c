/*
 * intprobe - where can a kernel module actually read a running user PC?
 *
 * Three sources, selected by source= in host0:/intprobe/request.txt:
 *
 *   systimer  sceSTimerAlloc + sceSTimerSetHandler, cycle units unknown
 *   vblank    sceKernelRegisterSubIntrHandler(PSP_VBLANK_INT, 0, ...), 60 Hz
 *   preempt   a high-priority kernel thread wakes every N us and reads the
 *             target thread's saved context via sceKernelReferThreadDebugStatus
 *
 * The first two were expected to run in the exception path; on ARK-5 they do
 * not. Their handler observes SR with IE=1 and EXL=0 and an EPC that never
 * changes, which is thread context. The preempt source uses that conclusion
 * instead of fighting it: when a higher-priority thread wakes, the kernel has
 * already saved the user thread's registers, EPC included.
 *
 * The handler and the sampler both feed one 8-byte PSPSAMP1 record. The file is
 * identical to the sampler's, so capture --samples and trace-analyzer hotpaths
 * need no changes.
 */

#include <pspkernel.h>
#include <pspintrman.h>
#include <pspiofilemgr.h>
#include <pspmodulemgr.h>
#include <pspsystimer.h>
#include <pspthreadman.h>
#include <pspthreadman_kernel.h>

PSP_MODULE_INFO("IntProbe", 0x1000, 1, 0);

#define OUT_DIR "host0:/intprobe"
#define REQUEST OUT_DIR "/request.txt"
#define OUTPUT OUT_DIR "/samples.bin"
#define DIAG OUT_DIR "/diag.txt"
#define DONE OUT_DIR "/done.txt"
#define SPIN_UID "host0:/spin/uid.txt"

#define RING 4096
#define DIAG_SLOTS 8
#define SAMPLE_CAP 400000
#define USER_LIMIT 0x88000000u

typedef struct {
  unsigned int epc;
  unsigned char mode;
  unsigned char flags;
  unsigned short reserved;
} Sample;

static Sample g_ring[RING];
static unsigned int g_diag_epc[DIAG_SLOTS];
static unsigned int g_diag_sr[DIAG_SLOTS];
static unsigned int g_diag_count_v[DIAG_SLOTS];
static volatile unsigned int g_diag_count;

static volatile unsigned int g_head;
static volatile unsigned int g_tail;
static volatile unsigned int g_dropped;
static volatile unsigned int g_samples;
static volatile unsigned int g_user_samples;
static volatile unsigned int g_kernel_samples;
static volatile int g_running;

static int g_timer = -1;
static int g_alloc = 0;
static int g_vblank = 0;
static int g_preempt = 0;
static int g_stackdump = 0;
static int g_reg_status = 0;
static int g_enable_status = 0;
static unsigned int g_cycle;
static unsigned int g_interval_us;
static int g_duration_ms;
static SceUID g_target;
static SceUID g_thread;

/* Shared by the interrupt handler and the preemption sampler. Called from
 * interrupt context in the first two sources, so RAM only. */
static void record(unsigned int epc, unsigned int sr, unsigned int count) {
  if (g_diag_count < DIAG_SLOTS) {
    g_diag_epc[g_diag_count] = epc;
    g_diag_sr[g_diag_count] = sr;
    g_diag_count_v[g_diag_count] = count;
    ++g_diag_count;
  }

  const unsigned int next = (g_head + 1) % RING;
  const unsigned char mode = epc < USER_LIMIT ? 1 : 2;
  if (g_samples >= SAMPLE_CAP) {
    return;
  }
  if (next == g_tail) {
    ++g_dropped;
    return;
  }
  g_ring[g_head].epc = epc;
  g_ring[g_head].mode = mode;
  g_ring[g_head].flags = 0;
  g_ring[g_head].reserved = 0;
  g_head = next;
  ++g_samples;
  if (mode == 1) {
    ++g_user_samples;
  } else {
    ++g_kernel_samples;
  }
}

static int probe_handler(void) {
  unsigned int epc;
  unsigned int sr;
  unsigned int count;
  asm volatile("mfc0 %0, $14" : "=r"(epc));
  asm volatile("mfc0 %0, $12" : "=r"(sr));
  asm volatile("mfc0 %0, $9" : "=r"(count));
  if (g_running) {
    record(epc, sr, count);
  }
  return -1;
}

/* Reads the target's saved context. A higher-priority thread waking forces a
 * context switch, and the kernel keeps the outgoing thread's registers in the
 * structure this returns. */
static int sample_target(unsigned int *epc, unsigned int *sr) {
  SceKernelThreadKInfo info;
  info.size = sizeof(info);
  if (sceKernelReferThreadDebugStatus(g_target, &info) < 0) {
    return 0;
  }
  if (info.thContext == 0) {
    return 0;
  }
  *epc = info.thContext->EPC;
  *sr = info.thContext->SR;
  return *epc != 0;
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

static unsigned int read_uint_file(const char *path, int *ok) {
  *ok = 0;
  SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return 0;
  }
  char text[32];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return 0;
  }
  text[len] = '\0';
  *ok = 1;
  return parse_number(text);
}

/* Line-oriented on purpose: a substring search for "rat" also matches
 * "duration", which made an early run sample at the wrong rate. */
static void read_request(void) {
  g_cycle = 1000;
  g_interval_us = 1000;
  g_duration_ms = 3000;

  SceUID fd = sceIoOpen(REQUEST, PSP_O_RDONLY, 0);
  if (fd < 0) {
    return;
  }
  char text[192];
  const int len = sceIoRead(fd, text, sizeof(text) - 1);
  sceIoClose(fd);
  if (len <= 0) {
    return;
  }
  text[len] = '\0';

  char *line = text;
  while (*line != '\0') {
    char *eol = line;
    while (*eol != '\0' && *eol != '\n' && *eol != '\r') ++eol;
    char saved = *eol;
    *eol = '\0';

    if (starts_with(line, "cycle=")) {
      g_cycle = parse_number(line + 6);
    } else if (starts_with(line, "source=")) {
      g_vblank = starts_with(line + 7, "vblank") ? 1 : 0;
      g_preempt = starts_with(line + 7, "preempt") ? 1 : 0;
      g_stackdump = starts_with(line + 7, "stack") ? 1 : 0;
    } else if (starts_with(line, "interval_us=")) {
      g_interval_us = parse_number(line + 12);
    } else if (starts_with(line, "target_uid=")) {
      g_target = (SceUID)parse_number(line + 11);
    } else if (starts_with(line, "duration_ms=")) {
      g_duration_ms = (int)parse_number(line + 12);
    }

    *eol = saved;
    line = eol;
    while (*line == '\n' || *line == '\r') ++line;
  }
}

static char g_buf[512];
static int g_len;

static void buf_reset(void) { g_len = 0; }
static void buf_ch(char c) {
  if (g_len < (int)sizeof(g_buf) - 1) g_buf[g_len++] = c;
}
static void buf_str(const char *s) {
  while (*s != '\0') buf_ch(*s++);
}
static void buf_dec(unsigned int v) {
  char t[12];
  int n = 0;
  if (v == 0) {
    buf_ch('0');
    return;
  }
  while (v > 0) {
    t[n++] = (char)('0' + v % 10);
    v /= 10;
  }
  while (n > 0) buf_ch(t[--n]);
}
static void buf_hex(unsigned int v) {
  static const char digits[] = "0123456789abcdef";
  buf_str("0x");
  for (int i = 7; i >= 0; --i) buf_ch(digits[(v >> (i * 4)) & 0xF]);
}
static void buf_flush(SceUID fd) {
  sceIoWrite(fd, g_buf, (SceSize)g_len);
  g_len = 0;
}

static void write_module_table(SceUID fd, int *out_count) {
  SceUID ids[64];
  int id_count = 0;
  const int status = sceKernelGetModuleIdList(ids, (int)(sizeof(ids) / sizeof(ids[0])), &id_count);
  int module_count = status < 0 ? 0 : id_count;
  if (module_count > 64) module_count = 64;

  for (int i = 0; i < module_count; ++i) {
    SceKernelModuleInfo info;
    info.size = sizeof(info);
    char name[28];
    unsigned int base = 0;
    unsigned int size = 0;
    if (sceKernelQueryModuleInfo(ids[i], &info) >= 0) {
      put_text(name, info.name, 28);
      base = info.text_addr;
      size = info.text_size;
    } else {
      put_text(name, "?", 28);
    }
    unsigned char entry[36];
    for (int k = 0; k < 28; ++k) entry[k] = (unsigned char)name[k];
    put_u32(entry + 28, base);
    put_u32(entry + 32, size);
    sceIoWrite(fd, entry, sizeof(entry));
  }
  *out_count = module_count;
}

static void drain(SceUID fd) {
  while (g_tail != g_head) {
    const Sample *sample = &g_ring[g_tail];
    unsigned char rec[8];
    put_u32(rec, sample->epc);
    rec[4] = sample->mode;
    rec[5] = sample->flags;
    rec[6] = 0;
    rec[7] = 0;
    sceIoWrite(fd, rec, sizeof(rec));
    g_tail = (g_tail + 1) % RING;
  }
}

static int probe_thread(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  sceIoMkdir(OUT_DIR, 0777);
  SceUID fd = sceIoOpen(OUTPUT, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return 1;
  }

  unsigned char header[32];
  for (int i = 0; i < 8; ++i) header[i] = (unsigned char)"PSPSAMP1"[i];
  put_u32(header + 8, 0);
  put_u32(header + 12, (unsigned int)sceKernelGetSystemTimeLow());
  put_u32(header + 16, 0);
  put_u32(header + 20, 0);
  put_u32(header + 24, 0);
  put_u32(header + 28, 0);
  sceIoWrite(fd, header, sizeof(header));

  int module_count = 0;
  write_module_table(fd, &module_count);

  const long long start = sceKernelGetSystemTimeWide();
  const unsigned int duration_us = (unsigned int)g_duration_ms * 1000u;

  if (g_stackdump) {
    /* Does the kernel keep the outgoing thread's registers on its kernel
     * stack? Snapshot the whole stack a few times and let the host look for
     * user-code addresses in it. */
    SceUID out = sceIoOpen(OUT_DIR "/stack.bin", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
    if (out >= 0) {
      unsigned char tag[8];
      put_u32(tag, 0x53544143u);
      put_u32(tag + 4, 16);
      sceIoWrite(out, tag, sizeof(tag));

      for (int i = 0; i < 16; ++i) {
        sceKernelDelayThread(g_interval_us);
        SceKernelThreadKInfo info;
        info.size = sizeof(info);
        if (sceKernelReferThreadDebugStatus(g_target, &info) < 0) {
          continue;
        }
        const unsigned int base = (unsigned int)info.kstack;
        unsigned int size = (unsigned int)info.kstackSize;
        if (size > 0x1000) size = 0x1000;
        unsigned char head[8];
        put_u32(head, base);
        put_u32(head + 4, size);
        sceIoWrite(out, head, sizeof(head));
        if (base >= 0x88000000u && size >= 64) {
          sceIoWrite(out, (const void *)base, (SceSize)size);
        }
      }
      sceIoClose(out);
    }
    g_running = 0;
  } else if (g_preempt) {
    while (g_running && (unsigned int)(sceKernelGetSystemTimeWide() - start) < duration_us) {
      if (g_interval_us > 0) {
        sceKernelDelayThread(g_interval_us);
      }
      unsigned int epc = 0;
      unsigned int sr = 0;
      if (sample_target(&epc, &sr)) {
        record(epc, sr, 0);
      }
    }
  } else {
    while (sceKernelGetSystemTimeWide() - start < (long long)duration_us) {
      drain(fd);
      sceKernelDelayThread(10 * 1000);
    }
  }
  g_running = 0;

  if (g_timer >= 0) {
    sceSTimerStopCount(g_timer);
  }

  PspIntrHandlerOptionParam intr_info;
  intr_info.size = (int)sizeof(intr_info);
  const int have_intr_info = g_vblank && QueryIntrHandlerInfo(PSP_VBLANK_INT, 0, &intr_info) >= 0;

  if (g_vblank) {
    sceKernelDisableSubIntr(PSP_VBLANK_INT, 0);
    sceKernelReleaseSubIntrHandler(PSP_VBLANK_INT, 0);
  }
  drain(fd);

  const unsigned int elapsed_us = (unsigned int)(sceKernelGetSystemTimeWide() - start);
  const unsigned int elapsed_ms = elapsed_us / 1000u;
  unsigned int measured_hz = 0;
  if (elapsed_ms > 0) {
    measured_hz = (g_samples * 1000u) / elapsed_ms;
  }

  sceIoLseek(fd, 8, PSP_SEEK_SET);
  unsigned char rate_fix[4];
  put_u32(rate_fix, measured_hz);
  sceIoWrite(fd, rate_fix, sizeof(rate_fix));

  sceIoLseek(fd, 20, PSP_SEEK_SET);
  unsigned char counts[8];
  put_u32(counts, g_samples);
  put_u32(counts + 4, g_dropped);
  sceIoWrite(fd, counts, sizeof(counts));
  sceIoClose(fd);

  SceUID diag = sceIoOpen(DIAG, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (diag >= 0) {
    buf_reset();
    buf_str("source=");
    buf_str(g_preempt ? "preempt" : (g_vblank ? "vblank" : "systimer"));
    buf_ch('\n');
    buf_str("timer_id="); buf_dec((unsigned int)g_timer); buf_ch('\n');
    buf_str("alloc_status="); buf_dec((unsigned int)g_alloc); buf_ch('\n');
    buf_str("reg_status="); buf_dec((unsigned int)g_reg_status); buf_ch('\n');
    buf_str("enable_status="); buf_dec((unsigned int)g_enable_status); buf_ch('\n');
    if (have_intr_info) {
      buf_str("intr_calls="); buf_dec(intr_info.calls); buf_ch('\n');
      buf_str("intr_sub_count="); buf_dec((unsigned int)intr_info.sub_count); buf_ch('\n');
    }
    buf_str("cycle="); buf_dec(g_cycle); buf_ch('\n');
    buf_str("interval_us="); buf_dec(g_interval_us); buf_ch('\n');
    buf_str("target_uid="); buf_dec((unsigned int)g_target); buf_ch('\n');
    buf_str("rate_measured_hz="); buf_dec(measured_hz); buf_ch('\n');
    buf_str("samples="); buf_dec(g_samples); buf_ch('\n');
    buf_str("user_samples="); buf_dec(g_user_samples); buf_ch('\n');
    buf_str("kernel_samples="); buf_dec(g_kernel_samples); buf_ch('\n');
    buf_str("dropped="); buf_dec(g_dropped); buf_ch('\n');
    buf_str("module_count="); buf_dec((unsigned int)module_count); buf_ch('\n');
    buf_str("elapsed_ms="); buf_dec(elapsed_ms); buf_ch('\n');
    buf_str("diag_count="); buf_dec(g_diag_count); buf_ch('\n');
    buf_flush(diag);

    for (unsigned int i = 0; i < g_diag_count && i < DIAG_SLOTS; ++i) {
      buf_reset();
      buf_str("d"); buf_dec(i);
      buf_str(" epc="); buf_hex(g_diag_epc[i]);
      buf_str(" sr="); buf_hex(g_diag_sr[i]);
      buf_str(" count="); buf_hex(g_diag_count_v[i]);
      buf_str(" mode="); buf_dec(g_diag_epc[i] < USER_LIMIT ? 1 : 2);
      buf_ch('\n');
      buf_flush(diag);
    }
    sceIoClose(diag);
  }

  if (g_timer >= 0) {
    sceSTimerFree(g_timer);
    g_timer = -1;
  }

  SceUID done = sceIoOpen(DONE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (done >= 0) {
    sceIoClose(done);
  }
  return 0;
}

int module_start(SceSize args, void *argp) {
  (void)args;
  (void)argp;

  sceIoMkdir(OUT_DIR, 0777);
  read_request();

  if (g_preempt && g_target == 0) {
    int ok = 0;
    g_target = (SceUID)read_uint_file(SPIN_UID, &ok);
    if (!ok) {
      g_target = 0;
    }
  }

  const int priority = g_preempt ? 0x10 : 0x20;
  g_thread = sceKernelCreateThread("intprobe-drain", probe_thread, priority, 0x4000, 0, 0);
  if (g_thread < 0) {
    return 1;
  }

  if (g_preempt) {
    g_running = 1;
    sceKernelStartThread(g_thread, 0, 0);
    return 0;
  }

  sceKernelStartThread(g_thread, 0, 0);

  if (g_vblank) {
    g_reg_status = sceKernelRegisterSubIntrHandler(PSP_VBLANK_INT, 0, (void *)probe_handler, 0);
    if (g_reg_status >= 0) {
      g_enable_status = sceKernelEnableSubIntr(PSP_VBLANK_INT, 0);
      g_running = 1;
    }
    return 0;
  }

  if (g_cycle == 0) {
    return 0;
  }

  g_timer = sceSTimerAlloc();
  if (g_timer < 0) {
    g_alloc = g_timer;
    return 0;
  }
  g_alloc = 0;

  sceSTimerResetCount(g_timer);
  sceSTimerSetHandler(g_timer, (int)g_cycle, probe_handler, 0);
  g_running = 1;
  sceSTimerStartCount(g_timer);
  return 0;
}

int module_stop(SceSize args, void *argp) {
  (void)args;
  (void)argp;
  g_running = 0;
  if (g_timer >= 0) {
    sceSTimerStopCount(g_timer);
  }
  if (g_vblank) {
    sceKernelDisableSubIntr(PSP_VBLANK_INT, 0);
    sceKernelReleaseSubIntrHandler(PSP_VBLANK_INT, 0);
  }
  return 0;
}
