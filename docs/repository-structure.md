# Repository Structure

> **Status:** Living · **Last updated:** 2026-12-05

The project has structure at four different levels. They are related but not interchangeable:

1. the multi-repository program workspace;
2. the Studio source layout;
3. the minimal Sprint 0 layout;
4. the sibling checkout layout.

This page is the single reference for all four. Do not scaffold the whole Studio tree in Sprint 0; create a directory when the phase that owns it starts.

## 1. Program workspace

Defined at the program level in [`ecosystem.md`](ecosystem.md). Each project is a separate repository.

```text
PSP-Development/
├── pspsdk/
├── raylib-psp/                 # local checkout: /home/psp/raylib-psp
├── psplink-next/
│   ├── psplink/
│   ├── usbhostfs/
│   ├── host-transport/
│   └── protocol/
├── pspprofiler/
│   ├── runtime/
│   ├── instrumentation/
│   ├── hardware-counters/
│   └── transport/
├── psp-graphics-lab/
│   ├── adapters/
│   ├── benchmarks/
│   ├── usbmark/
│   ├── experiments/
│   ├── assets/
│   └── results/
├── psp-performance-studio/
├── research/
│   ├── graphics-libraries/
│   ├── game-engines/
│   ├── emulators/
│   ├── firmware/
│   ├── usb/
│   └── profiling-tools/
├── toolchains/
├── hardware-tests/
├── documentation/
└── automation/
```

This tree is intentionally coarser than the Studio source layout. The `psp-performance-studio/` entry expands in section 2.

### Developer host layout

One developer account (`psp`) owns the workspace and both toolchains. The SDKs live outside the repository:

```text
/home/psp/
├── psp-performance-studio/
├── pspdev/ -> toolchains/pspdev     # compatibility symlink
└── toolchains/
    ├── pspdev/
    └── vitasdk/
```

Use `scripts/env-psp.sh` or `scripts/env-vita.sh`; never source both in one shell. See [ADR-0006](decisions/0006-dual-target-and-toolchains.md).

## 2. Studio source layout

This is the authoritative layout for this repository. It is proposed in [`architecture.md`](architecture.md) and repeated in `AGENTS.md` at the repository root.

```text
psp-performance-studio/
├── core/                       # portable C++20, no GUI or target dependency
│   ├── device/                 # discovery, session, reconnection
│   ├── telemetry/
│   ├── transport/              # USB abstraction, link scheduling
│   ├── protocol/               # framing, capabilities, schema
│   ├── time/                   # device/host clock correlation
│   ├── quality/                # provenance, rate, drops, staleness
│   ├── profiler/
│   ├── ge/
│   ├── vfpu/
│   ├── media/
│   ├── memory/
│   ├── cache/
│   ├── symbols/
│   ├── recorder/
│   ├── replay/
│   ├── benchmarks/
│   └── app/                    # facade used by front ends and CLI
├── platform/                   # UI and platform integration
│   ├── windows/                # win32/, direct2d/, directwrite/, composition/, widgets/
│   ├── linux/
│   └── macos/
├── target/                     # device-specific code
│   ├── psp/
│   │   ├── profiler/
│   │   ├── plink-extensions/
│   │   └── usbmark/
│   └── vita/                   # Phase 9
│       ├── profiler/
│       └── transport/
├── tools/                      # host-side developer utilities
│   ├── cli/
│   ├── usbmark/
│   ├── trace-analyzer/
│   └── simulator/
├── plugins/                    # example plugins, host only (csv-export)
├── third_party/                # pinned source only; no build outputs
├── tests/
└── docs/                       # this documentation site
```

Root files:

```text
psp-performance-studio/
├── CMakeLists.txt
├── CMakePresets.json
├── cmake/
│   └── toolchains/             # psp.cmake, vita.cmake
├── mkdocs.yml
├── requirements-docs.txt
├── scripts/
│   ├── env-psp.sh
│   ├── env-vita.sh
│   ├── check-toolchains.sh
│   └── serve-docs.sh
├── README.md
├── AGENTS.md
├── psp-performance-studio-full-architecture.md
├── psp-development-chat.md
├── psp-development-chat-image.png
└── docs/
```

## 3. Minimal Sprint 0 layout

Sprint 0 creates only what it needs. See [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md).

```text
psp-performance-studio/
├── .github/workflows/          # build.yml, docs.yml
├── .gitignore
├── CMakeLists.txt
├── CMakePresets.json
├── cmake/
│   └── toolchains/             # psp.cmake, vita.cmake
├── core/
│   ├── CMakeLists.txt
│   ├── include/pspstudio/
│   └── src/
├── target/
│   ├── psp/                    # first target backend
│   └── vita/                   # Phase 9 stub
├── tools/
│   └── cli/
│       ├── CMakeLists.txt
│       └── main.cpp
├── tests/
│   └── CMakeLists.txt
├── scripts/
│   ├── env-psp.sh
│   ├── env-vita.sh
│   ├── check-toolchains.sh
│   └── serve-docs.sh
└── docs/
```

