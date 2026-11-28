# Target Runtime

> **Status:** Draft · **Last updated:** 2026-11-24

This spec describes the PSP-side agent that collects, timestamps and buffers measurements. It is not implemented.

## 1. Goals

- **Small.** Never take a meaningful share of the application's memory.
- **Predictable.** Known CPU overhead, no unbounded allocation, no blocking of the application on USB.
- **Survivable.** Preserve the final seconds across link loss and application faults.
- **Honest.** Report drops, truncation and unsupported metrics.
- **Safe.** Validate host commands and never expose arbitrary memory access outside an explicit debug mode.

## 2. Runtime shape

The proposed shape:

- a small loader/PRX started through PSPLink Next;
- a control path for handshake, configuration and credits;
- one sampler thread and one USB writer thread, plus a watchdog;
- a preallocated telemetry ring buffer;
- a crash path small enough to run in a degraded system.

User-mode first. A kernel PRX is added only for capabilities that cannot be obtained otherwise: exception interception, scheduling/thread information and certain memory-pool views. Baseline telemetry, counters and recording work without kernel privileges. Kernel-assisted features are opt-in. See [ADR-0008](../decisions/0008-target-agent-privilege.md). A case study reports user-mode audio capture working on modern CFW, so do not assume a kernel module is required without testing the user-mode path.

## 3. Firmware and compatibility

PSPLink historically requires custom firmware or a HEN environment. The supported matrix must be measured, not assumed.

| Device | Firmware/CFW | Status |
|---|---|---|
| PSP-1000 | To be determined | Unknown |
| PSP-2000 | To be determined | Unknown |
| PSP-3000 | To be determined | Unknown |
| PSP Go | Out of scope unless required | Not planned |

Record the **motherboard revision** alongside the model where it can be determined. PSDevWiki documents the TA-079 through TA-097 family; revisions can change memory configuration and firmware behaviour. See [`../references.md`](../references.md).

Compatibility constraints to record:

- motherboard revision;
- minimum CFW/HEN version;
- kernel module loading policy;
- whether clock control is permitted;
- whether the application can be launched by PSPLink or must be started manually;
- whether the extra 32 MB on PSP-2000/3000 is available to the agent.

Unsupported combinations must fail with a clear message, not a partial session that looks healthy.

## 4. Memory budget (provisional)

| Item | Proposed budget |
|---|---|
| Agent code and read-only data | < 256 KiB |
| Control and protocol buffers | < 64 KiB |
| Telemetry ring buffer | 512 KiB default; 128–256 KiB low-memory profile; 1 MiB maximum on 32 MB devices; up to 2 MiB on 64 MB devices if validated |
| Crash snapshot area | Included in the ring; no separate large allocation |
| Stack per thread | Small and fixed |

Rules:

- Allocate everything at initialization.
- No `malloc` on the sampling path.
- If the configured buffer cannot be allocated, fall back to a smaller size and report the degradation.
- The agent must expose its actual footprint so the UI can show it.
- Low-memory profile: the validated PSP-1000 has ~764 KiB free and a 512 KiB maximum block after PSPLink; use 128–256 KiB and report the actual pool. See [`../hardware.md`](../hardware.md).

## 5. Threads and priorities

| Thread | Responsibility | Notes |
|---|---|---|
| Control | Protocol, configuration, heartbeats | Must stay responsive. |
| Sampler | Read timers/counters, produce samples | Fixed cadence; no blocking calls. |
| USB writer | Drain the ring, apply credits | Never blocks the sampler. |
| Watchdog | Detect stalls, link loss, overflow | Reports, does not silently reset. |

The application's own threads must not be preempted by the agent more than the measured overhead budget allows. Sampler priority and cadence are tuned in Phase 2.

## 6. Collection

Collection methods are defined in [`measurement-methods.md`](measurement-methods.md). Runtime responsibilities:

- register streams with metric ID, method ID, unit and nominal rate;
- timestamp with the device monotonic clock;
- attach provenance, quality and sequence numbers;
- count drops and emit explicit drop reports;
- keep a small set of always-on health metrics even when detailed capture is off.

The instrumentation core is shared with PSPProfiler; loaders and transports may differ, but there is no second agent. See [ADR-0014](../decisions/0014-shared-target-instrumentation.md).

Runtime requirements:

- enable VFPU use with `THREAD_ATTR_VFPU`; without it the first VFPU instruction raises “Coprocessor unusable”;
- write back the data cache (`sceKernelDcacheWritebackRange`) before USB DMA for every buffer handed to the link;
- record module load addresses and library/NID-to-stub mappings for symbolization;
- treat a reported profiler block at `0xBC400000` as unverified until its semantics and privilege are known.

Optional modes:

- **Telemetry only** — lowest overhead, always available.
- **Flight Recorder** — full configured streams into the ring.
- **Instrumented** — SDK/application hooks; opt-in, high overhead, clearly marked.
- **Bulk capture** — triggered GE lists or file transfer; credit-gated.

## 7. Crash handling

The crash path exists to preserve evidence, not to recover the application.

Sequence:

1. Exception handler or fault path freezes the minimum state needed to describe the fault.
2. The agent attempts a time-bounded flush of the ring over USB.
3. If the link is unavailable or the flush times out, it writes a compact dump to the Memory Stick.
4. The trace is marked **partial** or **truncated** with the number of records recovered.
5. The host promotes and tags the trace; it is never silently deleted.

Constraints:

- The crash path must not allocate.
- It must not depend on the USB writer thread being healthy.
- It must have a hard timeout so a fault does not hang the device.
- It must be tested with a deliberate fault in Phase 1.

If the device hard-powers off before any flush, only host-side data survives. The UI must say so rather than implying the final instant was captured.

## 8. Link loss and reconnect

- The ring continues to fill during a link outage, bounded by its capacity.
- On overflow, the oldest telemetry is dropped and counted; control state is preserved.
- The host reconnects with `HELLO`/`RESET`; the device starts a new protocol session but the same recording.
- Sequence numbers and drop reports let the host represent the gap honestly.
- The agent never blocks the application while waiting for a reconnect.

## 9. Safety and security

- Validate every host command and length.
- Reject writes outside declared buffers.
- Arbitrary memory read/write is a separate, explicit debug capability, off by default, with a visible warning.
- The agent must not weaken the application's own error handling or hide faults.
- Kernel-assisted features are opt-in and documented as such.
- No network, authentication or credential handling exists in the design.

## 10. Lifecycle

```text
load → initialize buffers → register streams → handshake
     → configure → start → stream → stop → finalize → unload
```

- Unload must finalize or preserve any partial recording.
- A second load without a clean unload must be detected and reported.
- The agent version and capabilities are part of every session.

## 11. Open questions

- User-mode only, or a kernel PRX for exception and scheduling data?
- What is the minimum viable CFW/HEN baseline across PSP-1000/2000/3000?
- Can the agent launch or attach to an already running application?
- Is the extra 32 MB on PSP-2000/3000 usable by the agent, and under what conditions?
- How much ring buffer is worth the memory on a 32 MB device?
- Does the Memory Stick fallback fit the crash-path constraints, or is USB the only realistic path?
- How does this agent relate to PSPProfiler's on-device component; should they be one implementation?
