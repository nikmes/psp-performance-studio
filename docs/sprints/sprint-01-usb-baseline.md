# Sprint 1 — USB Baseline

> **Status:** Planned · **Phase:** 0 · **Dates:** TBD
> **Previous:** [Sprint 0 — Kickoff](sprint-00-kickoff.md) · **Next:** [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md)

## Goal

Measure what the PSP USB link actually delivers before designing telemetry rates, capture windows or Remote Screen around assumptions.

## Demo

A live `usbmark` run showing sustained throughput, round-trip latency and behavior while control traffic is active.

## Committed scope

| ID | Task | Owner | Size | Acceptance |
|---|---|---|---|---|
| S1-01 | Implement `tools/usbmark` host CLI | TBD | M | Configurable payload sizes, duration and repetition; prints a machine-readable summary |
| S1-02 | Build a device-side throughput/latency probe | TBD | M | Runs through PSPLink; echoes or streams a known pattern; reports sequence gaps |
| S1-03 | Measure the packet-size matrix | TBD | M | At least 1 KiB, 4 KiB, 16 KiB and 64 KiB read cases, up to 1 MiB write cases, plus a 4 MiB transfer; multiple repetitions |
| S1-04 | Test control responsiveness under load | TBD | M | Heartbeats/control commands remain responsive while bulk traffic runs |
| S1-05 | Record the baseline | TBD | S | `docs/measurements/` entry with environment, commit hashes, method and raw logs |
| S1-06 | Decide initial target-agent privilege | TBD | M | ADR recorded: user-mode first, kernel, or hybrid |
| S1-07 | Revise protocol limits with measured values | TBD | S | Max frames, rate assumptions and QoS budgets updated from evidence |
| S1-08 | Groom Sprint 2 | TBD | S | Sprint 2 backlog is Ready |

## Measurement matrix

At minimum, record:

| Dimension | Values |
|---|---|
| Payload size | 1 KiB, 4 KiB, 16 KiB, 64 KiB read; up to 1 MiB write; 4 MiB aggregate transfer |
| Direction | Host→device, device→host |
| Concurrency | Bulk alone; bulk plus heartbeats; bulk plus control |
| Repetition | At least 3 runs per point |
| Duration | Long enough to exclude startup; record the window |
| Metrics | Sustained MiB/s, p50/p95/p99 latency, errors, resets, drops |

Do not report a single run as a throughput result. A published [case study](../analysis/psp-neural-networks.md) measured 22.81 MiB/s read and 14.90 MiB/s write for a 4 MiB transfer; reproduce or refute it on our setup.

## Stretch

- Run the native GU and raylib-psp adapter stubs on hardware and record frame time.
- Add a saturation test that intentionally exceeds the link and verifies drop reporting.
- Add a simple cable/link-loss recovery test.

## Out of scope

- Telemetry stream implementation.
- Trace recording.
- Remote Screen.
- Final protocol tuning beyond the measured limits.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| PSPLink Next fork differs from public upstream | Measurements may not match the target stack | Confirm path in Sprint 0; record commit | Open |
| Only one PSP model available | Results may not generalize | Record model; defer others | Open |
| USB driver or cable instability | Noisy results | Repeat runs; record resets; change cable/host port | Open |
| Host OS scheduling noise | Latency outliers | Record host load; use multiple runs | Open |
| Control traffic starves | Feature unusable under load | Apply QoS design; test explicitly | Open |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Agent privilege | User-mode, kernel PRX, hybrid | S1-06 | ADR required |
| Initial telemetry budget | Fractions of measured throughput | S1-07 | Record in protocol spec |
| Bulk capture policy | Always opt-in, credit-gated | S1-07 | ADR-0005 already proposes the rule |

## Evidence and artifacts

- Measurement file under [`../measurements/`](../measurements/README.md):
- Raw logs:
- Device identity and commit hashes:
- Protocol spec updates:

## Definition of Done

- [ ] `usbmark` host tool builds and runs headlessly.
- [ ] Device probe runs through the confirmed PSPLink stack.
- [ ] Throughput and latency matrix recorded with repetitions.
- [ ] Control responsiveness verified under bulk load.
- [ ] No unexplained packet loss or reset.
- [ ] Agent privilege decision recorded.
- [ ] Protocol limits updated from measured values.
- [ ] Sprint 2 backlog is Ready.
- [ ] `mkdocs build --strict` passes if docs changed.

## Retrospective

### Worked

-

### Did not work

-

### Actions

-

## Links

- [Sprint process](README.md)
- [Checkout matrix](../checkouts.md)
- [Measurement policy](../measurements/README.md)
- [Protocol spec](../specs/protocol.md)
- [USB QoS decision](../decisions/0005-usb-link-qos.md)
- [Target runtime](../specs/target-runtime.md)
