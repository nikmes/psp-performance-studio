# ADR-0006: Dual-target strategy and shared toolchain layout

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The project is currently PSP-first, but PS Vita is a natural second target: same homebrew community, overlapping graphics and performance questions, and a host application that could serve both.

PSP and Vita are not the same target:

- PSP uses Allegrex/MIPS, the GE and PSPLink/PSPDEV;
- Vita uses ARM Cortex-A9, GXM/GPU, VitaSDK and a different transport/privilege model.

The current machine has the Vita SDK under `/home/psvita`, owned by the `psvita` user. `/home/psvita` is `drwxr-x--- psvita:psvita`, so the `psp` user cannot read it. Building both targets by switching users would also break access to `/home/psp`, Git/SSH keys, editor state and the project workspace.

The project has one developer and one shared workspace. The cost of retrofitting device identity, build presets and target backends later is higher than designing for both now.

## Decision

1. **One developer account** (`psp`) owns the workspace.
2. **SDKs live outside the repository** under `/home/psp/toolchains/`:
   - `/home/psp/toolchains/pspdev`
   - `/home/psp/toolchains/vitasdk`
   The existing `/home/psp/pspdev` may remain and be linked as `toolchains/pspdev` until a clean move is justified.
3. **Separate environment scripts** (`scripts/env-psp.sh`, `scripts/env-vita.sh`). Never source both in one shell. Use separate shells, `direnv`, or explicit CMake toolchain files.
4. **Separate build presets and output directories**: `build/psp`, `build/vita`, `cmake/toolchains/psp.cmake`, `cmake/toolchains/vita.cmake`.
5. **The core stays device-agnostic.** Device-specific code lives in `target/psp/` and `target/vita/`. The protocol carries a device type and capability set. Metric IDs are target-scoped; cross-target comparison is invalid unless the metric definition and method match.
6. **PSP is the v1 reference target.** Vita gets an early feasibility spike after the PSP transport/protocol path is proven, and a full target backend in Phase 9.
7. The `/home/psvita` user may remain for other purposes, but it is not part of the build. The Vita SDK must be readable by `psp` (moved or group-accessible).

## Consequences

Easier:

- one account for the repo, editor, Git/SSH, docs and USB tooling;
- both toolchains available without user switching;
- reproducible per-target builds;
- a second target can be added without forking the core.

Harder:

- discipline is required: never source both SDK environments, and keep target code out of the core;
- the Vita SDK must be relocated or made readable;
- the protocol and trace metadata must carry target identity from the start;
- CI needs two build jobs and possibly two hardware runners.

Enforcement:

- `scripts/check-toolchains.sh` verifies both SDK roots without modifying them;
- `scripts/env-psp.sh` and `scripts/env-vita.sh` refuse to run with the other SDK active;
- CMake toolchain files set compilers explicitly;
- the protocol spec carries `device_type` and target-scoped metrics;
- the repository structure document names `target/psp` and `target/vita`.

## Alternatives considered

- **Separate `/home/psp` and `/home/psvita` users.** Rejected: home permissions block cross-access, and switching users breaks Git/SSH, editor state, docs and USB groups. It is appropriate for untrusted builds or shared machines, not one developer.
- **Both SDKs installed directly under `/home/psp` root.** Workable, but a dedicated `toolchains/` root is cleaner and easier to move or share with CI.
- **SDKs inside the project repository.** Rejected: large, license-sensitive, and contaminates search, Git and packaging.
- **PSP-only.** Rejected: the host core and protocol would need a second retrofit later; designing for two targets now is cheaper.

## Links

- [`../repository-structure.md`](../repository-structure.md)
- [`../checkouts.md`](../checkouts.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`../phases.md`](../phases.md)
- [`../sprints/sprint-00-kickoff.md`](../sprints/sprint-00-kickoff.md)
