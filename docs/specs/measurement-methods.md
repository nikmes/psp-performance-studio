# Measurement Methods

> **Status:** Draft · **Last updated:** 2026-11-24

This spec defines how each metric is obtained, how expensive it is, how trustworthy it is, and what the fallback is when the hardware or firmware does not cooperate. It is the enforcement companion to [ADR-0004](../decisions/0004-measurement-provenance.md).

Nothing here is implemented. Hardware statements marked **verify** are project assumptions, not confirmed facts.

Metrics are **target-specific**. PSP and PS Vita have different CPUs, GPUs, memory and transports; a metric definition and method are only comparable within the same device type. Vita methods are defined in Phase 9 after a feasibility spike. Do not compare a PSP percentage with a Vita percentage.

## 1. Rules

1. No metric exists without a method, a default provenance, an overhead estimate and a fallback.
2. A method change is a metric change: record it in the method registry and the trace.
3. Overhead is measured, not guessed. Phase 0 establishes budgets.
4. When a method is unavailable, report `Unavailable`. Never substitute zero.
5. Synthetic and replayed data are marked at the source.

## 2. Hardware facts and assumptions to verify in Phase 0

The facts below come from the external references in [`../references.md`](../references.md). **Documented** means the source states it; **Verify** means the project must confirm it on target hardware. An unverified fact must not become a measured claim.

| Fact / assumption | Why it matters | Status |
|---|---|---|
| The Tachyon SoC contains the main Allegrex CPU, the Media Engine group and the GE. | Orientation and address-map work | Documented |
| Allegrex is a MIPS32 4K-derived core running from 33 MHz to 333 MHz, with a 7-stage pipeline and 32 KB L1 (16 KB instruction + 16 KB data). | Frame-time context and cache metrics | Documented; confirm clock control per firmware |
| The L1 I-cache is reported as 16 KiB, 2-way set-associative, 64-byte lines (128 sets, 16 instructions per line). | Code footprint affects hotpath performance | Reported by case study; verify |
| The main CPU has 16 KB of scratchpad SRAM. | Fast-memory accounting | Documented |
| The VFPU has 128 32-bit registers, eight primitive 4×4 matrices, about 16-cycle `vmmul` throughput and about 22-cycle latency; theoretical peak about 3.2 GFLOP/s. | VFPU workload model and throughput targets | Reported; verify |
| The Media Engine contains a second Allegrex CPU without the VFPU, plus its own 2 MB eDRAM. | ME metrics and memory gauges | Documented |
| The GE has 2 MB of eDRAM for framebuffer, z-buffer and textures. | Define "VRAM" precisely; distinguish it from ME eDRAM | Documented |
| Main RAM is 32 MB on PSP-1000 and 64 MB on PSP-2000/3000; the Slim models double NAND and SDRAM. | Memory budgets and gauges | Documented |
| On the 32 MB model the kernel reserves 4 MB main RAM plus 4 MB volatile, leaving about 24 MB for user programs. | Interpreting "free RAM" | Documented; re-check the 64 MB split per firmware |
| Cop0 count/timer registers are readable from the agent. | Sampling timestamps and low-overhead timing | Verify |
| A profiler register block is reported at `0xBC400000`. | Possible low-overhead counters without sampling | Reported; verify access, semantics and privilege; PPSSPP does not back it |
| Cache hit/miss counters are unavailable. | Cache view | Verify; default to `Unavailable` |
| Media Engine profiling requires a cooperating ME-side component. | ME metrics | Verify |
| USB is one shared link carrying PSPLink traffic. | QoS and capture budgets | Verify throughput and latency |
| USBHostFS reports a 64 KiB maximum read block and a 1 MiB maximum write block. | Starting packet sizes for `usbmark` and protocol limits | Reported; verify |

