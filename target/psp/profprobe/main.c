/*
 * profprobe - is the reported profiler block readable at user privilege?
 *
 * ADR-0010 treats 0xBC400000 as optional and unverified. A user-mode read may
 * fault and take the module with it, so a start marker is written before the
 * read: "started but no result" is itself the answer.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("ProfProbe", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUT_DIR "host0:/profprobe"
#define BASE 0xBC400000u
#define WORDS 4

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd < 0) {
    return;
  }
  sceIoWrite(fd, text, (SceSize)strlen(text));
  sceIoClose(fd);
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);
  write_text(OUT_DIR "/started.txt", "reading 0xBC400000\n");

  char line[128];
  snprintf(line, sizeof(line), "base=0x%08X words=%d\n", BASE, WORDS);
  write_text(OUT_DIR "/result.txt", line);

  /* The fault, if any, happens here. Each word is read into a volatile so the
   * compiler cannot fold the accesses or drop them. */
  for (unsigned int i = 0; i < WORDS; ++i) {
    volatile unsigned int *address = (volatile unsigned int *)(BASE + i * 4);
    const unsigned int value = *address;
    snprintf(line, sizeof(line), "word[%u]=0x%08X\n", i, value);
    SceUID fd = sceIoOpen(OUT_DIR "/result.txt", PSP_O_WRONLY | PSP_O_APPEND, 0666);
    if (fd >= 0) {
      sceIoWrite(fd, line, (SceSize)strlen(line));
      sceIoClose(fd);
    }
  }
  write_text(OUT_DIR "/done.txt", "readable\n");
  return 0;
}
