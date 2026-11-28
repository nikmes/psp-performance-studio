# Phase 0 — Research and foundations

> **Status:** Done · **Sprints:** 0–2 · **Phase definition:** [Phases](../phases.md) · **Gate:** passed 2026-11-28

Prove what the hardware and link can deliver, and consolidate the reference workspace, before promising features.

## Readiness

| Area | State |
|---|---|
| Git and remote | Ready — private GitHub repository, `main` clean |
| Toolchains | Ready — PSP and Vita verified under `/home/psp/toolchains` |
| Hardware | Ready — Street 64 MB ARK-5 (port 10000), PSP-1000 32 MB ARK-4 (port 11000), Vita Phase 9 |
| Contracts | Ready — protocol/trace drafts and ADR-0007 through ADR-0016 |
| Test/build defaults | Adopted — doctest, C++20, host/psp/vita presets, GitHub Actions |
| Open blockers | Exact model revisions and CFW version strings; PSPLink Next fork path (not required for Phase 0 baseline) |

The three sprint files contain the task-level acceptance criteria, implementation order and evidence list.

## Sprint sequence

| Sprint | Goal | Status |
|---|---|---|
| [0 — Kickoff](sprint-00-kickoff.md) | Repository bootstrap, checkouts, hardware and contract review | **Done** |
| [1 — USB baseline](sprint-01-usb-baseline.md) | Measure throughput and latency through PSPLink/USBHostFS on both PSPs | **Done** |
| [2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md) | Freeze the minimum contracts and prove the headless pipeline | **Done** |

## Phase gate

Phase 0 closes when:

- both PSPs are recorded and accessible (ports 10000/11000);
- the USB baseline is measured on both with the environment captured;
- protocol and trace v0 are frozen with conformance vectors;
- the headless CLI captures, records and replays a synthetic trace;
- the hardware telemetry spike runs at the measured rate;
- overhead budgets are measured;
- the checkout matrix is pinned;
- the Phase 1 backlog is Ready.

## Gate result (2026-11-28)

| Criterion | Result | Evidence |
|---|---|---|
| Both PSPs recorded and accessible | Met | [`../hardware.md`](../hardware.md); both answered over ports 10000/11000 |
| USB baseline measured on both | Met | [`../measurements/2026-11-28-usb-baseline-psp-street.md`](../measurements/2026-11-28-usb-baseline-psp-street.md) and the PSP-1000 file |
| Protocol and trace v0 frozen with conformance vectors | Met | Freeze records in both specs; `tests/protocol_frame_test.cpp`, `tests/protocol_payload_test.cpp` |
| Headless CLI captures, records, replays | Met | `capture --simulator`, `capture --frames`, `replay`, `trace-analyzer verify` |
| Hardware telemetry spike at the measured rate | Met | [`../measurements/2026-11-28-telemetry-spike.md`](../measurements/2026-11-28-telemetry-spike.md) |
| Overhead budgets measured | Met, with a limit | Host 231k records/s; device 0.23 % write share. CPU accounting is not available in user mode |
| Checkout matrix pinned | Met | [`../checkouts.md`](../checkouts.md) |
| Phase 1 backlog Ready | Met | [`sprint-03`](sprint-03-live-channel.md) |

Two limitations carried into Phase 1, recorded rather than smoothed over:
device CPU overhead is unmeasured (only I/O time was observable), and the live
channel through `host0:` is unproven — that is Sprint 3's first task.

## Evidence at the gate

- `docs/measurements/` USB baseline for both devices.
- Protocol round-trip and fuzz results.
- Trace recovery and replay determinism results.
- Hardware telemetry spike log.
- Checkout commit hashes and toolchain versions.
- Updated `docs/status.md` and this phase page.

## Links

- [Sprint process](README.md)
- [Hardware matrix](../hardware.md)
- [Checkout matrix](../checkouts.md)
- [Measurements](../measurements/README.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Delivery model](../delivery-model.md)