Sources: [PSDevWiki](https://www.psdevwiki.com/psp/), [Copetti](https://www.copetti.org/writings/consoles/playstation-portable/), [uPSPD](https://uofw.github.io/upspd/), [PPSSPP](https://github.com/hrydgard/ppsspp), [Squeezing FLOPS out of a PlayStation Portable](https://skhattak.dev/posts/psp-neural-networks/). See [`../references.md`](../references.md) for caveats and archive links.

If a fact changes or an assumption fails, update this table, the owning metric, and the provenance before building UI.

## 3. Overhead budgets (provisional)

| Mode | Target overhead | Notes |
|---|---|---|
| Telemetry only | < 1% CPU | Validate in Phase 0 |
| Flight Recorder | < 2% CPU | Excludes optional bulk capture |
| CPU sampling profiler | < 5% CPU | Sampling rate dependent |
| Instrumented profiling | 5–30% CPU | Explicitly opt-in; shown to the user |
| GE list capture | Link-bound | Triggered and bounded |

These are targets, not claims. A mode that exceeds its budget is still usable if the cost is displayed and the user opts in.

## 4. Metric definitions

### 4.1 CPU

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `cpu.utilization` | Share of CPU time not idle over a window | Idle-thread accounting or periodic sampling | Estimated until validated | If neither is reliable, report `Unavailable`; do not infer from frame time alone. |
| `cpu.per_thread` | Per-thread runnable/running time | Kernel scheduling hooks or sampling | Estimated | Requires kernel-assisted collection; user-mode fallback is coarse. |
| `cpu.hotpath` | Time attributed to code addresses/functions | PC sampling via timer interrupt (EPC capture) | Measured | Sampling skid documented; symbolization is host-side. |
| `cpu.call_counts` | Function entry counts | Compiler/SDK instrumentation | Measured (high overhead) | Opt-in; changes timing. |
| `cpu.frequency` | Current clock | Platform API or known configuration | Measured | Record alongside every benchmark. |
| `cpu.code_size` | Instruction bytes and cache lines per function | ELF/symbol analysis | Derived | Static footprint; explains I-cache pressure, not a runtime counter. |

PC sampling is the default CPU profiling mode; instrumentation is opt-in and labelled high-cost. See [ADR-0010](../decisions/0010-cpu-profiling-method.md).

A case study reports a profiler register block at `0xBC400000`. If accessible, it could provide low-overhead counters without sampling. The policy is to probe it in Phase 0/2 and use it if validated; no metric depends on it, and PPSSPP is not evidence. See [ADR-0010](../decisions/0010-cpu-profiling-method.md).

### 4.2 Graphics Engine

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `ge.frame_time` | Time between frame boundaries | GE/display timestamps | Measured | Define whether it includes vsync wait. |
| `ge.fps` | Frames per second | Derived from frame times | Derived | Use p50/p95/p99, not only average. |
| `ge.draw_calls` | GE list submissions | Interception of GE list submission | Measured when lists are visible | Scope depends on how the application is built/loaded. |
| `ge.primitives` | Triangles, lines, sprites submitted | GE list parsing | Measured when lists are visible | Bulk parsing on host preferred. |
| `ge.state_changes` | Render-state changes per frame | GE list parsing | Measured | Useful cross-library comparison metric. |
| `ge.sync_wait` | Time blocked on GE synchronization | Instrumented sync calls or GE idle detection | Estimated | Attribution between CPU wait and GE busy must be documented. |
| `ge.texture_upload` | Upload bytes/time | Instrumented upload calls | Estimated/Derived | Distinguish main-RAM copy from eDRAM write. |
| `ge.list_capture` | Full command stream for N frames | Triggered GE list capture | Measured (bulk) | Bounded by USB budget; opt-in. |

GE interception is a scope boundary. Instrumenting an application built against an instrumented PSPSDK is reliable. Intercepting an unmodified retail binary requires kernel-level work and is not a v1 goal; see [`../open-questions.md`](../open-questions.md).

### 4.3 VFPU

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `vfpu.instruction_mix` | VFPU instruction categories executed | Instrumentation or sampling with decode | Measured/Estimated | High overhead if instrumented. |
| `vfpu.workload` | Time attributable to vector/matrix code | Derived from hotpath data | Derived | Not a hardware counter. |
| `vfpu.matmul_throughput` | Effective FLOP/s for 4×4 matrix multiply | Timed scalar vs VFPU loop, transpose cost reported separately | Measured (workload-specific) | Use like-for-like; theoretical peak is not a result. |

The case study measured 348 MFLOP/s against a theoretical peak of about 3.2 GFLOP/s on a 4×4 workload. Treat both as context, not as targets for a different workload.

### 4.4 Media Engine

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `me.utilization` | ME busy time | Cooperating ME-side component | Measured if available | Otherwise `Unavailable`. |
| `me.comm_latency` | Host/CPU to ME round trip | Shared-memory timestamps | Measured if available | Requires instrumented ME code. |
| `me.jobs` | Work items processed | ME-side counters | Measured if available | Scope depends on the application. |

Do not present ME activity inferred from CPU stalls as ME utilization.

### 4.5 Memory

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `mem.main_used` | Allocated main RAM | Kernel memory APIs | Measured | Separate kernel, user and volatile pools. |
| `mem.main_free` | Free main RAM | Kernel memory APIs | Measured | Include largest free block where available. |
| `mem.pools` | Partition-level usage | Kernel APIs | Measured | Per-partition breakdown. |
| `mem.allocations` | Allocation count/size over time | Interposed allocator/SDK wrappers | Measured when interposed | Uninstrumented allocations are a known blind spot. |
| `mem.fragmentation` | Free-block distribution | Derived histogram | Derived | State the formula and confidence. |
| `mem.vram_used` | GE eDRAM usage (the GE's 2 MB pool) | GE allocation tracking | Estimated | Exact ownership may be opaque; never label as exact without tracking. |
| `mem.me_edram_used` | Media Engine eDRAM usage (a separate 2 MB pool) | ME-side accounting | Estimated / Unavailable | Only meaningful with a cooperating ME component. |

"RAM" means main memory. "VRAM" means the GE's 2 MB eDRAM. The Media Engine has a separate 2 MB eDRAM pool. They must never share a gauge without distinct labels.

### 4.6 Cache

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `cache.hit_rate` | I-cache/D-cache hit rate | No known hardware counter | `Unavailable` by default | Instrumentation or simulation may estimate; label as estimate. |
| `cache.stalls` | Time attributable to cache misses | Sampling plus inference | Estimated | Weak attribution; document uncertainty. |

The honest default is that cache metrics are unavailable. Do not ship a cache gauge filled by guesswork.

The I-cache geometry is reported as 16 KiB, 2-way, 64-byte lines. Static code footprint can be derived from the ELF and shown per function (`cpu.code_size`), but hit/miss counters remain unavailable.

### 4.7 USB

| Metric | Definition | Primary method | Default provenance | Notes / fallback |
|---|---|---|---|---|
| `usb.tx_bytes` / `usb.rx_bytes` | Link throughput | Host counters plus device counters | Measured | Per class and per stream where possible. |
| `usb.latency` | Round-trip time | Heartbeat timestamps | Measured | Includes scheduling and host load. |
| `usb.queue_depth` | Buffered bytes/frames | Transport counters | Measured | Distinguish host and device queues. |
| `usb.drops` | Dropped telemetry/bulk | Device and protocol counters | Measured | Explicit drop reports. |
| `usb.link_utilization` | Share of measured capacity in use | Derived from throughput/baseline | Derived | Baseline measured in Phase 0. |

USBHostFS provides a 64 KiB maximum read block and a 1 MiB maximum write block. A case study measured 22.81 MiB/s read and 14.90 MiB/s write for a 4 MiB transfer. These are starting points for `usbmark`, not guarantees.

### 4.8 Coverage of the memo's investigation targets

The original memo listed the problems the Flight Recorder should make investigable. This table maps them to metrics and shows where a validated method is still missing.

| Target | Metric / method | Status |
|---|---|---|
| Sudden frame-rate drops | `ge.frame_time`, `ge.fps`, benchmark statistics | Covered |
| GE synchronization stalls | `ge.sync_wait` | Estimated; attribution must be documented |
| Vertex arena exhaustion | No validated metric yet; proposed vertex-buffer instrumentation | **Gap** |
| Cache writeback spikes | `cache.*` is `Unavailable` by default | **Gap** unless instrumentation is added |
| Memory fragmentation | `mem.fragmentation` | Derived |
| USB transfer contention | `usb.queue_depth`, `usb.drops`, `usb.link_utilization` | Covered |
| Texture upload stalls | `ge.texture_upload` | Estimated/Derived |
| Unexpected thread scheduling | `cpu.per_thread` plus the event stream | Estimated |
| Excessive render-state changes | `ge.state_changes` | Covered |
| Performance regressions after SDK modifications | Benchmark baselines and gates | Covered by [`benchmarking.md`](benchmarking.md) |

Two targets — vertex arena exhaustion and cache writeback spikes — are not backed by a validated metric. They remain product requirements and must not be displayed as measured until a method exists.

## 5. Validation

- **Known workload:** a synthetic scene with predictable CPU/GE/memory load, used to validate attribution.
- **Cross-check:** frame time measured two ways (application-side and GE-side) must agree within a documented tolerance.
- **Overhead A/B:** run the same workload with capture on and off; report the delta.
- **Replay:** analysis of a recorded trace must match live analysis on the same data.
- **No self-fulfilling metrics:** a metric must not be computed from the value it is supposed to explain.

## 6. What we will not claim

- A CPU percentage as "measured" before idle accounting or sampling is validated.
- A cache hit rate without a counter or a clearly labelled estimate.
- Exact VRAM usage without allocation tracking.
- ME utilization inferred from CPU behaviour.
- A benchmark result without device, firmware, clocks and storage.
- Any synthetic or replayed value as hardware measurement.
- A PSP/Vita comparison without matching metric definitions and workload conditions.

## 7. Open questions

- Is any performance counter exposed by the Allegrex or the kernel?
- What is the least invasive way to intercept GE lists for homebrew built with PSPSDK?
- Can the target agent sample PC without perturbing cache-sensitive workloads?
- Which memory pools are visible to a user-mode versus kernel-mode agent?
- Is ME instrumentation feasible without a custom ME program loaded by the application?
