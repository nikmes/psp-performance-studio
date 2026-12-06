/* SAS one-voice probe: load the AV modules, initialise a 64-byte-aligned
 * SceSasCore, play one looping 440 Hz PCM voice through a reserved audio
 * channel, and measure the CPU time of __sceSasCore per grain.
 *
 * Writes host0:/sas/result.txt; no claim is made from a missing line.
 */

#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspaudio.h>
#include <pspsascore.h>
#include <psputility.h>
#include <psputility_avmodules.h>
#include <psputility_modules.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("SasProbe", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#ifndef GRAIN
#define GRAIN 256
#endif
#ifndef VOICES
#define VOICES 32
#endif
#define RATE 44100
#define PCM_SAMPLES 4410
#define GRAINS 350

static SceSasCore g_core __attribute__((aligned(64)));
static short g_pcm[PCM_SAMPLES] __attribute__((aligned(64)));
static short g_out[GRAIN * 4] __attribute__((aligned(64)));
static char g_text[2048];

static void write_text(const char *path, const char *text) {
  SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
  if (fd >= 0) {
    sceIoWrite(fd, text, (SceSize)strlen(text));
    sceIoClose(fd);
  }
}

int main(void) {
  sceIoMkdir("host0:/sas", 0777);

  int rc_codec = sceUtilityLoadAvModule(PSP_AV_MODULE_AVCODEC);
  int rc_sas = sceUtilityLoadAvModule(PSP_AV_MODULE_SASCORE);
  int rc_init = __sceSasInit(&g_core, GRAIN, VOICES, PSP_SAS_OUTPUTMODE_STEREO, RATE);
  int channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, GRAIN, PSP_AUDIO_FORMAT_STEREO);

  for (int i = 0; i < PCM_SAMPLES; ++i) {
    const float phase = 2.0f * 3.14159265f * 440.0f * (float)i / (float)RATE;
    g_pcm[i] = (short)(sinf(phase) * 12000.0f);
  }

  sceKernelDcacheWritebackRange(g_pcm, sizeof(g_pcm));
  sceKernelDcacheWritebackRange(&g_core, sizeof(g_core));
  int rc_voice = __sceSasSetVoicePCM(&g_core, 0, g_pcm, PCM_SAMPLES, 0);
  int rc_adsr_mode = __sceSasSetADSRmode(&g_core, 0, PSP_SAS_ADSR_EVERYTHING,
                                         PSP_SAS_ADSR_CURVE_MODE_LINEAR_INCREASE,
                                         PSP_SAS_ADSR_CURVE_MODE_LINEAR_DECREASE,
                                         PSP_SAS_ADSR_CURVE_MODE_LINEAR_DECREASE,
                                         PSP_SAS_ADSR_CURVE_MODE_LINEAR_DECREASE);
  int rc_adsr = __sceSasSetADSR(&g_core, 0, PSP_SAS_ADSR_EVERYTHING,
                                PSP_SAS_ENVELOPE_FREQ_MAX, PSP_SAS_ENVELOPE_FREQ_MAX,
                                PSP_SAS_ENVELOPE_FREQ_MAX, PSP_SAS_ENVELOPE_FREQ_MAX);
  int rc_sl = __sceSasSetSL(&g_core, 0, PSP_SAS_ENVELOPE_HEIGHT_MAX);
  int rc_vol = __sceSasSetVolume(&g_core, 0, PSP_SAS_VOLUME_MAX, PSP_SAS_VOLUME_MAX, 0, 0);
  int rc_pitch = __sceSasSetPitch(&g_core, 0, PSP_SAS_PITCH_BASE);
  int rc_on = __sceSasSetKeyOn(&g_core, 0);

  long long cpu_us = 0;
  int max_abs = 0;
  int first_nz = -1;
  int first_val = 0;
  int sample50[8] = {0};
  int dump[32] = {0};
  const long long start = sceKernelGetSystemTimeWide();
  for (int i = 0; i < GRAINS; ++i) {
    const long long t0 = sceKernelGetSystemTimeWide();
    __sceSasCore(&g_core, g_out);
    sceKernelDcacheInvalidateRange(g_out, sizeof(g_out));
    cpu_us += sceKernelGetSystemTimeWide() - t0;
    for (int k = 0; k < GRAIN * 4; ++k) {
      int v = g_out[k] < 0 ? -g_out[k] : g_out[k];
      if (v > 0 && first_nz < 0) { first_nz = k; first_val = g_out[k]; }
      if (v > max_abs) max_abs = v;
    }
    if (i == 50) {
      for (int k = 0; k < 8; ++k) sample50[k] = g_out[k];
    }
    if (i == 100) {
      for (int k = 0; k < 8; ++k) {
        dump[k] = g_out[k];
        dump[8 + k] = g_out[GRAIN + k];
        dump[16 + k] = g_out[GRAIN * 2 + k];
        dump[24 + k] = g_out[GRAIN * 3 + k];
      }
    }
    if (channel >= 0) {
      sceAudioOutputBlocking(channel, PSP_AUDIO_VOLUME_MAX, g_out);
    }
  }
  const long long wall_us = sceKernelGetSystemTimeWide() - start;

  __sceSasSetKeyOff(&g_core, 0);
  if (channel >= 0) sceAudioChRelease(channel);
  sceUtilityUnloadAvModule(PSP_AV_MODULE_SASCORE);
  sceUtilityUnloadAvModule(PSP_AV_MODULE_AVCODEC);

  snprintf(g_text, sizeof(g_text),
           "rc_codec=0x%08X\nrc_sas=0x%08X\nrc_init=0x%08X\nchannel=%d\n"
           "rc_voice=0x%08X\nrc_adsr_mode=0x%08X\nrc_adsr=0x%08X\nrc_sl=0x%08X\n"
           "rc_vol=0x%08X\nrc_pitch=0x%08X\nrc_on=0x%08X\n"
           "grains=%d grain=%d cpu_us=%lld wall_us=%lld cpu_per_grain_us=%.3f\n"
           "out0=%d,%d,%d,%d,%d,%d,%d,%d\nmax_abs=%d\n"
           "out50=%d,%d,%d,%d,%d,%d,%d,%d\n"
           "dump0=%d,%d,%d,%d,%d,%d,%d,%d\n"
           "dump1=%d,%d,%d,%d,%d,%d,%d,%d\n"
           "dump2=%d,%d,%d,%d,%d,%d,%d,%d\n"
           "dump3=%d,%d,%d,%d,%d,%d,%d,%d\n",
           (unsigned)rc_codec, (unsigned)rc_sas, (unsigned)rc_init, channel,
           (unsigned)rc_voice, (unsigned)rc_adsr_mode, (unsigned)rc_adsr, (unsigned)rc_sl,
           (unsigned)rc_vol, (unsigned)rc_pitch, (unsigned)rc_on,
           GRAINS, GRAIN, cpu_us, wall_us, (double)cpu_us / (double)GRAINS,
           g_out[0], g_out[1], g_out[2], g_out[3], g_out[4], g_out[5], g_out[6], g_out[7],
           max_abs, first_nz, first_val, sample50[0], sample50[1], sample50[2], sample50[3], sample50[4],
           sample50[5], sample50[6], sample50[7],
           dump[0],dump[1],dump[2],dump[3],dump[4],dump[5],dump[6],dump[7],
           dump[8],dump[9],dump[10],dump[11],dump[12],dump[13],dump[14],dump[15],
           dump[16],dump[17],dump[18],dump[19],dump[20],dump[21],dump[22],dump[23],
           dump[24],dump[25],dump[26],dump[27],dump[28],dump[29],dump[30],dump[31]);
  write_text("host0:/sas/result.txt", g_text);
  sceKernelSleepThread();
  return 0;
}
