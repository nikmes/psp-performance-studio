# Architecture

> **Status:** Proposed · **Last updated:** 2026-11-24

This document describes the intended system decomposition. It is not implemented. Where it conflicts with an accepted ADR, the ADR wins. The original rationale is in `psp-performance-studio-full-architecture.md` at the repository root.

## 1. Context

```mermaid
flowchart TD
    W["Windows front end\nWin32 / Direct2D"] --> API
    L["Linux front end\nQt 6 (deferred)"] --> API
    M["macOS front end\nSwift / AppKit (deferred)"] --> API
    CLI["CLI tools and CI"] --> API
    API["PSP Studio Core\nC++20, headless"] --> USB
    subgraph CORE[PSP Studio Core]
        T[Telemetry]
        P[CPU profiler]
        G[GE analyzer]
        R[Recorder / replay]
        B[Benchmarks]
        Q[Time + quality]
    end
    USB["PSPLink Next / USBHostFS Next"] --> AGENT
    AGENT["PSP target agent"] --> PSP[Physical PSP hardware]
```

The core is the only place where measurement logic lives. A front end may shape, aggregate for display and navigate data, but it must not define what a metric means.

The separation is inspired by TMOG: one measurement engine, one presentation layer. Studio adopts that separation, not TMOG's implementation or visual identity. The split also means work on USBHostFS, PSPSDK instrumentation and graphics-library benchmarking can start before the Windows UI exists.

Studio is the desktop front end of the broader ecosystem described in [`ecosystem.md`](ecosystem.md). The core stays independent of PSPSDK, raylib-psp, PSPLink, PSPProfiler and PSP-GPLab; those are measurement subjects and integration targets, not core dependencies.

## 2. Layers

| Layer | Responsibility | Must not |
|---|---|---|
| **Presentation** | Windows Direct2D UI, Linux Qt, macOS AppKit, Dear ImGui diagnostic tools, CLI formatting | Measure, decode protocol, or own persistence rules |
| **Application/core** | Sessions, telemetry pipeline, analysis, recorder, replay, benchmarks, symbols, time and quality | Depend on a window system or UI toolkit |
| **Transport/protocol** | USB abstraction, framing, version negotiation, flow control, QoS | Interpret metric semantics |
| **Target agent** | Sampling, timestamping, bounded buffering, crash flush | Assume a reliable or fast link |
| **Device** | PSP hardware | — |

## 3. Components

| Component | Responsibility | Notes |
|---|---|---|
| **Device / session** | Enumerate devices, connect, handshake, attach, configure, disconnect, reconnect | Added to the memo's component list; needed for multi-device and recovery. |
| **Target backend** | Device-specific collection and transport for PSP or Vita | Selected at session start; the core must not depend on it. |
| **Telemetry** | Live health and performance streams | Every stream carries rate and drop counts. |
| **CPU profiler** | Sampling/instrumentation, threads, hotpaths, code footprint | Method choice is open; a profiler block at `0xBC400000` is reported but unverified. |
| **GE analyzer** | Draw calls, GE lists, synchronization, frame time | Full command capture is opt-in and bandwidth-bounded. |
| **VFPU** | Vector/matrix workload analysis | 128 registers and a 4×4 matrix model; measure workload throughput, not theoretical peak. |
| **Media Engine** | Coprocessor workload and communication | Second Allegrex without the VFPU, with its own 2 MB eDRAM; requires a cooperating ME-side component. |
| **Memory** | Main RAM pools, GE eDRAM, ME eDRAM, allocations, fragmentation | Must not conflate main RAM with either eDRAM pool. |
| **Cache** | I-cache/D-cache metrics | Reported unavailable unless a validated method exists. |
| **USB transport** | Link abstraction, throughput, latency, queue depth | Shared with console, file transfer and optional video; hostfs reports 64 KiB read / 1 MiB write blocks as starting points. |
| **Protocol** | Framing, capabilities, telemetry schema, credits | See [`specs/protocol.md`](specs/protocol.md). |
| **Time** | Device/host clock correlation, drift, ordering | Added; required for the timeline. |
| **Quality** | Provenance, rate, drops, staleness | Added; enforcement point for [ADR-0004](decisions/0004-measurement-provenance.md). |
| **Symbols** | ELF/DWARF, PRX load addresses, build matching | Host-side only. |
| **Recorder** | Rolling buffer, trace writer, triggers, crash save | See [`specs/trace-format.md`](specs/trace-format.md). |
| **Replay** | Deterministic re-analysis of recordings | Same analysis paths as live data. |
| **Benchmarks** | Scenarios, environment capture, statistics, baselines | See [`specs/benchmarking.md`](specs/benchmarking.md). |
| **Simulator** | Synthetic and recorded sources for development and CI | Always labelled synthetic. |

## 4. Measurement pipeline

