/* GE list capture for the raylib adapter: link-time wraps around the driver's
 * sceGuStart/sceGuFinish. The largest list submitted in a frame is kept and
 * written as one PSPGE1 entry tagged with that frame index.
 *
 * The copy happens immediately after the real sceGuFinish returns; the driver
 * double-buffers its lists and does not reuse the buffer until the next start.
 */

#include "geCap.h"

#include <pspgu.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

#define MAX_WORDS 16384

static int g_fd = -1;
static int g_frame = -1;
static int g_list_open;
static const void *g_list_ptr;

static unsigned int g_capture[MAX_WORDS];
static unsigned int g_capture_words;

static unsigned int g_pending[MAX_WORDS];
static unsigned int g_pending_words;
static int g_have_pending;
static unsigned int g_pending_index;

static unsigned int g_entries;

int __real_sceGuStart(int ctype, void *list);
int __real_sceGuFinish(void);

int __wrap_sceGuStart(int ctype, void *list) {
  g_list_ptr = list;
  g_list_open = 1;
  return __real_sceGuStart(ctype, list);
}

int __wrap_sceGuFinish(void) {
  const int bytes = __real_sceGuFinish();
  if (g_list_open && g_frame >= 0 && bytes > 0 && g_list_ptr != 0) {
    unsigned int words = (unsigned int)bytes / 4u;
    if (words > MAX_WORDS) {
      words = MAX_WORDS;
    }
    if ((int)words > 0) {
      memcpy(g_capture, g_list_ptr, (size_t)words * 4u);
      if (words > g_capture_words) {
        memcpy(g_pending, g_capture, (size_t)words * 4u);
        g_pending_words = words;
        g_pending_index = (unsigned int)g_frame;
        g_have_pending = 1;
        g_capture_words = words;
      }
    }
  }
  g_list_open = 0;
  return bytes;
}

static void write_u32(unsigned int value, unsigned char *out) {
  out[0] = (unsigned char)(value & 0xFF);
  out[1] = (unsigned char)((value >> 8) & 0xFF);
  out[2] = (unsigned char)((value >> 16) & 0xFF);
  out[3] = (unsigned char)((value >> 24) & 0xFF);
}

static void flush_pending(void) {
  if (!g_have_pending || g_fd < 0) {
    g_have_pending = 0;
    return;
  }
  unsigned char meta[12];
  write_u32(g_pending_index, meta);
  write_u32(0, meta + 4); /* elapsed_us is not used by the timeline join */
  write_u32(g_pending_words * 4u, meta + 8);
  sceIoWrite(g_fd, meta, sizeof(meta));
  sceIoWrite(g_fd, g_pending, (SceSize)(g_pending_words * 4u));
  ++g_entries;
  g_have_pending = 0;
}

void pspstudio_gecap_begin(const char *path) {
  g_fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  g_frame = -1;
  g_entries = 0;
  g_have_pending = 0;
  if (g_fd < 0) {
    return;
  }
  const char magic[8] = {'P', 'S', 'P', 'G', 'E', '1', '\0', '\0'};
  unsigned char header[12];
  memcpy(header, magic, 8);
  write_u32(0, header + 8);
  sceIoWrite(g_fd, header, sizeof(header));
}

void pspstudio_gecap_frame(int index) {
  flush_pending();
  g_frame = index;
  g_capture_words = 0;
}

void pspstudio_gecap_end(void) {
  flush_pending();
  if (g_fd < 0) {
    return;
  }
  unsigned char count[4];
  write_u32(g_entries, count);
  sceIoLseek(g_fd, 8, PSP_SEEK_SET);
  sceIoWrite(g_fd, count, sizeof(count));
  sceIoClose(g_fd);
  g_fd = -1;
}
