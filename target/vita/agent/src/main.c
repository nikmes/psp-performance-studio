/* Minimal Vita agent: prove build, VPK install, launch and a write to
 * ux0:data/pspstudio/hello.txt that the host can read back over FTP. */

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <stdio.h>
#include <string.h>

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

    SceKernelSystemSwVersion version;
    version.size = sizeof(version);
    const int version_rc = sceKernelGetSystemSwVersion(&version);
    const int model = sceKernelGetModel();
    char id[256];
    snprintf(id, sizeof(id),
             "model=0x%08X\nversion_rc=0x%08X\nversion=%s\nsdk_version=0x%08X\n",
             (unsigned)model, (unsigned)version_rc,
             version_rc >= 0 ? version.versionString : "unknown",
             (unsigned)version.version);
    SceUID idf = sceIoOpen("ux0:data/pspstudio/identity.txt",
                           SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (idf >= 0) {
        sceIoWrite(idf, id, (SceSize)strlen(id));
        sceIoClose(idf);
    }

    sceKernelExitProcess(0);
    return 0;
}