```text
Target agent
  → framed telemetry/bulk chunks
  → USB transport
  → protocol decoder (validates, sequences)
  → time aligner (device + host timestamps)
  → quality gate (provenance, rate, drops, staleness)
  → bounded distribution queues
       ├── live consumers (UI snapshots at display cadence)
       ├── recorder writer (immutable trace)
       ├── analyzer (summaries, hotpaths)
       └── benchmark engine (statistics, gates)
```

Rules:

- Decode once. Never let a front end parse raw frames.
- The pipeline never blocks the USB reader. Overflow is an explicit, counted event.
- The UI consumes snapshots at display cadence, not every sample.
- Replay enters at the same boundary as live data, so analysis code is shared.
- Synthetic data enters through the simulator with a provenance mark.

### 4.1 Flight Recorder investigation targets

The Flight Recorder is adopted from TMOG. The original memo defined the problems it must make investigable. These are product requirements, not metrics; the mapping to validated metrics, including gaps, is in [`specs/measurement-methods.md`](specs/measurement-methods.md).

- Sudden frame-rate drops.
- GE synchronization stalls.
- Vertex arena exhaustion.
- Cache writeback spikes.
- Memory fragmentation.
- USB transfer contention.
- Texture upload stalls.
- Unexpected thread scheduling.
- Excessive render-state changes.
- Performance regressions after SDK modifications.

The recorder also preserves a recording automatically when a benchmark crosses a configured frame-time threshold or when the application crashes; see [`specs/trace-format.md`](specs/trace-format.md) and [`specs/benchmarking.md`](specs/benchmarking.md).

## 5. Threading and concurrency (proposed)

| Thread | Work | Must not |
|---|---|---|
| USB reader | Read bytes, validate framing, sequence | Allocate unboundedly, touch UI |
| Decoder/aligner | Decode, timestamp, quality-gate | Block on disk or UI |
| Recorder writer | Append chunks, finalize files, fsync | Stall the reader |
| Analysis workers | Symbolize, aggregate, compare | Mutate live buffers |
| UI thread | Render, input, navigation | Measure or decode |

- Bounded queues between stages; every queue exposes a high-water mark and drop counter.
- No dynamic allocation on the hot path after warm-up.
- Backpressure is explicit: control traffic is never dropped; telemetry is dropped oldest-first and reported; bulk capture is refused when credits are exhausted.
- A crash of the UI must not corrupt an in-progress recording. This argues for a separate recorder process or a crash-safe writer; the service-boundary choice is open.

## 6. Time model

Every record carries:

- device monotonic timestamp (microseconds, source documented);
- host monotonic arrival timestamp;
- session and stream identity;
- sequence number.

Clock correlation:

- estimate offset and round-trip time from heartbeats;
- smooth the offset with a bounded filter, never jump backwards in displayed time;
- estimate drift over long sessions and store the mapping in the trace;
- keep raw device and host timestamps in the recording so a better mapping can be applied later.

The timeline is only trustworthy if it can explain a USB stall, a GE wait and a CPU spike at the same moment. This is a first-class requirement, not a display detail.

## 7. Data quality and provenance

| Provenance | Meaning | UI treatment |
|---|---|---|
| Measured | Obtained by a validated method on hardware | Normal readout |
| Derived | Computed from measured values by a documented formula | Normal, with method available |
| Estimated | Inferred; error bounds or method may be imperfect | Marked as estimate |
| Synthetic | Generated by the simulator or a demo | Marked synthetic everywhere |
| Unavailable | No validated method on this device/firmware | Shown as unavailable, never zero |

Every sample also carries its nominal rate, actual rate, drop count and a staleness flag. The quality gate is the only place allowed to assign provenance; a view may not upgrade it.

## 8. Shared USB link and QoS

All features share one physical link. The proposed class order is:

1. **Control** — handshake, commands, heartbeats, credits, errors. Never dropped.
2. **Telemetry** — live counters and streams. Best effort; drop oldest with reporting.
3. **Bulk** — GE traces, file transfer, Remote Screen frames. Only when credits allow; user-visible cost.

Phase 0 must measure real throughput and latency before capture sizes or streaming rates are promised. Full GE command tracing and Remote Screen must be opt-in and must expose their bandwidth cost. See [ADR-0005](decisions/0005-usb-link-qos.md).

## 9. Host/device API boundary

- The core is a C++20 library with a stable internal API.
- Non-C++ front ends (Swift, or external tools) should consume a versioned C ABI rather than bind to C++ internals.
- An out-of-process service is a possible later boundary; it improves crash isolation and allows multiple front ends, at the cost of IPC and lifecycle complexity. This is an open question.
- ABI/API compatibility policy is required before Phase 7.

### 9.1 Target backends (PSP, Vita)

The core is device-agnostic. Device-specific code lives in `target/psp/` and `target/vita/`:

- the target backend implements discovery, transport, collection and capability reporting;
- the session carries a `device_type` (`1` = PSP, `2` = Vita);
- metric IDs are target-scoped; the host must not merge or compare them without matching definitions;
- the core is selected at session start, never through target-specific `#ifdef`s;
- PSP is the v1 reference backend; Vita is Phase 9.

