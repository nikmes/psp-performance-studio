# ADR-0012: Transport reliability

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The USB link can stall, drop or reconnect. PSPLink may expose reliable control but telemetry is high-rate and lossy. Generic retransmission would add latency and complexity to every stream.

## Decision

- **No generic transport-level retransmission.**
- Control traffic uses the PSPLink reliable channel (or bounded ACK/retry if that channel is unavailable).
- Telemetry and bulk objects are **best effort**: sequence numbers, explicit drop reports, reconnect as a new session.
- The host represents gaps honestly; it never fabricates samples.
- Bulk objects are credit-gated and may be delayed, not silently truncated.
- If PSPLink exposes a reliable control channel, use it; do not build a second reliability layer.

## Consequences

Easier: low latency, simple telemetry path, honest loss reporting.

Harder: telemetry gaps are normal and must be handled by analysis/UI; bulk capture may be delayed.

Enforcement: protocol credits/sequence rules, drop-report tests, reconnect tests.

## Alternatives

- Retransmit everything: rejected; latency and complexity.
- No reliability for control: rejected; commands and heartbeats need it.

## Links

- [`../specs/protocol.md`](../specs/protocol.md)
- [`../decisions/0005-usb-link-qos.md`](0005-usb-link-qos.md)
- [`../phases.md`](../phases.md)
