# ADR-0010: CPU profiling method and profiler block

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

CPU hotpaths can be measured by PC sampling or instrumentation. Sampling has lower overhead but skid; instrumentation is accurate for call counts but changes timing. A case study reports a profiler register block at `0xBC400000`, but its semantics, privilege and emulator support are unverified.

## Decision

- **PC sampling is the default** CPU profiling mode.
- Instrumentation is **opt-in** and labelled high-cost.
- Phase 2 records measured overhead for both modes and updates the spec if needed.
- Phase 0/2 probes `0xBC400000`. If usable, it may replace sampling for CPU/stall counters; if not, sampling remains the baseline.
- No metric depends on the profiler block. "Unavailable" is a valid result.
- PPSSPP is not evidence for profiler behavior.

## Consequences

Easier: low-overhead default, honest fallback, no dependency on an undocumented block.

Harder: sampling skid must be documented; profiler-block work may produce nothing usable.

Enforcement: `specs/measurement-methods.md`, Phase 2 exit criteria and provenance.

## Alternatives

- Instrumentation default: rejected; timing distortion.
- Depend on the profiler block: rejected; unverified.
- Both by default: rejected; unnecessary overhead.

## Links

- [`../specs/measurement-methods.md`](../specs/measurement-methods.md)
- [`../analysis/psp-neural-networks.md`](../analysis/psp-neural-networks.md)
- [`../phases.md`](../phases.md)
