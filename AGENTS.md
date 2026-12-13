# AGENTS.md

## Project overview

PSP Performance Studio is a planned desktop development environment for PlayStation Portable (PSP) homebrew. It is intended to combine hardware monitoring, CPU/GPU profiling, USB diagnostics, remote execution and reproducible performance benchmarking in one application, connected to physical PSP hardware through PSPLink Next / USBHostFS Next.

The architecture is inspired by TMOG and separates the measurement engine from the presentation layer: a platform-independent C++ core does all measurement and is consumed by native front ends on Windows, Linux and macOS, as well as by command-line tools and CI.

### Current state: Phase 9 in progress; Sprints 33 and 34-01..34-03 done, 34-04 next, 25 blocked

Phases 0–6 are closed, each with a gate document under `docs/measurements/` (Phase 2, 3, 4 and 5 gates; Phase 1 in `sprints/phase-1-gate.md`). Comparison baselines and the regression rule live under `docs/measurements/benchmarks/` and `scripts/bench-*.sh`. Sprint 17 found native work-bound (110–465 µs) and raylib and OSLib `swap=blocking` through their APIs. Phase 6 is realigned by `docs/decisions/0020-ui-order-model-first.md`: presentation model, parity, instrument widgets and the Qt 6 reference shell are done (Sprints 18–20); Qt 6.4.2 is installed and the offscreen shell is verified; GE view and timeline (21), memory/USB/recorder (22) and benchmarks/console/gate (23) are done. The Phase 6 gate passed with four recorded gaps (stale/synthetic not surfaced, DPI clipping manual, Win32 shell deferred). Sprint 24 added live transport to the reference UI, verified on lane B. Sprint 26 shipped the C ABI with a C consumer in CTest and an install rule; Sprint 27 (plugin API, recorded screen source, installer, Phase 7 gate) closed with Phase 7, and Phase 8 closed with Sprints 28-32. Sprint 25 (Win32 shell) remains blocked by the absence of a Windows environment. Phase 9 is in progress: Sprint 33 (Vita toolchain, deploy, transport) and S34-01..S34-03 are done, **S34-04 is next**, and Sprints 35-37 are written and ready. A live RemoteJoy host reader does not exist on this machine and is recorded blocked. A macOS production front end is deferred. Do not load `target/psp/cacheprobe`: it hung the console on 2026-12-04. S7-01 closed negative: no interrupt source exposes a user PC on ARK-5, so PC sampling is deferred and instrumentation is the profiling method ([ADR-0019](docs/decisions/0019-sampling-deferred.md)). The repository contains a **headless CMake build, a doctest suite (122 cases) and a C ABI consumer test and a Qt reference front end, local CI, a measured transport and telemetry pipeline, a trace recorder, a simulator, a GU counter build, an ELF symbolizer and instrumented hotpath and call-edge counters**. CPU sampling is not implementable through PSPSDK on this firmware and is deferred; instrumented hotpaths are implemented and measured (+0.85 % on the spin workload). The Qt reference front end is implemented and verified offscreen; the Win32 shell is Phase 7. The tree contains:

| Path | Purpose |
|---|---|
| `README.md` | Project entry point |
| `.gitignore`, `.clang-format` | Repository hygiene and C++ formatting |
| `CMakeLists.txt`, `CMakePresets.json`, `core/`, `tools/cli/`, `tests/` | Headless build, CLI and doctest suite |
| `core/protocol/`, `core/trace/`, `core/sim/` | Frame envelope, trace container, deterministic simulator; conformance vectors and round-trip tests in `tests/` |
| `tools/cli/`, `tools/trace-analyzer/` | `capture` (`--simulator`, `--samples`), `replay --summary`, `verify`, `streams`, `hotpaths`, `counts`, `resolve`, `symbols` |
| `tools/usbmark/`, `target/psp/usbmark/` | USB baseline harness: host orchestrator and device probe, both verified on hardware |
| `target/psp/memprobe/` | Allocation ladder: what a PSPLink-loaded module can allocate |
| `target/psp/telemetry/` | Telemetry agent: real PSP1 frames, batched, drop reporting, per-session output directory |
| `scripts/ci-local.sh` | **Interim CI**: host debug+release builds, tests, strict docs, toolchain check |
| `.github/workflows/ci.yml` | Hosted CI, **disabled** until GitHub Actions billing is resolved; do not enable without instruction |
| `third_party/doctest/` | Vendored doctest v2.5.3 (MIT) |
| `cmake/toolchains/`, `scripts/env-*.sh`, `target/{psp,vita}/` | Per-target toolchain selection and device backend scaffolding |
| `mkdocs.yml`, `requirements-docs.txt` | Documentation site configuration and pinned tooling |
| `psp-performance-studio-full-architecture.md` | Original design memo, retained for rationale |
| `psp-development-chat.md`, `psp-development-chat-image.png` | Reconstructed discussion export and its screenshot; source material for the broader ecosystem aim and graphics research, not verified data |
| `docs/` | Maintained project documentation: memory map, overview, vision, ecosystem, hardware matrix, transport audit, raylib-psp promise, delivery model, status, phases, sprint plans, architecture, repository structure, ADRs, specs and their v0 review, risks, open questions, checkouts, measurements and research |
| `ai-memory.db`, `ai-memory.db-shm`, `ai-memory.db-wal`, `ai-memory.db.deferred-audit.journal` | Local state of the `ai-memory` MCP server; not project source |

