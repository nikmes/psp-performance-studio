#pragma once

/* Measurement-only GE list capture for the raylib adapter.
 * Wraps sceGuStart/sceGuFinish at link time; keeps the largest list submitted
 * during each frame, because the PSPGE1 container joins one list per index. */
void pspstudio_gecap_begin(const char *path);
void pspstudio_gecap_frame(int index);
void pspstudio_gecap_end(void);
