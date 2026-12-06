/* Minimal Vita agent: prove build, VPK install, launch, and the session files
 * the host reads back over FTP (see session.cpp). */

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>

#include <stdio.h>

/* Implemented in session.cpp (C++), which writes the handshake answer. */
int pspstudio_write_session(void);

int main(void) {
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir("ux0:data/pspstudio", 0777);

    const char message[] = "hello from psp-performance-studio agent\n";
    SceUID fd = sceIoOpen("ux0:data/pspstudio/hello.txt",
                          SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, message, sizeof(message) - 1);
        sceIoClose(fd);
    }

    /* A failed handshake leaves session-error.txt with a named code. */
    pspstudio_write_session();

    sceKernelExitProcess(0);
    return 0;
}