The codec, trace, simulator, USB harness, tests, telemetry agent and the Qt reference shell are real and measured; the Win32 production shell is blocked, not written.

**Starting a session cold?** Read `docs/status.md` first (it is the living one-screen state), then `docs/memory-map.md` and the relevant document, and check the tree before acting. The [Sprint 3 handover](docs/sprints/sprint-03-handover.md) is historical: its environment notes and the traps that already cost a session still apply, but its "what is left" is superseded by the status file.

The maintained source-of-truth order is: accepted ADRs under `docs/decisions/`, then accepted specs under `docs/specs/`, then the project documents under `docs/`, then the original memo. The index is `docs/memory-map.md`.

## Architecture

The design memo defines a four-layer flow. The maintained decomposition, including device/session handling, time correlation, data-quality provenance and USB scheduling, is in `docs/architecture.md`:

```text
Windows (Win32/Direct2D) ─┐
Linux (Qt 6) ─────────────┼──> Platform-independent C++20 API
macOS (Swift/AppKit) ─────┘             │
                                        v
                              PSP Studio Core
        (telemetry, CPU profiler, GE analyzer, USB transport,
         flight recorder, benchmarks)
                                        │
                                        v
                          PSPLink Next / USBHostFS Next
                                        │
                                        v
                              Physical PSP hardware
```

Core components named in the design:

- **Telemetry** — live system health and performance data.
- **CPU profiler** — Allegrex profiling, threads, function hotpaths.
- **GE analyzer** — Graphics Engine draw calls, GE lists, synchronization.
- **VFPU** — vector and matrix workloads.
- **Media Engine** — coprocessor workloads and communication.
- **Memory** — RAM, VRAM, allocations and fragmentation.
- **Cache** — instruction/data cache metrics where available.
- **USB transport** — bandwidth, latency and transfer queues.
- **Symbols** — ELF/DWARF symbol processing.
- **Recorder** — continuous Flight Recorder into a rolling host-side buffer.
- **Benchmarks** — cross-library performance comparisons.

Additional planned subsystems from the document: Remote Screen (RemoteJoy integration), PSPLink Console, System Information, Processes & Modules (loaded PRX modules and threads), and a Frame Debugger for GE command/rendering inspection.

The maintained architecture adds **device/session** (discovery, attach, reconnect), **time** (device/host clock correlation and drift), **quality** (provenance, rate, drops, staleness), **replay** and a **simulator** source. These are proposed in `docs/architecture.md`, not implemented.

### Proposed source layout

The design document proposes this organization. Only the headless version skeleton exists; the rest is proposed.

```text
psp-performance-studio/
├── cmake/
│   └── toolchains/       # psp.cmake, vita.cmake
├── core/
│   ├── device/           # discovery, session, reconnection
│   ├── telemetry/
│   ├── transport/        # USB abstraction, link scheduling
│   ├── protocol/         # framing, capabilities, schema
│   ├── time/             # device/host clock correlation
│   ├── quality/          # provenance, rate, drops, staleness
│   ├── profiler/
│   ├── ge/
│   ├── vfpu/
│   ├── media/            # Media Engine
│   ├── memory/
│   ├── cache/
│   ├── symbols/
│   ├── recorder/         # rolling buffer, trace writer
│   ├── replay/
│   ├── benchmarks/
│   └── app/              # facade used by front ends and CLI
├── platform/
│   ├── windows/          # win32/, direct2d/, directwrite/, composition/, widgets/
│   ├── linux/
│   └── macos/
├── target/
│   ├── psp/              # profiler/, plink-extensions/, usbmark/
│   └── vita/             # Phase 9: profiler/, transport/
├── tools/                # cli/, usbmark/, trace-analyzer/, simulator/
├── scripts/              # env-psp.sh, env-vita.sh, check-toolchains.sh, serve-docs.sh
├── third_party/
├── tests/
└── docs/
```

