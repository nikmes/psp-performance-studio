# PSP Performance Studio

> **Status:** Sprint 2 in progress. Sprints 0 and 1 are closed. The frame codec, trace container, deterministic simulator, `capture`/`replay` CLI and the measured USB baseline exist. The device telemetry agent and UI are not implemented.

PSP Performance Studio is a planned native development environment for PlayStation Portable (PSP) homebrew. It combines hardware telemetry, CPU/GPU profiling, USB diagnostics, flight recording and reproducible performance benchmarking in one application, connected to physical PSP hardware through PSPLink Next / USBHostFS Next.

The measurement engine is a platform-independent C++20 core. Windows, Linux and macOS front ends consume it, as do command-line tools and CI. The core must never depend on a GUI.

## Documentation

Start with [`docs/index.md`](docs/index.md), or go directly to:

| Document | Purpose |
|---|---|
| [`docs/memory-map.md`](docs/memory-map.md) | Index of all project documents and where knowledge belongs |
| [`docs/project-overview.md`](docs/project-overview.md) | Problem, scope, audiences, constraints |
| [`docs/vision.md`](docs/vision.md) | Outcomes, principles, success criteria |
| [`docs/phases.md`](docs/phases.md) | Phases 0–7 with deliverables and exit criteria |
| [`docs/ecosystem.md`](docs/ecosystem.md) | Mature ecosystem aim, workstreams and program roadmap |
| [`docs/hardware.md`](docs/hardware.md) | PSP/Vita hardware matrix, roles, PSPLink ports and clocks |
| [`docs/raylib-psp.md`](docs/raylib-psp.md) | raylib-psp promise, subsystem commitments and acceptance criteria |
| [`docs/delivery-model.md`](docs/delivery-model.md) | How program, Studio phases and sprints relate |
| [`docs/status.md`](docs/status.md) | Current phase, active sprint, blockers and next gate |
| [`docs/analysis/graphics-libraries.md`](docs/analysis/graphics-libraries.md) | Graphics library research, benchmarks and experiments |
| [`docs/sprints/README.md`](docs/sprints/README.md) | Sprint cadence, phase-to-sprint map and Sprint 0–2 plans |
| [`docs/checkouts.md`](docs/checkouts.md) | Verified upstream PSP repositories and sibling layout |
| [`docs/analysis/README.md`](docs/analysis/README.md) | What to study in reference implementations and where findings go |
| [`docs/measurements/README.md`](docs/measurements/README.md) | Measured evidence policy and measurement template |
| [`docs/architecture.md`](docs/architecture.md) | System decomposition, time, provenance, USB QoS |
| [`docs/repository-structure.md`](docs/repository-structure.md) | Program, Studio, Sprint 0 and sibling repository layouts |
| [`docs/ui.md`](docs/ui.md) | Navigation, instrument widgets, visual identity, accessibility |
| [`docs/references.md`](docs/references.md) | External PSP hardware and reverse-engineering sources |
| [`docs/decisions/`](docs/decisions/README.md) | Architecture Decision Records |
| [`docs/specs/`](docs/specs/protocol.md) | Draft protocol, measurement, trace, target-runtime and benchmarking specs |
| [`docs/risks.md`](docs/risks.md), [`docs/open-questions.md`](docs/open-questions.md) | What could fail and what is still undecided |

The original design memo is [`psp-performance-studio-full-architecture.md`](psp-performance-studio-full-architecture.md). It is retained for rationale; where it conflicts with an accepted decision under [`docs/decisions/`](docs/decisions/README.md), the decision wins.

## Kickoff

The project starts with [Sprint 0 — Kickoff](docs/sprints/sprint-00-kickoff.md): repository bootstrap, verified checkouts, hardware/firmware confirmation, and a protocol/trace review. Sprint 1 measures the USB link; Sprint 2 freezes protocol and trace v0 and proves the headless pipeline.

The long-term aim is broader than Studio: an instrumented PSPSDK, high-performance raylib-psp, modern PSPLink/USBHostFS, PSPProfiler and PSP-GPLab forming one measurement-to-optimization loop. See [`docs/ecosystem.md`](docs/ecosystem.md).

## Ecosystem

| Project | Responsibility |
|---|---|
| PSPSDK | Modernized SDK and hardware access |
| raylib-psp (sibling at `../raylib-psp`) | High-performance graphics and game development |
| PSPLink Next | USB communication and remote debugging, including USBHostFS Next |
| PSPProfiler | On-device performance instrumentation |
| PSP-GPLab | Graphics and hardware benchmarks |
| PSP Performance Studio | Unified desktop development environment |

## Documentation site

The documentation is published as a MkDocs Material site:

```bash
pip install -r requirements-docs.txt
./scripts/serve-docs.sh
```

The launcher always binds `0.0.0.0:9001` and restarts the server if it exits. For a local-only preview, use `mkdocs serve` (defaults to `127.0.0.1:8000`). Validate the site with `mkdocs build --strict`.

## Toolchains

SDKs live outside the repository, under `/home/psp/toolchains`:

```text
/home/psp/toolchains/
├── pspdev/     # PSPDEV
└── vitasdk/    # VitaSDK
```

Select one target per shell:

```bash
source scripts/env-psp.sh
# or, in a different shell:
source scripts/env-vita.sh
./scripts/check-toolchains.sh
```

Never source both environment scripts in one shell. If the other SDK is active, run `unset PSPDEV` or `unset VITASDK` first, or start a clean shell. CMake toolchain files are under `cmake/toolchains/`.

## Repository layout

```text
psp-performance-studio/
├── README.md
├── AGENTS.md
├── mkdocs.yml                                     # Documentation site configuration
├── requirements-docs.txt                          # Documentation tooling versions
├── scripts/serve-docs.sh                          # Always-on docs server (0.0.0.0:9001)
├── scripts/ci-local.sh                            # Interim CI: build, test, docs, toolchains
├── core/                                          # Platform-independent C++20 core
├── tools/cli/                                     # psp-studio-cli
├── tools/usbmark/                                 # USB baseline harness (Sprint 1)
├── tests/                                         # doctest suite
├── target/psp/, target/vita/                      # Device-side backends
├── psp-performance-studio-full-architecture.md   # Original design memo
├── psp-development-chat.md                        # Reconstructed discussion export (source material)
├── psp-development-chat-image.png                 # Screenshot referenced by the chat export
├── docs/                                          # Maintained documentation
└── ai-memory.db*                                  # Local MCP server state; not source
```

The build system, tests and documentation site are real and runnable. The measurement features they will carry are not implemented; the intended stack, source layout and phased plan are documented under [`docs/`](docs/index.md).

## Building and testing

```bash
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug --output-on-failure
build/host-debug/tools/cli/psp-studio-cli --version
build/host-debug/tools/usbmark/usbmark --device psp-street --block 64K
build/host-debug/tools/cli/psp-studio-cli capture --simulator --output sim.psptrace --duration 10s
build/host-debug/tools/cli/psp-studio-cli replay sim.psptrace --summary
build/host-debug/tools/trace-analyzer/trace-analyzer verify sim.psptrace
```

One command runs everything CI checks:

```bash
./scripts/ci-local.sh   # host debug+release, both test suites, strict docs, toolchains
```

The hosted GitHub Actions workflow exists but is disabled until the account's billing is resolved; `ci-local.sh` is the interim gate and runs the same checks.

Cross-target core builds:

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

The product is still early: the CLI reports its version, and `usbmark` validates and echoes a measurement plan without issuing a transfer. Measurement, transport, recorder and UI features are not implemented.
