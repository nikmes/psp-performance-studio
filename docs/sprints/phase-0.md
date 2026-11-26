# Phase 0 — Research and foundations

> **Status:** Planned · **Sprints:** 0–2 · **Phase definition:** [Phases](../phases.md)

Prove what the hardware and link can deliver, and consolidate the reference workspace, before promising features.

Parallel from this phase: pin the checkouts, audit PSPLink/USBHostFS, and stub the native GU and raylib-psp graphics-lab adapters.

## Sprint sequence

| Sprint | Goal | Status |
|---|---|---|
| [0 — Kickoff](sprint-00-kickoff.md) | Repository bootstrap, checkouts, hardware and contract review | Planned |
| [1 — USB baseline](sprint-01-usb-baseline.md) | Measure throughput and latency before designing around them | Planned |
| [2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md) | Freeze the minimum contracts and prove the headless pipeline | Planned |

## Phase gate

Phase 0 closes when the USB baseline is measured, the checkout matrix is pinned, protocol and trace v0 are frozen, the headless CLI captures and replays a synthetic trace, and overhead budgets are measured. See [Phases](../phases.md) for the full exit criteria.

## Links

- [Sprint process](README.md)
- [Checkout matrix](../checkouts.md)
- [Measurements](../measurements/README.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
