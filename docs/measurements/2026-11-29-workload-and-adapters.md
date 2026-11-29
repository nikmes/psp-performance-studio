# 2026-11-29 — Real workload, adapters, forced fault

> **Status:** Measured · **Sprint:** 5 · **Phase:** 1
> **Related:** [`../sprints/sprint-05-replay-and-gate.md`](../sprints/sprint-05-replay-and-gate.md), [`2026-11-29-thirty-minute-capture.md`](2026-11-29-thirty-minute-capture.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, root `/home/psp/psp-lanes/street`, `pspdev-street` |
| Agent | `target/psp/telemetry/`, sha256 `6761b644…` |
| Workload | `ge_probe.prx` from `/home/psp/raylib-psp/psp-tests`, 209 698 bytes |
| Native GU sample | `gu_window.prx`, 173 870 bytes |
| Raylib sample | `basic_shapes.prx`, 1 123 974 bytes; minimal local build 1 117 470 bytes |
| Lane lock | held by `studio-1` for each run, released after |
| Provenance | **Measured**, except where noted as synthetic |

## 1. Real workload beside the agent (M1)

`ge_probe` loaded first, the agent second — the order matters (see findings).
120 s at 60 Hz:

| Metric | Value |
|---|---|
| Agent ticks | 7 201 |
| Samples | 7 322 = 7 201 counter + 121 memory |
| Reconciliation | expected 7 322, present 7 322, unexplained **0** |
| `mem.main_free` with the workload | **308 224 bytes** |
| `mem.main_free` agent alone (30-minute run) | 753 664 bytes |
| Difference | **445 440 bytes**, the workload's footprint |
| Replay hash (twice) | `91814224f2f19b38` |
| Provenance | `spike.counter` synthetic, `mem.main_free` measured |

The memory stream does not move *during* the run because `ge_probe` allocates at
load and holds it; the evidence that the agent sees the application is the
445 KiB difference against the agent-alone baseline, in the same lane and the
same agent build.

## 2. Graphics-lab adapters

| Adapter | Result |
|---|---|
| Native GU (`gu_window`) | **Runs.** Module loaded, screenshot captured: `gu_window.raw`, 391 734 bytes |
| raylib-psp (`basic_shapes`) | **Cannot load**: `0x800200D9` at 1 123 974 bytes |
| raylib-psp, minimal program | Also **cannot load**: 1 117 470 bytes, same error |

The raylib library dominates the link, so this is not a sample-size problem: the
smallest possible raylib program is 3.7× the 298 496-byte largest block. Running
it needs the EBOOT path from the memory stick, which is outside this harness.
No frame time is claimed for either adapter.

## 3. Forced fault

`reset` at 25 s into a 120 s session:

| Metric | Value |
|---|---|
| Counter samples | 1 442 (24.0 s at 60 Hz) |
| Memory samples | 25 |
| Total samples | 1 467 |
| Markers | 2 — session start and capture stop |
| Loss | **≈1 s**, one batch |
| Partial file | no — the capture process survived; only the agent died |

A gap marker needs a later sample to reveal a jump; after a fault there is none,
so the truncation is visible as the session ending 1 s before the fault rather
than as a gap. That is what the recording can honestly say.

## Findings that cost time

- **Load order is not free.** Loading the agent first makes the 210 KiB workload
  fail with `0x800200D9`; the workload must load first, then the agent.
- **Leaked modules poison the console.** A faulted agent stays resident and the
  next load fails with the same error, which looks exactly like a size problem.
  Every harness now resets the session before starting.
- **The agent must not use stdio at exit.** With a workload holding memory, the
  final `printf` faulted inside `sceThreadManager` because the heap it needed
  was gone. The result line is now written to `host0:/telemetry/result.txt`,
  which needs no heap.

## Limits

- Lane B only.
- Raylib not run; the block limit is the reason, demonstrated twice.
- Fault loss is bounded to one batch but not zero; a fault cannot preserve work
  the agent had not yet written.

## Raw artifacts

`/home/psp/evidence/workload/2026-11-29/`: both traces, the screenshot, the
agent binary.

## Provenance

**Measured.** The 445 440-byte difference is **Derived** from two measured runs
in the same lane with the same agent build.