See [ADR-0006](decisions/0006-dual-target-and-toolchains.md) and [`specs/protocol.md`](specs/protocol.md).

## 10. Persistence

- Recordings are immutable trace files; see [`specs/trace-format.md`](specs/trace-format.md).
- SQLite stores a catalog (sessions, device metadata, tags, benchmark results, baselines), not the sample stream itself.
- Writes are crash-safe: temp file, fsync, atomic rename; readers can rebuild an index by scanning chunks.
- Disk-full, retention and rotation are explicit policies, never silent data loss.
- Traces and symbols may contain application memory or proprietary assets; treat them as sensitive artifacts.

## 11. Symbols

- Parse ELF/DWARF on the host.
- Match a recording to the exact build via build ID and symbol hash.
- Resolve PRX modules by load address and module identity at capture time.
- Record library/NID-to-stub mappings: the loader patches syscall stubs at load time, and the PSP has no MMU, so load addresses are literal.
- Keep an explicit unknown bucket; never invent a function name.
- Symbolization is a post-processing step and must be reproducible from the recording plus the symbol files.

## 12. Proposed source layout

The consolidated multi-repository, Studio, Sprint 0 and sibling layouts are in [`repository-structure.md`](repository-structure.md). This section is the component-level view.

```text
psp-performance-studio/
├── core/
│   ├── device/          # discovery, session, reconnection
│   ├── telemetry/
│   ├── transport/       # USB abstraction, link scheduling
│   ├── protocol/        # framing, capabilities, schema
│   ├── time/            # device/host clock correlation
│   ├── quality/         # provenance, rate, drops, staleness
│   ├── profiler/        # CPU sampling/instrumentation
│   ├── ge/
│   ├── vfpu/
│   ├── media/           # Media Engine
│   ├── memory/
│   ├── cache/
│   ├── symbols/
│   ├── recorder/        # rolling buffer, trace writer
│   ├── replay/
│   ├── benchmarks/
│   └── app/             # facade used by front ends and CLI
├── platform/
│   ├── windows/         # win32/, direct2d/, directwrite/, composition/, widgets/
│   ├── linux/
│   └── macos/
├── target/              # device backends:
│                        #   psp/{profiler,plink-extensions,usbmark}
│                        #   vita/{profiler,transport} (Phase 9)
├── tools/               # cli/, usbmark/, trace-analyzer/, simulator/
├── third_party/
├── tests/
└── docs/
```

## 13. Platform strategy

- The proposed first production front end is Windows: Win32 + Direct2D + DirectWrite + DirectComposition.
- The core is portable C++20 from the first commit.
- Linux Qt 6 and macOS Swift/AppKit are deferred until the core and Windows front end are proven.
- PS Vita is a second target backend, not a host platform; full support is Phase 9.
- Dear ImGui remains available for internal diagnostics and prototyping; it is not the production UI.
- See [ADR-0003](decisions/0003-windows-first-native-ui.md) for the trade-off and the revisit trigger.

### Proposed Windows technology stack

The memo's proposed stack, retained as the starting point:

| Component | Technology |
|---|---|
| Core language | C++20/23 |
| Native GUI | Win32 |
| Graphics | Direct2D 1.1 |
| Typography | DirectWrite |
| Composition | DirectComposition |
| Graphics device | Direct3D 11 / DXGI |
| USB | WinUSB / libusb |
| Accessibility | Windows UI Automation |
| Custom widgets | PSP Studio UI |
| Recording | Binary trace format |
| Compression | Zstandard |
| Database | SQLite |
| Symbol processing | ELF / DWARF |
| Build system | CMake |
| Development environment | Visual Studio |
| GUI prototyping | Dear ImGui / ImPlot |

Windows remains the production target; the Qt 6 reference front end was built in Phase 6 and the Win32 shell was scheduled in Phase 7 but remains blocked without a Windows environment ([ADR-0020](decisions/0020-ui-order-model-first.md)). The stack is a proposal, not adopted behavior.

## 14. Decisions and open items

Accepted:

- [ADR-0001](decisions/0001-core-gui-separation.md) — core/GUI separation.
- [ADR-0004](decisions/0004-measurement-provenance.md) — provenance in the data model.

Proposed:

- [ADR-0002](decisions/0002-host-side-recording.md) — host-side recording with a device safety buffer.
- [ADR-0003](decisions/0003-windows-first-native-ui.md) — Windows-first native UI.
- [ADR-0005](decisions/0005-usb-link-qos.md) — scheduled USB link.

Open architectural questions are tracked in [`open-questions.md`](open-questions.md), notably: in-process core versus service process; instrumentation (sampling is deferred, [ADR-0019](decisions/0019-sampling-deferred.md)); whether arbitrary retail binaries are supported; and whether the trace format should be custom or based on an existing trace ecosystem.
