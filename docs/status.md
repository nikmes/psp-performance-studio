# Project Status

> **Status:** Living · **Last updated:** 2026-11-29

This is the one-screen answer to “where are we?”. Update it at every sprint review and phase gate.

## Current state

| Field | Value |
|---|---|
| Project state | **Phase 6 gate passed.** Model, widgets and Qt reference shell are done; parity and self-tests run in `ci-local`. Four gaps recorded: stale and synthetic not surfaced, DPI clipping manual, Win32 deferred to Phase 7. UI order realigned by [ADR-0020](decisions/0020-ui-order-model-first.md): model, widgets and the Qt reference shell are done (Sprints 18–20); GE view and timeline (21) is done; memory, USB and recorder views (22) are done; benchmarks, console and the Phase 6 gate (23) are next. Qt 6.4.2 installed; offscreen snapshots verified. Win32 shell moves to Phase 7. Sprints 20–23 are blocked on Qt 6, which is not installed. Phase 5 gate passed earlier. Sprint 17 closed: native is work-bound (110–465 µs) but raylib and OSLib stay `swap=blocking` through their APIs, so no cross-library frame race exists yet. Comparison report and baselines committed; regression rule fires at +57 % on a doubled-draw build; frame timings vsync-bound across three adapters, with the attribution limit recorded. Sprint 15 closed: window contract, raylib and OSLib adapters; all three are vsync-bound at 16.7 ms. OSLib runs only as an EBOOT (its swap path faults under PSPLink), recorded with evidence. Phase 4 gate passed earlier. VFPU 2.92× bit-exact on the canonical kernel; ME codec start unavailable (`0x8002013A`); cache misses unavailable after the probe hung the console (method blacklisted). Phase 3 gate passed earlier. Sprint 12 closed: memory inventory 768 KiB free / 512 KiB largest, GE eDRAM 2 MB at `0x04000000`, allocator counters exact, wrapper cost +128 % on an allocation-only pattern. Phase 3 gate passed earlier. Timeline joins windows and lists by index (2/2, 0 orphans), planted stalls found 20/20 in 3/3 runs, transfer 4.04 % of a frame. One limitation recorded: USB is a budget, not a timeline; sampling deferred ([ADR-0019](decisions/0019-sampling-deferred.md)) |
| Version control | Git initialized; documentation committed |
| Toolchains | PSP and Vita verified (`psp-gcc 15.2.0`, `arm-vita-eabi-gcc 15.2.0`); Qt 6.4.2 for the reference front end |
| Hardware | **Lane B** (default): PSP Street 64 MB / ARK-5, port 10000, `/home/psp/psp-lanes/street`. **Lane A** (under lock): PSP-1000 32 MB, port 11000, shared with raylib-psp. Vita is Phase 9 |
| CFW plan | No changes: Street stays ARK-5, PSP-1000 stays ARK-4 for compatibility; no reflash planned |
| Current phase | **Phase 7 — Platforms and extensions** (next) |
| Active sprint | [Sprint 17 — Is a vsync-free window reachable?](sprints/sprint-17-vsync-free-window.md) — **closed**: native free, raylib and OSLib blocking |
| Next gate | Phase 7 gate (to be planned) |
| Documentation site | Running at `0.0.0.0:9001`; `mkdocs build --strict` passes |
| Sprint 0 | **Closed** — all tasks done; CI exception recorded |
| Latest measured baseline | Gate 2026-12-04: baselines for 8 rows, regression +57 % detected, frames within 35 µs across adapters. Library window 2026-12-04: frame 16 682 native vs 16 715 raylib (vsync), preswap not comparable. Benchmarks 2026-12-04: B01 33 µs, B05 121 µs, B10 100 µs, B27 36.0 ms; clear counts 1 draw/2 vertices. VFPU 2026-12-04: 2.92× over 3 runs, 370.6 vs 126.8 ms per 100k matmuls; ME codec `0x8002013A`; cache probe hung the console. Memory 2026-12-04: 768 KiB free / 512 KiB largest, eDRAM 2 MB at 0x04000000, counters 1000/500/64000/32000/64000, wrapper +128 % on alloc-only. Timeline 2026-12-04: split exact 1 400/1 400, join 2/2, 20/20 planted stalls, 19 118 B = 4.04 % of a frame. GE lists 2026-11-30: 2 captured / 198 dropped, 48 words per 10-draw list versus 8 with `DRAWS=0`, 0x04 the draw command, capture cost below resolution. GU iterations 2026-11-29: p50 30 vs 35 µs, counts 10/30/1 per iteration, cost +16.8 %, p99 outliers 67–101 µs. Gate 2026-11-29: edges exact (7 120 each), segment vs TextSize +0.73 %, hot set 172 B of 16 KB, module text 7.5× the cache; overhead +1.38 % with the chain. Hotpaths 2026-11-29: counts exact (7 172 / 28 688), ranking 606 vs 21.8 µs per call, overhead +0.85 %. Interrupt context 2026-11-29: alarm 3 916/3 916 kernel with the workload verified running; VBlank 60 Hz and systimer 15 Hz both thread-dispatched. Soak 2026-11-28: 10 min at 60 Hz, 36 603 samples, 0 drops, replay hash stable. USB 2026-11-28: Street read 27.0 / write 10.6 MiB/s at 64 KiB; PSP-1000 23.0 / 8.8. Live session: 606 ticks / 619 records (Street), 608 / 621 (PSP-1000), zero drops |
| CI | `scripts/ci-local.sh` passes; hosted GitHub Actions disabled pending billing |
| V1 boundary | Windows-only UI, PSP only, one model/CFW baseline, one workload family, no Remote Screen/plugin API/macOS |

