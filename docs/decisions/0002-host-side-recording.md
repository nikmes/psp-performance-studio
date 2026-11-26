# ADR-0002: Host-side rolling recording with a small device safety buffer

> **Status:** Proposed · **Date:** 2026-11-24 · **Supersedes:** none

## Context

The memo proposes streaming the Flight Recorder to the host so the PSP does not reserve large amounts of memory for history. That is correct: PSP main memory is 32 MB on the PSP-1000 and 64 MB on the PSP-2000/3000, with a portion reserved or volatile depending on firmware and mode.

However, "no device history" is too absolute. Two failure modes lose the evidence that matters most:

- the USB link drops or the host sleeps, so in-flight samples disappear;
- the application faults, and the target agent must emit final data while the system is unstable.

A small bounded buffer on the device can cover both, provided it never competes with the application's own memory in a meaningful way.

## Decision

- Long history lives in a rolling buffer on the host.
- The target agent keeps a small, configurable ring buffer for link gaps and crash flush. The proposed default is 256 KB–1 MB, tuned in Phase 0 against real workloads.
- The buffer is bounded and preallocated. It must not grow dynamically during capture.
- On a crash, a kernel or exception-handler path attempts a time-bounded flush over USB, then falls back to a Memory Stick dump if the link is unavailable.
- The trace records whether the tail was flushed completely, partially or not at all.

## Consequences

Easier:

- the final seconds survive intermittent link loss and application faults;
- reconnect can resume without discarding the gap;
- crash evidence is available even when the host was not recording.

Harder:

- target memory budget and initialization order must account for the buffer;
- crash-flush code must be small and robust enough to run in a degraded system;
- the trace format must represent partial tails and gaps honestly.

Enforcement:

- The target agent's memory footprint is measured and documented in [`../specs/target-runtime.md`](../specs/target-runtime.md).
- The crash path is tested with a forced fault in Phase 1.
- Drop and truncation flags are mandatory in the trace.

## Alternatives considered

- **Host-only recording (memo's literal proposal).** Simple, but loses the crash tail and any data during link gaps.
- **Large on-device history.** Rejected: directly reduces the application's usable memory and is unnecessary given host storage.
- **Memory Stick logging as the primary path.** Slower, wears storage, and complicates synchronization; kept only as a crash fallback.

## Links

- [`../specs/target-runtime.md`](../specs/target-runtime.md)
- [`../specs/trace-format.md`](../specs/trace-format.md)
- [`../specs/protocol.md`](../specs/protocol.md)
