# ADR-0017: Flow control on a file channel — drop and report, credits deferred

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none · **Relates to:** [ADR-0005](0005-usb-link-qos.md), [ADR-0012](0012-transport-reliability.md), [ADR-0013](0013-telemetry-and-retention-budgets.md)

## Context

The protocol draft describes credit-based flow control: the host grants byte
credits per class, the device tracks what remains, bulk transmits only while
credit lasts (`protocol.md` §10). ADR-0005 builds priority classes on top of
the same idea.

The transport this project actually has is different. Telemetry leaves the
console as **one file per frame on `host0:`**. Measured in Sprint 3:

- a write returns as soon as the bytes are accepted; a host that stops reading
  does not slow the device by one byte;
- a slow medium costs time in the agent's writer thread, not in its sampler —
  that is what the 256-slot ring and the `DROP_REPORT` path exist for;
- the workload is 60 Hz scalars, roughly 3.8 KiB/s against a design budget of
  8 MiB/s read and 4 MiB/s write.

So a credit grant cannot be honoured or refused: there is no moment at which
the device must wait for permission, and no way for the host to revoke one.
Implementing credits here would mean the device decrementing a counter that
never gates anything, then either violating its own accounting or dropping
anyway — a control loop that only describes itself.

## Decision

**Drop-and-report is the only flow control in protocol v1.1.**

- The device keeps a bounded ring, drops the oldest sample when it is full, and
  reports each gap once as `DROP_REPORT` with the first missing sequence and a
  count. Sequence numbers make the loss visible to the host.
- **`CREDIT` (0x09) is unused in v1.1.** A sender must not emit it; a receiver
  that meets one must ignore it and continue, so the frame stays reserved for a
  transport that can act on it.
- `CAPS` advertises no credit capability, and this ADR adds none. No peer can
  be told a capability the device cannot honour.
- Priority classes remain the design for a transport with queuing or
  backpressure (ADR-0005 stays **Proposed**). On the file channel, class
  separation is a matter of **published rate budgets** — the recorder refuses or
  reduces a capture that would exceed the measured budget rather than trying to
  schedule what it cannot queue.

## Alternatives considered

| Alternative | Why rejected |
|---|---|
| Credits granted through a polled control file | Adds a poll interval of latency, still cannot revoke, and gates nothing: the agent writes regardless |
| Blocking writes to create backpressure | Measured: a 1.2 s write delay thinned the sample stream from 600 ticks to 120 while reporting `dropped=0`. Blocking is how data disappears silently |
| Removing `CREDIT` from the protocol | The frame costs one byte in a table and removing it would be a breaking change later; reserving it is free |
| Deferring the decision until a USB API exists | The sprint needs an answer now, and "drop and report" is already implemented and measured |

## Consequences

- The agent stays simple: no credit state, no grant path, no accounting to get
  wrong. Its correctness rests on the ring, the drop counter and the sequence.
- The honest failure mode of a slow medium is **reported loss**, not delay.
- A future bulk feature could starve telemetry. The mitigation is a budget
  check in the recorder and a published cost per feature, not a credit scheme
  that cannot bind.
- Revisit when either holds: a USB device API with backpressure exists, or a
  measured workload loses samples at the agreed rate without the ring being
  full.

## Evidence

- [`measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md) — the slow-medium run: 605 ticks, 113 reported drops, on both lanes.
- [`transport-audit.md`](../transport-audit.md) — `host0:` semantics, write cost, absence of backpressure.
- Protocol §10 carries the amendment this ADR requires.
