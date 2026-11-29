# 2026-11-29 — Sampling mechanism: alarms are the wrong tool

> **Status:** Measured (negative result) · **Sprint:** 7 · **Phase:** 2
> **Related:** [ADR-0018](../decisions/0018-sampling-requires-kernel.md), [`../sprints/sprint-07-sampling-hotpaths.md`](../sprints/sprint-07-sampling-hotpaths.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, `/home/psp/psp-lanes/street`, `pspdev-street` |
| Sampler | `target/psp/sampler/`, kernel module, `sceKernelSetAlarm` at 1 kHz |
| Workload | `target/psp/spin/`, user module, `hot_loop` symbol at `0x380` |
| Provenance | **Measured** |

## What works

- The alarm fires at the configured rate: **4 898 samples in 5 s at 1 kHz**
  (2 % low, inside the ±5 % target), zero drops.
- The file format carries a 50-entry module table with names, bases and sizes,
  read via `sceKernelGetModuleIdList` + `sceKernelQueryModuleInfo`.
- `capture --samples` imports it into a trace, and `trace-analyzer hotpaths`
  ranks by symbol.

## What does not work

**Every sample is tagged kernel, including during a user-mode spin loop.**

| Run | Samples | User | Kernel |
|---|---|---|---|
| Alone | 4 898 | 0 | 4 898 |
| Beside `spin` | 4 931 | **0** | 4 931 |

Two causes were tried:

1. `Status.KSU` inside the handler — always 0, because the handler itself runs in
   kernel mode. Reading it describes the handler, not the interrupted code.
2. The EPC address range — every EPC was at or above `0x88000000`, i.e. kernel.

The conclusion is structural: **`sceKernelSetAlarm` invokes a kernel callback,
not an interrupt at an arbitrary user PC.** There is no user PC to capture,
whatever the handler reads.

## Why this matters more than it looks

A sampler that reports "100 % kernel" is not a weaker sampler, it is a sampler
whose output cannot answer the phase's question. Ranking it would describe the
kernel's own loops, which is precisely the failure ADR-0018 tried to avoid by
separating kernel from user samples — the split worked and exposed the problem.

## Options for the next attempt

| Option | Cost | Risk |
|---|---|---|
| Register a real interrupt handler (`sceKernelRegisterIntrHandler`) on a timer source | Medium | Choosing the source is the whole problem: hijacking the system timer breaks delays and alarms system-wide |
| Use the VBlank interrupt | Low | 60 Hz, not 1 kHz; fine for frame-bound hotpaths, useless for a 1 ms loop |
| Suspend-and-inspect via thread context APIs | Medium | Requires stopping the target; perturbs what it measures |
| Accept instrumentation-only for Phase 2 | None | Loses the low-overhead mode ADR-0010 chose, but is honest |

None of these is a one-line change, which is why this is recorded as a blocker
rather than patched at the end of a session.

## Raw artifacts

`/home/psp/evidence/sampling/2026-11-29/`: both sample files, the sampler and
spin binaries, and the request files.

## Provenance

**Measured.** The "no user PC" conclusion is **Derived** from 9 829 samples
across two runs, all kernel-tagged, with a user workload provably running.
