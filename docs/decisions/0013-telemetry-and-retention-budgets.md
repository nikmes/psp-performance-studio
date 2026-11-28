# ADR-0013: Telemetry, buffer and retention budgets

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The device has limited memory and the host has finite disk. Defaults are needed before implementation, but the real rates must be measured on hardware. The case study suggests a 24-byte event at 1000 events/frame and 60 FPS is about 1.37 MiB/s before protocol overhead.

## Decision

Provisional defaults, validated in Sprint 1:

- **Scalar telemetry:** 60 Hz default per stream.
- **Event streams:** up to 1 kHz, configurable; not all enabled by default.
- **UI snapshots:** 30 Hz; the UI does not consume every sample.
- **Device ring buffer:** 512 KiB default; 128 KiB minimum and 1 MiB maximum on 32 MB devices. Up to 2 MiB on 64 MB devices if measured to fit.

> **Amendment, 2026-11-28.** Measured with `memprobe` on both consoles: a PSPLink-loaded module sees 768 KiB free and a 512 KiB largest block, and a 640 KiB allocation fails with `0x800200D9`. The 512 KiB default therefore cannot coexist with agent code on the PSPLink load path. Sprint 2 confirms the usable ring with the real agent; this ADR is revised at the Phase 0 gate rather than silently reinterpreted.
- **Host retention:** 7 days or 20 GiB, whichever comes first, configurable.
- **Pinned traces:** crash recordings and benchmark-threshold traces are retained until explicit user deletion.
- No silent deletion of crash evidence.

Sprint 1 updates these values from measured throughput and memory use.

## Consequences

Easier: a concrete starting point, bounded device memory, predictable disk use.

Harder: defaults may change after measurement; crash traces can consume disk until reviewed.

Enforcement: target-runtime memory budget, trace retention policy, recorder tests.

## Alternatives

- No defaults until measurement: rejected; blocks implementation.
- Large device ring: rejected; competes with the application.
- Pure time-based retention: rejected; disk exhaustion.

## Links

- [`../specs/target-runtime.md`](../specs/target-runtime.md)
- [`../specs/trace-format.md`](../specs/trace-format.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`../analysis/psp-neural-networks.md`](../analysis/psp-neural-networks.md)
