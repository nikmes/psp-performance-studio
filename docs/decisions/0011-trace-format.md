# ADR-0011: Trace format

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

Recordings need random access, compression, crash recovery and long-term reproducibility. Perfetto and Chrome trace JSON are useful visualization/export targets, but neither is designed as the native storage container for this pipeline.

## Decision

- The native recording format is the **custom binary PSPTRACE container** defined in the trace spec: chunks, CRC32C, optional zstd, index and footer.
- Perfetto, Chrome trace JSON and CSV are **export adapters**, not the native format.
- The format is versioned; readers handle older minor versions and reject incompatible majors.
- Finalized traces are immutable; partial traces are recoverable and marked partial.
- Export adapters are developed after the native path works.

## Consequences

Easier: random access, compact storage, crash recovery, deterministic replay.

Harder: we own the format and its compatibility; export tooling is separate work.

Enforcement: trace spec, round-trip/recovery tests and versioning rules.

## Alternatives

- Perfetto as native storage: rejected; wrong fit for raw capture and sharing.
- Chrome trace JSON: rejected; verbose and weak for binary payloads.
- Hybrid native plus external chunks: rejected for v1; complexity.

## Links

- [`../specs/trace-format.md`](../specs/trace-format.md)
- [`../architecture.md`](../architecture.md)
- [`../testing-strategy.md`](../testing-strategy.md)
