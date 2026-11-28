# ADR-0007: V1 scope and support baseline

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The project has a broad long-term ecosystem aim, but v1 needs a bounded target or it will not ship. Open questions Q-01, Q-03, Q-07, Q-08, Q-12 and Q-14 all constrain that boundary.

## Decision

- V1 supports **homebrew built with PSPSDK and the instrumented runtime**. Arbitrary retail binaries, kernel interception of unmodified commercial games and asset redistribution are out of scope.
- V1 is **Windows 10+ x64**. Linux Qt and macOS front ends are Phase 7.
- V1 supports **one validated PSP model and CFW/HEN baseline**. The exact model, motherboard revision and firmware are recorded in Sprint 0. The matrix expands only after a configuration is tested.
- PSP-2000/3000 **64 MB** configurations are supported where the firmware exposes the memory. The session records the actual usable pool; 32 MB remains the baseline.
- **Remote Screen** is not in v1; it is Phase 7 under the USB QoS policy.
- The **plugin/extension API** is not in v1; a stable ABI is a prerequisite, targeted for Phase 7.
- Metric identity is target-scoped; PSP and Vita metrics are never merged without matching definitions.

## Consequences

Easier: a testable v1, honest support claims, one hardware baseline, no retail-binary legal ambiguity.

Harder: users with untested models/firmware get a clear unsupported message; remote screen and plugins wait.

Enforcement: `project-overview.md`, `delivery-model.md`, optional-feature gates and the Phase 0 hardware record.

## Alternatives

- Support every model/firmware immediately: rejected; untested claims.
- Retail binary profiling: rejected for v1; kernel/legal complexity.
- Ship Remote Screen or plugins in v1: rejected; transport and ABI risk.

## Links

- [`../project-overview.md`](../project-overview.md)
- [`../delivery-model.md`](../delivery-model.md)
- [`../phases.md`](../phases.md)
- [`../specs/protocol.md`](../specs/protocol.md)