`core/telemetry`, `core/protocol`, `tools/usbmark` and similar directories appear when their sprint starts.

## 4. Sibling checkout layout

Checkouts stay outside this repository. See [`checkouts.md`](checkouts.md).

```text
~/
├── psp-performance-studio/     # this repository
├── pspdev/                     # PSPDEV toolchain
├── pspsdk/                     # optional source checkout
├── psplinkusb/                 # public upstream for the link
├── raylib-psp/                 # project raylib-psp checkout
├── psp-profiler/               # local/private, confirm
├── psp-gplab/                  # local/private, confirm
├── ppsspp/                     # optional reference
└── uofw/                       # optional reference
```

The exact paths are environment-specific. Record them, with commit hashes, in [`checkouts.md`](checkouts.md) and in measurement manifests.

## 5. When each directory appears

| Path | First phase | Notes |
|---|---|---|
| `CMakeLists.txt`, `cmake/`, `core/app/`, `tools/cli/`, `tests/` | Phase 0 | Headless skeleton and first test |
| `core/protocol/`, `core/time/`, `core/quality/` | Phase 0 | Protocol/trace v0, time model, provenance |
| `tools/simulator/` | Phase 0 | Synthetic capture/replay |
| `cmake/toolchains/`, `scripts/env-*.sh`, `scripts/check-toolchains.sh` | Phase 0 | PSP and Vita toolchain selection |
| `target/psp/`, `tools/usbmark/` | Phase 0–1 | PSP target agent and USB baseline |
| `target/psp/usbmark/` | Phase 0 | Device-side USB probe |
| `target/psp/memprobe/` | Phase 0 | Allocation ladder: what a PSPLink-loaded module can allocate |
| `target/psp/telemetry/` | Phase 0–1 | Telemetry spike agent |
| `target/psp/channelprobe/` | Phase 1 | Compares `host0:` delivery strategies |
| `target/psp/profprobe/` | Phase 2 | User-mode read of the reported profiler block |
| `target/psp/kernelprobe/` | Phase 2 | Proves kernel privilege and reads the block at kernel level |
| `target/psp/gu-scene/` | Phase 2 | Fixed GU scene, instrumented by link-time `--wrap` |
| `core/telemetry/`, `core/transport/`, `core/device/`, `core/recorder/`, `core/replay/`, `tools/trace-analyzer/` | Phase 1 | Transport, capture, recorder, replay |
| `target/psp/plink-extensions/` | Phase 1 | Transport extensions if needed |
| `core/profiler/`, `core/symbols/` | Phase 2 | SDK instrumentation, CPU, symbols |
| `core/ge/` | Phase 3 | GE counters and frame timeline |
| `core/memory/`, `core/vfpu/`, `core/media/`, `core/cache/` | Phase 4 | Remaining subsystems |
| `core/benchmarks/` | Phase 5 | Studio-side benchmark integration |
| `platform/linux/` | Phase 6 | Qt 6 reference front end (offscreen-verified) |
| `platform/windows/` | Phase 7 | Production Windows UI (Win32/Direct2D) |
| `platform/macos/` | Phase 7 | macOS front end |
| `target/vita/` | Phase 9 | Vita backend and transport |
| `third_party/` | First external dependency | Pinned, licensed, no build outputs |

## 6. Rules

- One project per repository; do not turn this repository into a monorepo of checkouts.
- `core/` stays portable and has no GUI, platform UI or device-specific dependency.
- `platform/` consumes the core; it does not own measurement logic.
- `target/` is device-specific: `target/psp` or `target/vita`; `tools/` is host-side.
- Source at most one SDK environment per shell: `env-psp.sh` or `env-vita.sh`, never both.
- Keep SDKs under `/home/psp/toolchains`; never inside the repository.
- `third_party/` contains pinned source and licenses, never build outputs or SDK binaries.
- Do not commit `build/`, `site/`, traces, logs, `ai-memory.db*` or checkouts.
- Create directories when their phase starts; do not scaffold speculative empty trees.
- Keep documentation file names lowercase kebab-case and core component names lowercase.
- A layout change updates this page, [`architecture.md`](architecture.md), `AGENTS.md` at the repository root and [`memory-map.md`](memory-map.md).

## 7. Links

- [`ecosystem.md`](ecosystem.md) — program workspace and workstreams.
- [ADR-0006](decisions/0006-dual-target-and-toolchains.md) — dual-target strategy and shared toolchain root.
- [`architecture.md`](architecture.md) — Studio components and source layout.
- [`checkouts.md`](checkouts.md) — verified repositories and sibling layout.
- [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) — minimal Sprint 0 tree.
- [`delivery-model.md`](delivery-model.md) — how phases and sprints relate.
