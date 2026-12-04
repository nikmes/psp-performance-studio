/*
 * mecheck - what the Media Engine actually allows from PSPSDK.
 *
 * There is no sceMe* entry point: PSPSDK exposes only codec wrappers. This
 * module records two facts and asserts nothing more:
 *
 *   api_audit      = no_sceMe_entry      (what the headers offer)
 *   sceMpegInit    = <return code>       (does the codec subsystem start)
 *   custom_me      = not_supported       (no supported way to run our code)
 *
 * sceMpegInit's result is the answer, whatever it is. Running custom code on
 * the ME is not attempted: there is no supported entry point, and an
 * undocumented boot path is out of scope and unsafe.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspmpeg.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("MeCheck", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUT_DIR "host0:/me"

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

int main(void) {
  sceIoMkdir(OUT_DIR, 0777);

  const int init_code = sceMpegInit();
  if (init_code >= 0) {
    sceMpegFinish();
  }

  char text[320];
  snprintf(text, sizeof(text),
           "module=mecheck\n"
           "api_audit=no_sceMe_entry\n"
           "sceMpegInit=%d\n"
           "sceMpegFinish=%s\n"
           "custom_me=not_supported\n"
           "note=codec wrappers only; no supported path for custom ME code\n"
           "done=1\n",
           init_code, init_code >= 0 ? "called" : "skipped");
  write_text(OUT_DIR "/me.txt", text);
  return 0;
}
