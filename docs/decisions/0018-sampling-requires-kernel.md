# ADR-0018: CPU sampling requires a kernel module; the profiler block is dead

> **Status:** Accepted · **Date:** 2026-11-29 · **Amends:** [ADR-0008](0008-target-agent-privilege.md), [ADR-0010](0010-cpu-profiling-method.md)

## Context

ADR-0010 chose PC sampling as the default CPU profiling method and treated the
reported profiler block at `0xBC400000` as optional. ADR-0008 permits a kernel
module only for capabilities that cannot be obtained otherwise, on evidence.

Sprint 6 gathered the evidence:

- a user-mode read of `0xBC400000` faults (`Address load/inst fetch`,
  `BadVAddr 0xBC400000`);
- at kernel privilege the same block reads zero in all sixteen words, twice,
  200 ms apart — readable but dead;
- a kernel module loads and runs on the ARK-5 console — a 2 122-byte
  marker-only build, then a 2 994-byte build that performed the reads — so the
  privilege is available.

## Decision

**PC sampling is implemented by a kernel module.** The profiler block is
abandoned as a source: it reads zero and no metric may depend on it.

- The sampler is a separate kernel PRX loaded beside the application, not code
  inside the application. Instrumentation stays in the application (S6-03).
- Kernel privilege is used for: the sampling timer, EPC capture and the
  exception handler that pairs with it. Nothing else in the agent moves to
  kernel.
- The sampler is **opt-in**. A user-mode-only session remains possible and is
  what every other metric uses.
- Instrumentation remains the labelled high-cost alternative; it is used where
  a call count matters more than timing.

## Why not the alternatives

| Alternative | Why rejected |
|---|---|
| User-mode sampler | Cannot install the handler that captures EPC; the block that might have substituted is dead |
| Depend on the profiler block | Measured zero; a metric built on it would report nothing as if it were data |
| Instrumentation only | Accurate for call counts but blind to time; Phase 2's hotpath rankings need samples |
| Sampling inside the application | Distorts what it measures and cannot survive the application's own fault |

## Consequences

- `target/` gains a kernel module with a real build path (`USE_KERNEL_LIBS`,
  `module_start`) — the small proof already exists as `kernelprobe`.
- The security surface grows: a kernel module can do anything. It is small,
  opt-in, loaded only when profiling, and its source stays in this repository.
- Skid and timer resolution must be documented when measured; "sampling" is not
  a synonym for "accurate".
- A device whose CFW refuses kernel modules loses sampling but keeps
  instrumentation; that is a stated limitation, not a failure.

## Evidence

- [`measurements/2026-11-29-profiler-block.md`](../measurements/2026-11-29-profiler-block.md)
- `target/psp/profprobe/` — the faulting user read.
- `target/psp/kernelprobe/` — the kernel load and the sixteen zero words.

## Links

- [ADR-0008 target agent privilege](0008-target-agent-privilege.md)
- [ADR-0010 CPU profiling method](0010-cpu-profiling-method.md)
- [Sprint 6](../sprints/sprint-06-profiler-block.md)