## Phase status

| Phase | Name | Status |
|---|---|---|
| 0 | Research and foundations | **Done** |
| 1 | Transport and telemetry | **Done** |
| 2 | SDK instrumentation and CPU | **Done** |
| 3 | GE and frame timeline | **Done** |
| 4 | Memory, VFPU, ME and cache | **Done** |
| 5 | Graphics lab and benchmarks | **Done** |
| 6 | Studio UI v1 | **Done** |
| 7 | Platforms and extensions | **Next** |
| 8 | Optimization and ecosystem evolution | Planned |
| 9 | PS Vita target backend | Planned |

## Blockers and unknowns

| Item | Impact | Next action | Owner |
|---|---|---|---|
| Exact PSP model revision strings and ARK version | Support-matrix precision | Label/system-settings check during Sprint 1 device setup | TBD |
| Lane A is shared, so a busy lock blocks second-console work | No cross-console comparison on demand | Check the lock first; work lane B if A is held | Accepted |
| GitHub Actions billing/spending limit | Hosted CI stays disabled | Re-enable with `gh workflow enable CI` on instruction; `scripts/ci-local.sh` is the interim gate | TBD |
| Five transport properties unmeasured (packet size, blocking, buffer ownership, throughput, latency) | Sets the frame ceiling and whether credit flow control is justified | Measured by [Sprint 1](sprints/sprint-01-usb-baseline.md) | TBD |
| Bridge `host0:` roots belong to another project (`/home/psp/galaga-host/{a,b}`) | A tool writing at a root could destroy that project's files | `usbmark` writes only `<host-root>/usbmark/`; `--host-root` is explicit | Handled |
| PSPProfiler and PSP-GPLab are absent from this machine | Blocks target-agent reuse and GPLab comparison, not Phase 0 | Stub in-repo; study moves to Phase 5 | TBD |
| No user PC at interrupt time | Sampling cannot be the profiling method | Resolved: [ADR-0019](decisions/0019-sampling-deferred.md); counters instead | Closed |
| Profiler block at `0xBC400000` | Unknown capability | Closed: reads zero at kernel, faults at user ([ADR-0018](decisions/0018-sampling-requires-kernel.md)) | Closed |

## Decisions due

| Decision | Needed by | Status |
|---|---|---|
| Test framework | Sprint 0 | **Adopted** — doctest |
| C++ standard and build presets | Sprint 0 | **Adopted** — C++20; host/psp/vita presets |
| Target-agent privilege | Sprint 1 | **Closed** — [ADR-0008](decisions/0008-target-agent-privilege.md) |
| Trace compression default | Sprint 2 | **Closed** — [ADR-0011](decisions/0011-trace-format.md) |
| Profiler-block usefulness | Phase 2 | **Closed** — probe policy in [ADR-0010](decisions/0010-cpu-profiling-method.md); use only if validated |
| VFPU canonical microbenchmark | Phase 2 | **Closed** — [ADR-0015](decisions/0015-vfpu-canonical-benchmark.md) |
| Vita transport and privilege model | Phase 9 | **Closed** — Phase 9 spike per [ADR-0006](decisions/0006-dual-target-and-toolchains.md) |
| Licensing and distribution | Before first release | **Closed** — gate policy in [ADR-0016](decisions/0016-distribution-and-licensing-gate.md) |

## Next actions

1. Execute [Sprint 2 — Protocol and trace v0](sprints/sprint-02-protocol-trace-v0.md): codec, trace container and simulator need no hardware.
2. Run `./scripts/ci-local.sh` before every push while hosted CI is disabled.
2. Ask for approval before the hardware spike (S2-05) or any other console use.
3. Hold the Phase 0 gate review after Sprint 2 and update this page.

## Links

- [`delivery-model.md`](delivery-model.md) — how program, phases and sprints relate.
- [`phases.md`](phases.md) — phase definitions and exit criteria.
- [`sprints/README.md`](sprints/README.md) — sprint process.
- [`measurements/README.md`](measurements/README.md) — evidence policy.
- [`open-questions.md`](open-questions.md) — unresolved decisions.
- [`risks.md`](risks.md) — risk register.