### Related ecosystem

The design document places this project in a six-project ecosystem:

| Project | Responsibility |
|---|---|
| PSPSDK | Modernized SDK and hardware access |
| ../raylib-psp | High-performance graphics and game development |
| PSPLink Next | USB communication and remote debugging |
| PSPProfiler | On-device performance instrumentation |
| PSP-GPLab | Graphics and hardware benchmarks |
| PSP Performance Studio | Unified desktop development environment |

## Technology stack (proposed)

The design document recommends, but has not yet adopted, the following:

| Component | Proposed technology |
|---|---|
| Core language | C++20/23 |
| Windows GUI | Win32 |
| Windows graphics | Direct2D 1.1 |
| Windows typography | DirectWrite |
| Windows composition | DirectComposition |
| Graphics device | Direct3D 11 / DXGI |
| USB | WinUSB / libusb |
| Windows accessibility | Windows UI Automation |
| Linux GUI | Qt 6 |
| macOS GUI | Swift / AppKit |
| Recording format | Custom binary trace format |
| Compression | Zstandard |
| Database | SQLite |
| Symbol processing | ELF / DWARF |
| Build system | CMake |
| Windows IDE | Visual Studio |
| GUI prototyping | Dear ImGui / ImPlot |

### Key architectural decisions in the document

- **The profiler core must never depend on the GUI.** It must remain usable from command-line tools and automated CI benchmarking.
- For the production Windows application the document prefers native **Win32 + Direct2D + DirectWrite + DirectComposition** over Dear ImGui; Dear ImGui is retained only for internal diagnostic tools, experimental profilers and rapid prototyping.
- Cross-platform portability is a stated goal, with Linux (Qt 6) and macOS (Swift/AppKit) front ends sharing the same core.
- Only display utilization percentages for hardware components where a validated measurement exists or an estimate is clearly identified.
- Synthetic/demo data must be labeled as synthetic, never presented as measured hardware results.

The maintained ADRs refine these decisions:

- `docs/decisions/0001-core-gui-separation.md` — the core never depends on a GUI (accepted).
- `docs/decisions/0002-host-side-recording.md` — host-side history plus a small device safety buffer (proposed).
- `docs/decisions/0003-windows-first-native-ui.md` — Windows-first production UI; other front ends deferred (proposed).
- `docs/decisions/0004-measurement-provenance.md` — provenance is part of every sample (accepted).
- `docs/decisions/0005-usb-link-qos.md` — control > telemetry > bulk scheduling on the shared link (proposed).

## Build and test commands

### Host build and test

```bash
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug --output-on-failure
```

### Cross-target build

```bash
source scripts/env-psp.sh
cmake --preset psp-debug
cmake --build --preset psp-debug

# In a clean shell:
unset PSPDEV
source scripts/env-vita.sh
cmake --preset vita-debug
cmake --build --preset vita-debug
```

Cross-target presets build the core only; host tools and tests are host-only.

### Toolchains

The SDKs live outside the repository under `/home/psp/toolchains`. Select one target per shell:

```bash
source scripts/env-psp.sh       # PSPDEV
source scripts/env-vita.sh      # VitaSDK, in a different shell
./scripts/check-toolchains.sh   # verify both without changing the environment
```

Never source both environment scripts in one shell. If the other SDK is active, run `unset PSPDEV` or `unset VITASDK` first, or start a clean shell. CMake toolchain files are under `cmake/toolchains/`.

### Installed agent skills

User-scope skills live under `/home/psp/.kimi-code/skills`:

| Skill | Use |
|---|---|
| `psp-developer` | PSP homebrew, PSPDEV/PSPSDK, hardware behavior and profiling |
| `vita-port` | Porting games and engines to PS Vita |
| `vita-app-port` | Porting Android apps and non-game tools to PS Vita |

Rules:

- Use `psp-developer` for PSP target work.
- Use `vita-port` or `vita-app-port` only when Vita work is explicitly in scope (a porting task or Phase 9). PSP remains the v1 reference target.
- Project ADRs, specs and this file override generic skill advice.
- Skills are installed outside the repository; do not commit them.
- Both SDKs live under `/home/psp/toolchains`; source one environment per shell.

