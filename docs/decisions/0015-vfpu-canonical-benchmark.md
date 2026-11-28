# ADR-0015: Canonical VFPU benchmark

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

VFPU performance claims vary with workload, transpose handling and toolchain. The benchmark suite needs one canonical microbenchmark before it can compare implementations.

## Decision

- The canonical VFPU microbenchmark is a **4×4 matrix multiply**.
- Run scalar and VFPU modes on the same data.
- Report cycles per operation, effective FLOP/s and scalar→VFPU speedup.
- State whether transpose cost is included; a library may pay transpose-in/out while inline asm does not.
- Add a representative vector workload later; it does not replace the 4×4 baseline.
- Hardware evidence only; emulator numbers are not equivalent.

## Consequences

Easier: a stable comparison point for pspla, openTRI, raylib-psp and hand-written VFPU code.

Harder: 4×4 matmul is not representative of every VFPU workload; additional workloads are still needed.

Enforcement: benchmarking spec, PSP-GPLab suite and report template.

## Alternatives

- Vector ops only: rejected; misses matrix-heavy engines.
- Mixed workload only: rejected; hard to compare.
- Emulator benchmark: rejected for performance claims.

## Links

- [`../specs/benchmarking.md`](../specs/benchmarking.md)
- [`../analysis/graphics-libraries.md`](../analysis/graphics-libraries.md)
- [`../analysis/psp-neural-networks.md`](../analysis/psp-neural-networks.md)
