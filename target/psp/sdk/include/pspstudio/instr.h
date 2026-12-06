#ifndef PSPSTUDIO_INSTR_H
#define PSPSTUDIO_INSTR_H

/*
 * PSP Performance Studio - SDK instrumentation addendum.
 *
 * Two mechanisms with hardware evidence, packaged once:
 *   - link-time counters for GU draw calls, behind -Wl,--wrap;
 *   - a work/swap frame split using the same 32-bit microsecond clock the
 *     probes already use.
 *
 * The frame split is inline and needs no archive, so plain and instrumented
 * builds use the same timing code. The counters live in libpspstudio_instr.a
 * and are linked only with INSTRUMENT=1. The installed PSPSDK is not modified.
 */

#include <pspkernel.h>

#ifndef PSPSTUDIO_INSTRUMENT
#define PSPSTUDIO_INSTRUMENT 0
#endif

typedef struct pspstudio_instr_counts {
  unsigned int draws;
  unsigned int vertices;
  unsigned int teximages;
  unsigned int multidraws;
} pspstudio_instr_counts;

/* Frame deltas since the previous call, then clear them. */
void pspstudio_instr_take(pspstudio_instr_counts *out);

/* Cumulative counters since program start; does not clear. */
void pspstudio_instr_totals(pspstudio_instr_counts *out);

/* begin -> mark_swap is work, mark_swap -> end is swap. Times are the low
 * 32 bits of the microsecond clock, matching the existing probes. */
typedef struct pspstudio_instr_frame {
  unsigned int begin_us;
  unsigned int mark_us;
  unsigned int work_us;
  unsigned int swap_us;
} pspstudio_instr_frame;

static inline void pspstudio_instr_frame_begin(pspstudio_instr_frame *frame) {
  if (frame == 0) {
    return;
  }
  frame->begin_us = (unsigned int)sceKernelGetSystemTimeLow();
  frame->mark_us = 0;
  frame->work_us = 0;
  frame->swap_us = 0;
}

static inline void pspstudio_instr_frame_mark_swap(pspstudio_instr_frame *frame) {
  if (frame == 0) {
    return;
  }
  frame->mark_us = (unsigned int)sceKernelGetSystemTimeLow();
  frame->work_us = frame->mark_us - frame->begin_us;
}

static inline void pspstudio_instr_frame_end(pspstudio_instr_frame *frame) {
  if (frame == 0) {
    return;
  }
  frame->swap_us = (unsigned int)sceKernelGetSystemTimeLow() - frame->mark_us;
}

#endif
