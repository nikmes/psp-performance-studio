# Open Questions

> **Status:** Living · **Last updated:** 2026-11-28

All questions are **closed** by the adopted decision recorded below. A closed question can be reopened only by a new question linked to a superseding ADR.

## Closed questions

| ID | Question | Decision adopted | Status | Closed by |
|---|---|---|---|---|
| Q-01 | Are arbitrary retail binaries in scope? | No. V1 supports homebrew built with PSPSDK and the instrumented runtime; retail binaries are out of scope. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-02 | Is a kernel PRX required for the target agent? | No. User-mode first; optional kernel PRX only for exception interception, scheduling/thread data and certain memory pools. | **Closed** | [ADR-0008](decisions/0008-target-agent-privilege.md) |
| Q-03 | What is the supported PSP model, motherboard and CFW/HEN matrix? | One validated model/CFW baseline in v1; exact model recorded in Sprint 0; expand only with hardware evidence. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-04 | Is the core an in-process library, a service, or both? | In-process library in v1; no IPC service; service boundary reserved for later crash isolation/multi-front-end. | **Closed** | [ADR-0009](decisions/0009-core-deployment-model.md) |
| Q-05 | Sampling or instrumentation for CPU hotpaths? | PC sampling by default; instrumentation opt-in; measure overhead in Phase 2. | **Closed** | [ADR-0010](decisions/0010-cpu-profiling-method.md) |
| Q-06 | Custom trace format or an existing trace ecosystem? | Custom binary PSPTRACE container; Perfetto/Chrome JSON/CSV are export adapters. | **Closed** | [ADR-0011](decisions/0011-trace-format.md) |
| Q-07 | What is the minimum host OS baseline? | Windows 10+ x64 in v1; Linux and macOS front ends are Phase 7. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-08 | Is Remote Screen in v1? | No. It is Phase 7 under the USB QoS policy. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-09 | Should the protocol support transport-level retransmission? | No generic retransmission. Control uses the PSPLink reliable channel; telemetry and bulk are drop-and-report. | **Closed** | [ADR-0012](decisions/0012-transport-reliability.md) |
| Q-10 | What are the default telemetry rate and ring-buffer size? | Scalar telemetry 60 Hz; events up to 1 kHz; UI 30 Hz; device ring 512 KiB default (128 KiB–1 MiB on 32 MB; up to 2 MiB on 64 MB). Validate in Sprint 1. | **Closed** | [ADR-0013](decisions/0013-telemetry-and-retention-budgets.md) |
| Q-11 | Should Studio and PSPProfiler share one target agent? | Yes. One shared instrumentation core; loaders/transport adapters may differ; no duplicate agent. | **Closed** | [ADR-0014](decisions/0014-shared-target-instrumentation.md) |
| Q-12 | Is the 64 MB PSP-2000/3000 configuration supported? | Yes, where firmware exposes it. Record the actual usable pool per session; 32 MB remains the baseline. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-13 | What is the licensing and distribution model? | No binary distribution until a license is chosen; maintain a dependency license inventory; license gate before Phase 6 or first release. | **Closed** | [ADR-0016](decisions/0016-distribution-and-licensing-gate.md) |
| Q-14 | Does a plugin API belong in v1? | No. A stable ABI is a prerequisite; target Phase 7. | **Closed** | [ADR-0007](decisions/0007-v1-scope-and-support-baseline.md) |
| Q-15 | What are the default retention and disk-pressure policies? | 7 days or 20 GiB, whichever first; crash and threshold traces pinned until explicit deletion; no silent deletion of evidence. | **Closed** | [ADR-0013](decisions/0013-telemetry-and-retention-budgets.md) |
| Q-16 | What does `0xBC400000` expose, and at what privilege? | Probe in Phase 0/2. If usable, use it for CPU/stall counters; otherwise sampling. No metric depends on it. | **Closed** | [ADR-0010](decisions/0010-cpu-profiling-method.md) |
| Q-17 | Which VFPU workload is the canonical microbenchmark? | 4×4 matrix multiply, scalar vs VFPU, transpose cost separate; add a vector workload later. | **Closed** | [ADR-0015](decisions/0015-vfpu-canonical-benchmark.md) |
| Q-18 | What is the Vita transport and privilege model? | A Phase 9 feasibility spike; no v1 commitment. Vita is a second target backend, not a v1 target. | **Closed** | [ADR-0006](decisions/0006-dual-target-and-toolchains.md) |
| Q-19 | Are metric IDs global or namespaced per target? | Namespaced per `device_type`; the same numeric ID does not imply the same metric. | **Closed** | [ADR-0006](decisions/0006-dual-target-and-toolchains.md), [`specs/protocol.md`](specs/protocol.md) |

## Reopening a question

1. Add a new row with a new ID and the reason the decision no longer holds.
2. Link the superseding ADR or the proposed spec change.
3. Do not edit a closed decision to change its meaning; write a new ADR.
4. Update [`memory-map.md`](memory-map.md) if a document is added or moved.
