# SDK instrumentation

> **Status:** Adopted · **Version 1** · **Header:** `target/psp/sdk/include/pspstudio/instr.h`

A Studio-owned addendum for PSP applications: link-time GU counters and a
work/swap frame split. It builds on PSPSDK headers and is never installed into
the SDK. Upstreaming it to `pspdev/pspsdk` is a separate change and has not
happened.

## What it provides

| Mechanism | Where it lives | Activation |
|---|---|---|
| Counters for `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuTexImage` | `libpspstudio_instr.a` | `INSTRUMENT=1` adds the archive and `-Wl,--wrap` flags |
| Work/swap frame split | `static inline` in the header | always available; no archive |

The frame split is inline because plain builds need the same timing code; a
counter-only archive keeps the plain link free of instrumentation.

## API

```c
typedef struct pspstudio_instr_counts {
  unsigned int draws, vertices, teximages, multidraws;
} pspstudio_instr_counts;

void pspstudio_instr_take(pspstudio_instr_counts *out);    /* deltas, then clear */
void pspstudio_instr_totals(pspstudio_instr_counts *out);  /* cumulative */

typedef struct pspstudio_instr_frame {
  unsigned int begin_us, mark_us, work_us, swap_us;
} pspstudio_instr_frame;

/* inline: begin -> mark_swap is work, mark_swap -> end is swap */
```

Times are the low 32 bits of `sceKernelGetSystemTimeLow()`, matching the probes.
Guards in consumer code use `#if PSPSTUDIO_INSTRUMENT`, not `#ifdef`, because
the header defines the macro to 0 when instrumentation is off.

## Build

```bash
PSPDEV=/home/psp/pspdev PATH=/home/psp/pspdev/bin:$PATH make -C target/psp/sdk
PSPDEV=/home/psp/toolchains/pspdev-street \
  PATH=/home/psp/toolchains/pspdev-street/bin:$PATH make -C target/psp/sdk
```

Consumers include `pspstudio_instr.mk` after their own `CFLAGS`/`LIBS` and
before `$(PSPSDK)/lib/build.mak`. The include adds `-I…/include` always, and
with `INSTRUMENT=1` also `-DPSPSTUDIO_INSTRUMENT=1`, the archive (placed before
`-lpspgu` so `__real_sceGu*` resolves) and the three wrap flags. A missing
archive stops the build with a message instead of linking quietly.

## Measured cost

Lane B (Street, 2026-12-06), three runs per arm:

| Workload | Plain p50 | Instrumented p50 | Delta |
|---|---|---|---|
| gu-scene, 10 draws/iteration | 34 µs | 39 µs | +14.7 % |
| B01, 1 draw/frame | 464 µs | 466 µs | +0.43 % |
| B10, 100 draws/frame | 109 µs | 117–118 µs | +7.3–8.3 % |

B10 is the expensive shape: the cost scales with draw calls. Instrumented builds
are validation binaries; timing baselines use `INSTRUMENT=0`. Full data:
[`../measurements/2026-12-06-sdk-instrumentation.md`](../measurements/2026-12-06-sdk-instrumentation.md).

## Limits

- `--wrap` sees direct calls through the linker; calls hidden behind function
  pointers or fully inlined paths are not counted.
- Counters are 32-bit; a run longer than the wrap period would wrap, which does
  not happen in these workloads.
- The package is in-process and opt-in; there is no automatic discovery, no
  Windows support and no SDK modification.
