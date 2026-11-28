# PSP Performance Studio

> **Status:** Sprint 0 in progress. The headless CMake skeleton, CLI, one test and CI exist; measurement features are not implemented.

PSP Performance Studio is a planned native development environment for PlayStation Portable (PSP) homebrew. It brings hardware telemetry, CPU/GPU profiling, USB diagnostics, flight recording and reproducible performance benchmarking into one application, connected to physical PSP hardware through PSPLink Next / USBHostFS Next.

The measurement engine is a platform-independent C++20 core. Windows, Linux and macOS front ends consume it, as do command-line tools and CI. The core must never depend on a GUI.

## Start here

| If you want to… | Read |
|---|---|
| Understand the project | [Project overview](project-overview.md) |
| Understand where it is going | [Vision](vision.md) |
| Understand the mature ecosystem aim | [Ecosystem](ecosystem.md) |
| Check the physical PSP/Vita matrix | [Hardware](hardware.md) |
| Read the raylib-psp promise | [raylib-psp promise](raylib-psp.md) |
| See the planned sequence of work | [Phases](phases.md) |
| Understand how program, phases and sprints relate | [Delivery model](delivery-model.md) |
| See the current phase and blockers | [Status](status.md) |
| Plan or start a sprint | [Sprint process](sprints/README.md) |
| Check out the upstream repositories | [Checkout matrix](checkouts.md) |
| Study techniques used by reference projects | [Reference implementation analysis](analysis/README.md) |
| Browse the graphics library research plan | [Graphics libraries](analysis/graphics-libraries.md) |
| Record or read measured evidence | [Measurements and evidence](measurements/README.md) |
| Understand the system design | [Architecture](architecture.md) |
| See the repository structure | [Repository structure](repository-structure.md) |
| Understand the interface direction | [UI and experience](ui.md) |
| Find any document | [Documentation memory map](memory-map.md) |
| Know what has been decided | [Decisions](decisions/README.md) |
| Read the contracts | [Specifications](specs/README.md) |
| Check hardware sources | [External references](references.md) |
| Know what is risky or unresolved | [Risks](risks.md), [Open questions](open-questions.md) |

## Project at a glance

- **Measurement engine:** headless C++20 core with no GUI dependency.
- **Mature aim:** instrumented PSPSDK, high-performance raylib-psp, modern PSPLink/USBHostFS, PSPProfiler and PSP-GPLab feeding one measure → analyze → optimize loop.
- **First production UI:** Windows native (Win32, Direct2D, DirectWrite, DirectComposition).
- **Device link:** PSPLink Next / USBHostFS Next over one shared USB link.
- **Flight Recorder:** rolling host-side history plus a small device safety buffer for crashes and link gaps.
- **Measurement integrity:** every metric carries provenance, rate and drop information.
- **First milestones:** M0 measures USB throughput and freezes the protocol/trace v0 in Phase 0; M1 captures and replays one real workload headlessly in Phase 1.
- **Current status:** Phase 0 planned; no active sprint. See [Status](status.md).

## Documentation rules

- A decision is recorded as an [ADR](decisions/README.md); a contract is recorded as a [spec](specs/README.md).
- Every document has a status and a last-updated date.
- Synthetic and replayed data is labelled; wiki and emulator behaviour is evidence to verify on hardware.
- The [memory map](memory-map.md) records what each document owns and where new knowledge belongs.

## Repository layout

```text
psp-performance-studio/
├── README.md                                # Project entry point
├── AGENTS.md                                # Rules for agents working in this repository
├── mkdocs.yml                               # Documentation site configuration
├── requirements-docs.txt                    # Documentation tooling versions
├── scripts/serve-docs.sh                    # Always-on docs server (0.0.0.0:9001)
├── psp-performance-studio-full-architecture.md  # Original design memo (rationale)
├── docs/                                    # Maintained documentation (this site)
│   ├── index.md
│   ├── memory-map.md
│   ├── project-overview.md
│   ├── vision.md
│   ├── ecosystem.md
│   ├── hardware.md
│   ├── raylib-psp.md
│   ├── delivery-model.md
│   ├── status.md
│   ├── phases.md
│   ├── architecture.md
│   ├── repository-structure.md
│   ├── ui.md
│   ├── references.md
│   ├── checkouts.md
│   ├── analysis/
│   ├── testing-strategy.md
│   ├── risks.md
│   ├── open-questions.md
│   ├── glossary.md
│   ├── contributing.md
│   ├── decisions/
│   ├── measurements/
│   └── sprints/
└── ai-memory.db*                            # Local MCP server state; not project source
```

## Local preview

```bash
pip install -r requirements-docs.txt
./scripts/serve-docs.sh         # always 0.0.0.0:9001
mkdocs build --strict           # validate the site
```

The launcher binds `0.0.0.0:9001` and restarts the server if it exits. For a local-only preview, use `mkdocs serve` (defaults to `127.0.0.1:8000`).

## Source of truth

The maintained documentation is this site. Its order of authority is: accepted ADRs, accepted specs, the project direction documents, and then the original design memo at the repository root. The memo is retained for rationale and is not part of the served site.

The repository entry point is `README.md` at the project root; the original memo is `psp-performance-studio-full-architecture.md`.
