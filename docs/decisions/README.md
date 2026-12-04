# Architecture Decision Records

> **Status:** Living · **Last updated:** 2026-11-24

An Architecture Decision Record (ADR) captures one decision, the context that forced it, and what it costs. ADRs are the binding memory of this project.

## Index

| ADR | Title | Status |
|---|---|---|
| [0001](0001-core-gui-separation.md) | The measurement core must not depend on any GUI | Accepted |
| [0002](0002-host-side-recording.md) | Host-side rolling recording with a small device safety buffer | Proposed |
| [0003](0003-windows-first-native-ui.md) | Windows-first native UI with a portable core | Proposed |
| [0004](0004-measurement-provenance.md) | Provenance is part of every metric sample | Accepted |
| [0005](0005-usb-link-qos.md) | The shared USB link is scheduled with priority classes | Proposed |
| [0006](0006-dual-target-and-toolchains.md) | Design for PSP and Vita; PSP first; one account and shared toolchain root | Accepted |
| [0007](0007-v1-scope-and-support-baseline.md) | V1 scope and support baseline | Accepted |
| [0008](0008-target-agent-privilege.md) | Target agent privilege | Accepted |
| [0009](0009-core-deployment-model.md) | Core deployment model | Accepted |
| [0010](0010-cpu-profiling-method.md) | CPU profiling method and profiler block | Accepted |
| [0011](0011-trace-format.md) | Trace format | Accepted |
| [0012](0012-transport-reliability.md) | Transport reliability | Accepted |
| [0013](0013-telemetry-and-retention-budgets.md) | Telemetry, buffer and retention budgets | Accepted |
| [0014](0014-shared-target-instrumentation.md) | Shared target instrumentation | Accepted |
| [0015](0015-vfpu-canonical-benchmark.md) | Canonical VFPU benchmark | Accepted |
| [0016](0016-distribution-and-licensing-gate.md) | Distribution and licensing gate | Accepted |
| [0017](0017-flow-control-on-file-channel.md) | Flow control on a file channel: drop and report, credits deferred | Accepted |
| [0018](0018-sampling-requires-kernel.md) | CPU sampling requires a kernel module; the profiler block is dead | Accepted |
| [0019](0019-sampling-deferred.md) | PC sampling is deferred; instrumentation is the profiling method | Accepted |
| [0020](0020-ui-order-model-first.md) | UI order: model and Qt reference front end first; Win32 shell in Phase 7 | Accepted |

## Status values

| Status | Meaning |
|---|---|
| **Proposed** | Under discussion; implementation may begin behind a flag, but the decision is not binding. |
| **Accepted** | Binding. Changing it requires a new ADR that supersedes it. |
| **Superseded** | Replaced by a later ADR; kept for history. |
| **Rejected** | Considered and not adopted; kept so the reasoning is not repeated. |

## When to write one

Write an ADR when a choice:

- constrains more than one component;
- is expensive to reverse;
- resolves a repeated debate;
- changes a previously accepted decision;
- trades one quality (cost, portability, fidelity) against another.

Do not write one for naming a variable or choosing a local helper.

## Template

```markdown
# ADR-NNNN: Title

> **Status:** Proposed · **Date:** YYYY-MM-DD · **Supersedes:** none

## Context

What forces the decision? What is true today?

## Decision

What we will do, stated in the present tense.

## Consequences

What becomes easier, what becomes harder, and what must be enforced.

## Alternatives considered

What else was plausible, and why it lost.

## Links

Related ADRs, specs and documents.
```

## Rules

1. One decision per ADR.
2. Never edit an accepted decision to change its meaning; write a new ADR and mark the old one **Superseded**.
3. Add every new ADR to this index and to [`../memory-map.md`](../memory-map.md).
4. Keep the date of the decision, not of the last typo fix.
5. An ADR may be short. Clarity beats ceremony.
