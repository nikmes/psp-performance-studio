# ADR-0014: Shared target instrumentation

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

PSPProfiler and PSP Performance Studio both need device-side instrumentation. Two agents would diverge in event schema, overhead behavior and firmware coverage.

## Decision

- Maintain **one shared target instrumentation core** used by PSPProfiler and Studio.
- Loaders and transport adapters may differ: PSPLink Next, PSPProfiler SDK embedding, benchmark harness.
- The shared core owns event identity, timestamps, ring buffers, crash handling and capability reporting.
- Studio owns host-side analysis, recording and visualization; PSPProfiler owns the reusable device SDK.
- No duplicate instrumentation agent is created.

## Consequences

Easier: one event schema, one overhead model, one firmware matrix, less duplicate work.

Harder: coordination between the two projects and a shared release process.

Enforcement: shared schema/versioning, cross-project tests, no second agent without an ADR.

## Alternatives

- Separate agents: rejected; guaranteed divergence.
- Studio-only agent: rejected; PSPProfiler needs the same data.

## Links

- [`../specs/target-runtime.md`](../specs/target-runtime.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`../ecosystem.md`](../ecosystem.md)