The CLI and the documentation site are runnable. The docs site uses MkDocs with the Material theme:

```bash
pip install -r requirements-docs.txt
./scripts/serve-docs.sh         # always 0.0.0.0:9001, restarts on exit
mkdocs build --strict           # validate the site
```

Verify the product state with:

```bash
ls -la
find . -maxdepth 3 -type f -name 'CMakeLists.txt'
```

CMake is the build system; Visual Studio remains the Windows development environment. Keep platform front ends buildable independently from the shared core, and keep the core buildable headless for CLI and CI use. Update this section when build commands change.

## Code style guidelines

The language is C++20. `.clang-format` uses a Google base with a 100-column limit and 2-space indentation. C++ sources use `.cc`/`.cpp` and headers use `.hpp` for public core headers.

The design document consistently uses:

- lowercase kebab-case for markdown and proposed directory names (e.g. `trace-analyzer`, `psplink-extensions`),
- lower-case component names within `core/` (e.g. `telemetry`, `recorder`).

Add or update formatter/linter configuration when the code style changes.

## Testing strategy

One doctest test runs under CTest for the version skeleton. The suite is expanding toward these verification approaches:

- The shared core should be testable without any GUI, including through command-line tools.
- Automated CI benchmarking should exercise the core.
- The Flight Recorder should support automatic preservation of a recording when a benchmark crosses a configured frame-time threshold or when the PSP application crashes.
- Benchmarks are intended for cross-library performance comparisons.

The proposed layout reserves `tests/` for this purpose. The intended verification layers — headless unit/property tests, golden traces and replay, protocol fuzzing, and hardware-in-the-loop jobs — are documented in `docs/testing-strategy.md`. When adding tests, place them under `tests/` and document how to run them here.

## Deployment and runtime

No packaging, installer or release process is defined. Intended deployment targets:

- Native desktop applications for Windows (primary), Linux and macOS.
- PSP-side instrumentation under `target/` (PSPProfiler, PSPLink Next extensions), communicating with the host over USB.
- Host-side recording stored in a binary trace format, compressed with Zstandard and/or stored in SQLite.

USB communication depends on PSPLink Next / USBHostFS Next being available on the device side. Flight Recorder data is streamed to the host so the PSP does not need to reserve large amounts of memory for historical recordings. A small bounded device ring buffer is proposed for link gaps and crash flush; see `docs/decisions/0002-host-side-recording.md`.

## Security and repository hygiene

- The host accesses PSP hardware over USB through WinUSB/libusb; expect driver installation and device-permission requirements on each platform.
- Recordings and telemetry come from physical hardware and application binaries; treat captured traces and symbol data as potentially sensitive developer artifacts.
- Do not commit the local `ai-memory.db*` files (database, WAL, shared memory, audit journal). If a Git repository is initialized, add them to `.gitignore`; they are local MCP server state, not project source.
- No authentication, networking or credential handling is described in the design yet. Do not add such mechanisms without an explicit requirement.
- Code contributions must not embed hardware measurements that are actually synthetic; follow the design document's labeling rule above.

## Working agreements for agents

1. Read `docs/memory-map.md`, `docs/architecture.md` and the relevant ADRs/specs before making architectural changes. Accepted ADRs and specs under `docs/` are the source of truth; the original memo is rationale and history.
2. Treat everything as unimplemented. Do not claim that modules, builds, tests or binaries exist unless you have verified them in the tree.
3. Preserve the core/GUI separation: put measurement logic in `core/`, platform-specific UI and integration code in `platform/<os>/`, PSP-side code in `target/`, and developer utilities in `tools/`.
4. Prefer a headless core plus CLI harness over starting with a GUI; this matches the document and keeps CI possible.
5. Update this `AGENTS.md` whenever a proposal becomes a decision or an implemented command, and keep "proposed" versus "actual" clearly distinguished.
6. Documentation in this repository is written in English; keep new docs and comments consistent with that.
7. Record decisions as ADRs under `docs/decisions/` and contracts under `docs/specs/`. Update `docs/memory-map.md` in the same change whenever a document is added, moved or accepted.
8. Cite external hardware sources in `docs/references.md`. Treat wiki and emulator behaviour as evidence to verify on hardware, not as measured results.
9. Track delivery in `docs/sprints/` and keep the active sprint file current. Record measured evidence in `docs/measurements/`, never only in chat or commit messages.
10. Treat `psp-development-chat.md` as source material, not verified measurement. Raylib references mean the local checkout at `/home/psp/raylib-psp`.
11. Keep `docs/status.md` current at every sprint review and phase gate, and keep the program, phase and sprint plans consistent with `docs/delivery-model.md`.
12. Keep `docs/repository-structure.md` in sync with any directory or layout change, and update `docs/architecture.md` and this file in the same change.
13. Keep device-specific code in `target/psp/` or `target/vita/`; the core stays device-agnostic. Source at most one SDK environment per shell, and keep SDKs under `/home/psp/toolchains`.
14. **Ask the user before touching any console.** Do not start, stop or restart `usbhostfs_pc`, do not run `pspsh` in any form, do not launch a module and do not write to `ms0:` until the user has approved that specific use of PSPLink. Writing code and documentation needs no approval; reaching the hardware does. State which console, which port and what the command will do before asking.
15. **Both device lanes are available, but only inside a held lock.** Lane B is the default; lane A is shared with raylib-psp. Check, lock, work, unlock. See "Device lanes" below.

