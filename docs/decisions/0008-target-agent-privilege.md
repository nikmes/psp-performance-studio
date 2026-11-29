# ADR-0008: Target agent privilege

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The PSP target agent can run as a user-mode module or as a kernel PRX. Kernel access enables exception handling, thread scheduling and memory-pool views, but raises firmware and trust requirements. A case study reports user-mode audio capture working on modern CFW, so user mode is more capable than older ports assumed.

## Decision

- Start with a **user-mode agent**.
- Add an **optional kernel PRX** only for capabilities that cannot be obtained in user mode: exception interception, scheduling/thread data and certain memory-pool views.
- Baseline telemetry, counters and the recorder must work without kernel privileges.
- Kernel-assisted features are opt-in, documented and reported as such in the session.
- If the PSP v1 path proves a kernel module is mandatory, write a superseding ADR before changing the baseline.

> **Amendment, 2026-11-29.** The evidence this ADR asked for now exists: the
> profiler block reads zero at kernel privilege, and a 2 KiB kernel module loads
> and runs on ARK-5. CPU sampling therefore uses a kernel module under
> [ADR-0018](0018-sampling-requires-kernel.md); everything else stays user-mode.

## Consequences

Easier: wider firmware compatibility, simpler installation, fewer trust warnings.

Harder: crash dumps and some scheduling/memory views may be limited or require the optional module.

Enforcement: `specs/target-runtime.md` privilege matrix and the protocol capability set.

## Alternatives

- Kernel-only agent: rejected for v1; higher barrier and risk.
- User-mode only forever: rejected; loses crash evidence and kernel-only data.

## Links

- [`../specs/target-runtime.md`](../specs/target-runtime.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`0006-dual-target-and-toolchains.md`](0006-dual-target-and-toolchains.md)
