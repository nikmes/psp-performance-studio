# ADR-0019: PC sampling is deferred; instrumentation is the profiling method

> **Status:** Accepted · **Date:** 2026-11-29 · **Amends:** [ADR-0010](0010-cpu-profiling-method.md), [ADR-0018](0018-sampling-requires-kernel.md)

## Context

ADR-0010 chose PC sampling as the default CPU profiling method and ADR-0018
concluded that sampling must be done by a kernel module. Sprint 7 tested every
mechanism the SDK offers. Along the way it found that the validation workload
had never actually executed, which invalidated the first round of evidence; the
workload was fixed and the tests were repeated.

With a workload verified running (`spin-main`, `rounds=8240` in 5 s):

| Mechanism | Result |
|---|---|
| `sceKernelSetAlarm`, 1 kHz | 3 916 / 3 916 samples kernel |
| `sceSTimerAlloc` + `sceSTimerSetHandler` | fires at 15 Hz at `cycle=3 000 000`, EPC frozen in kernel, `SR` shows `IE=1, EXL=0` |
| VBlank sub-interrupt handler | 60 Hz, same frozen kernel EPC, same `SR` |
| Preempt + `sceKernelReferThreadDebugStatus` | `EPC=0x7F800001` sentinel, `kstack=0`; PSPLink `thctx` agrees, "Real EPC 0" |

None of these runs in the exception path, and no API exposes a running
thread's registers. Reading the kernel's own save area would be undocumented
and firmware-specific.

The instrumentation path is already measured: link-time `--wrap` counters on
`sceGuDrawArray` reproduced an exact known answer (2 000 draws / 6 000
vertices) at **+7.6 %** cost.

## Decision

**Instrumentation is the CPU profiling method for Phase 2 and for v1.**

- Link-time `--wrap` counters, and explicit counters where a wrapper cannot
  reach (a static function called from the same translation unit), are the
  supported mechanism.
- PC sampling is **deferred**, not rejected: the probe (`target/psp/intprobe/`)
  stays in the tree as the instrument that would prove a future source works.
  It must first show a handler reading a user PC while a workload runs; none
  has.
- `PSPSAMP1` import and `trace-analyzer hotpaths` stay in the tree. They are
  correct for the format and remain the consumer if sampling lands; they are
  not a Phase 2 dependency and must not be presented as measuring anything
  until real samples exist.
- Samplers must reject `0` and `0x7F800001` before tagging a sample as user:
  the sentinel is below the user/kernel boundary and produced a false "100 %
  user" run.

## Why not the alternatives

| Alternative | Why rejected |
|---|---|
| Keep trying interrupt sources | Three independent sources and the kernel's own debug API agree; more sessions buy the same answer |
| Read the kernel save area directly | Undocumented, firmware-specific, and a wrong offset reads garbage as data |
| Suspend the target and inspect it | Perturbs the measurement and needs a stop-the-world the agent does not have |
| Ship sampling with kernel-only samples | A ranking of kernel loops presented as application hotpaths |
| Drop profiling entirely | Call counts and per-function time are the phase's actual question and instrumentation answers them |

## Consequences

- Sprint 7 is re-scoped to instrumentation; its sampling tasks become a
  recorded negative result rather than pending work.
- The cost of profiling is now a known +7.6 % on a draw-heavy loop, and must be
  measured again for call-heavy user code.
- A future sampling attempt starts from `target/psp/intprobe/` and the
  four-source table above, not from a blank page.
- ADR-0018's privilege argument still holds: a kernel module loads on ARK-5.
  What it cannot do is see user code.

## Evidence

- [`measurements/2026-11-29-interrupt-context.md`](../measurements/2026-11-29-interrupt-context.md)
- [`measurements/2026-11-29-gu-counters.md`](../measurements/2026-11-29-gu-counters.md)
- `/home/psp/evidence/intprobe/2026-11-29/`

## Links

- [ADR-0010 CPU profiling method](0010-cpu-profiling-method.md)
- [ADR-0018 Sampling requires a kernel module](0018-sampling-requires-kernel.md)
- [Sprint 7](../sprints/sprint-07-sampling-hotpaths.md)
