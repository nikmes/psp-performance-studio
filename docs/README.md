# PSP Performance Studio — Documentation

> **Status:** Sprint 0 in progress. The headless CMake skeleton, CLI, one test and CI exist; measurement features are not implemented. Every architectural statement here is a proposal unless it is recorded as an accepted decision.

PSP Performance Studio is a planned native development environment for PlayStation Portable (PSP) homebrew. It brings hardware telemetry, CPU/GPU profiling, USB diagnostics, flight recording and reproducible performance benchmarking into one host application connected to physical PSP hardware through PSPLink Next / USBHostFS Next.

The measurement engine is a platform-independent C++20 core. The Windows, Linux and macOS front ends are consumers of that core, and so are the command-line tools and CI. The core must remain usable without any GUI.

## Start here

| If you want to… | Read |
|---|---|
| Understand what the project is | [`project-overview.md`](project-overview.md) |
| Understand where it is going | [`vision.md`](vision.md) |
| Understand the mature ecosystem aim | [`ecosystem.md`](ecosystem.md) |
| Check the hardware matrix | [`hardware.md`](hardware.md) |
| Read the raylib-psp promise | [`raylib-psp.md`](raylib-psp.md) |
| See the planned sequence of work | [`phases.md`](phases.md) |
| Understand how program, phases and sprints relate | [`delivery-model.md`](delivery-model.md) |
| See the current phase and blockers | [`status.md`](status.md) |
| Plan or start a sprint | [`sprints/README.md`](sprints/README.md) |
| Check out the upstream repositories | [`checkouts.md`](checkouts.md) |
| Study reference implementations | [`analysis/README.md`](analysis/README.md) |
| Browse graphics library research | [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) |
| Record measured evidence | [`measurements/README.md`](measurements/README.md) |
| Understand the system design | [`architecture.md`](architecture.md) |
| See the repository structure | [`repository-structure.md`](repository-structure.md) |
| Understand the interface direction | [`ui.md`](ui.md) |
| Check hardware facts and external sources | [`references.md`](references.md) |
| Find any document | [`memory-map.md`](memory-map.md) |
| Know what has been decided | [`decisions/README.md`](decisions/README.md) |
| Read the contracts | [`specs/protocol.md`](specs/protocol.md), [`specs/measurement-methods.md`](specs/measurement-methods.md), [`specs/trace-format.md`](specs/trace-format.md), [`specs/target-runtime.md`](specs/target-runtime.md), [`specs/benchmarking.md`](specs/benchmarking.md) |
| Know what is risky or unresolved | [`risks.md`](risks.md), [`open-questions.md`](open-questions.md) |
| Check terminology | [`glossary.md`](glossary.md) |

## Current repository layout

```text
psp-performance-studio/
├── README.md                                # Project entry point
├── AGENTS.md                                # Rules for agents working in this repository
├── mkdocs.yml                               # Documentation site configuration
├── requirements-docs.txt                    # Documentation tooling versions
├── psp-performance-studio-full-architecture.md  # Original design memo (rationale)
├── psp-development-chat.md                  # Reconstructed discussion export (source material)
├── psp-development-chat-image.png           # Screenshot referenced by the chat export
├── docs/                                    # Maintained project documentation
│   ├── index.md                             # Served documentation home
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
│   ├── testing-strategy.md
│   ├── risks.md
│   ├── open-questions.md
│   ├── glossary.md
│   ├── contributing.md
│   ├── checkouts.md
│   ├── analysis/                            # Reference implementation studies
│   ├── decisions/                           # Architecture Decision Records
│   ├── measurements/                        # Measured evidence
│   ├── specs/                               # Normative drafts
│   └── sprints/                             # Sprint plans and template
└── ai-memory.db*                            # Local MCP server state; not project source
```

CMake and Ninja build the host skeleton and cross-compile the core for PSP and Vita. The product is still early: only the version CLI and one test exist.

## Local preview

```bash
pip install -r requirements-docs.txt
./scripts/serve-docs.sh
```

The launcher always binds `0.0.0.0:9001`. For a local-only preview, `mkdocs serve` defaults to `127.0.0.1:8000`. Use `mkdocs build --strict` to validate the site without serving it.

## Documentation rules

1. Every document starts with a status line and a last-updated date.
2. Every new or moved document must be added to [`memory-map.md`](memory-map.md) in the same change.
3. A decision is recorded as an ADR under `docs/decisions/`. A contract is recorded as a spec under `docs/specs/`. Do not bury either in prose.
4. Say "proposed" when something is a proposal, and "implemented" only after verifying it in the tree.
5. Synthetic or demo data must be labelled as synthetic. Never present it as measured hardware data.
6. Documentation is written in English, with lowercase kebab-case file names.

## The original design memo

`psp-performance-studio-full-architecture.md` at the repository root is the memo that started this project. It is retained for rationale and narrative and is not part of the served documentation site. It is **not** the current source of truth where it conflicts with an accepted ADR or an accepted spec under `docs/`. The mapping between its chapters and the maintained documents is in [`memory-map.md`](memory-map.md).
