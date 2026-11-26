# ADR-0005: The shared USB link is scheduled with priority classes

> **Status:** Proposed · **Date:** 2026-11-24 · **Supersedes:** none

## Context

The PSP exposes one USB link. Console traffic, file transfer, telemetry, bulk traces and optional Remote Screen video all compete for it. The memo treats USB as one component among many and lists Remote Screen as a navigation destination, but does not describe what happens when several features want the link at once.

The consequences of ignoring this are concrete:

- a full GE command trace can exceed available throughput and stall control traffic;
- Remote Screen can make telemetry unrepresentative or unusable;
- a dropped heartbeat can look like a device crash;
- a feature can appear to work in isolation and fail in combination.

## Decision

The transport schedules traffic in priority classes:

1. **Control** — handshake, commands, heartbeats, credits, errors. Reserved capacity; never dropped.
2. **Telemetry** — live counters and streams. Best effort; dropped oldest-first under pressure, with explicit reporting.
3. **Bulk** — GE traces, file transfer, Remote Screen frames. Only transmits when credits are available.

Rules:

- Phase 0 measures real throughput and latency before capture sizes are promised.
- Every bulk feature publishes an estimated bandwidth cost and is opt-in when it could starve telemetry.
- The device never blocks the application waiting for USB; it buffers within its bounded ring and reports drops.
- The UI shows link utilization and which class is consuming it.
- A capture that requires more than the measured budget is refused or reduced, not silently degraded.

## Consequences

Easier:

- control remains responsive under load;
- feature combinations behave predictably;
- users can see why a capture was truncated;
- benchmark traffic can be isolated from interactive traffic.

Harder:

- the protocol needs credits and class accounting;
- features cannot assume unlimited bandwidth;
- Remote Screen and GE tracing need explicit capture modes;
- the scheduler must be tested under synthetic saturation.

Enforcement:

- The protocol implements class credits; see [`../specs/protocol.md`](../specs/protocol.md).
- A saturation test runs in Phase 0/1.
- Bulk features have a documented cost in their spec.

## Alternatives considered

- **First-come, first-served.** Simple, but lets a bulk capture starve control and telemetry.
- **Separate physical links.** The PSP has one USB port; not possible.
- **Drop telemetry before control in the application.** Too late: the decision must be in the transport, not each feature.
- **No bulk features.** Overly restrictive; triggered GE capture and Remote Screen are valuable when scheduled.

## Links

- [`../architecture.md`](../architecture.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`../specs/benchmarking.md`](../specs/benchmarking.md)
- [`../risks.md`](../risks.md)