## Device lanes (required)

Two lanes exist. **Either may be used, but only while you hold that lane's lock**, and a lock held by another owner
means stop — do not kill the holder and do not switch ports to dodge it. Sharing a console silently corrupts both
sides' timings; that is what the lock is for.

| | lane B — default | lane A — shared with raylib-psp |
|---|---|---|
| console | PSP Street (E1000, 64 MB) | PSP-1000 (32 MB) |
| port | **10000** | 11000 |
| host root (`host0:`) | `/home/psp/psp-lanes/street` | `/home/psp/psp-lanes/p1000` |
| toolchain | `PSPDEV=/home/psp/toolchains/pspdev-street` | `PSPDEV=/home/psp/pspdev` |
| owner name | set `PSP_LANE_OWNER` per session, e.g. `studio-1` | same |

Use lane B unless a task needs the 32 MB profile or a second constellation of numbers; then use lane A, with the lock.

The tool is shared, not vendored: `/home/psp/raylib-psp/tools/psp-lane.sh`.

```bash
export PSP_LANE_OWNER=studio-1
/home/psp/raylib-psp/tools/psp-lane.sh --lane b status   # free | LOCKED by <owner>, since, purpose
/home/psp/raylib-psp/tools/psp-lane.sh --lane b lock --purpose "<task>"
# ... build, run, capture, measure ...
/home/psp/raylib-psp/tools/psp-lane.sh --lane b unlock
```

Rules:

- **Check, lock, work, unlock.** If `status` reports another owner, stop and report it; do not kill the holder, do not
  switch ports. Release the lane on every exit path, including blocked or failed work.
- **Never start `usbhostfs_pc` from a working directory.** Its cwd becomes `host0:` with no error; the lane tool passes
  the root as an argument (`--lane b up` / `down`), which still requires approval under rule 14.
- **Point the project's own scripts at the lane.** `scripts/live-capture.sh` and any other device script must be run as
  `PSPDEV=/home/psp/toolchains/pspdev-street ... --port 10000 --root /home/psp/psp-lanes/street`. Defaults that say
  `--port 11000` or `/home/psp/pspdev` are lane A and are wrong here.
- **A stale lock is not a lock.** If the recorded holder pid is dead the lane is free; `unlock` also accepts
  `PSP_LANE_FORCE_UNLOCK=1` for an owner that is alive but stuck. Record why in the session log when you use it.
- **Two clients on one console invalidate every timing.** Measured on lane A: work at a fixed scene read 15.29 ms in one
  batch and 15.81 in another, and the same binary's frame ceilings read 250/570 against 270/610, purely from a sibling
  session sharing the console. A shared run is not a measurement, it is a coincidence.


## Visual identity (planned UI)

The proposed instrument-panel aesthetic uses a dark background, cyan digital headers, colored segmented LED meters and a recording status bar. Documented theme colors:

| Theme | Color |
|---|---|
| Cyan | `#00DDFF` |
| Phosphor | `#39FF65` |
| Amber | `#FFB000` |
| White | `#EEEEEE` |
| Purple | `#CF62FF` |
| Red | `#FF4949` |

The theme applies to digital readouts, graph traces, grid lines and segmented meters. Reusable widgets mentioned in the document include LED meters, dot-matrix displays, oscilloscope-style graphs, memory maps and scrolling timelines. The sample panel (333 MHz clock, synthetic CPU load) is illustrative only.
