# Sprint 1 — USB Baseline

> **Status:** In progress · **Phase:** 0 · **Dates:** started 2026-11-28 (one week)
> **Previous:** [Sprint 0 — Kickoff](sprint-00-kickoff.md) · **Next:** [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md)

## Goal

Measure what the PSP USB link actually delivers through the same PSPLink/USBHostFS stack the product will use, before designing telemetry rates, capture windows or Remote Screen around assumptions.

## Readiness

- Sprint 0 has produced the CMake skeleton, test harness, CLI and the `usbmark` contract.
- Both consoles are accessible:
  - **PSP Street / ARK-5 / 64 MB** — PID `0x1CA`, port **10000**, 333/166 MHz, ~51 MiB free.
  - **PSP-1000 / ARK-4 / 32 MB** — PID `0x1C9`, port **11000**, 222/111 MHz, ~764 KiB free.
- Both `usbhostfs_pc` bridges are already running. Do not start a second bridge for the same PID.
- Phase 0 measures **through PSPLink/USBHostFS**, not raw USB. The target is to characterise the transport the product will actually use.
- Agent privilege is already decided: user-mode first, optional kernel PRX ([ADR-0008](../decisions/0008-target-agent-privilege.md)).
- Sprint 0 closed: protocol/trace v0 is reviewed and frozen where it must be ([`../specs/protocol-trace-v0-review.md`](../specs/protocol-trace-v0-review.md)), and the transport is audited ([`../transport-audit.md`](../transport-audit.md)).
- `usbmark` parses and validates the contract command today; `usbmark --device psp-street --port 10000 --direction read --block 64K --duration 30s --repeats 3` exits 0 and echoes the resolved plan. No transfer is issued yet.

## Demo

A live `usbmark` run on the Street showing sustained throughput, round-trip latency and behavior while control traffic is active; the same key points repeated on the PSP-1000 for compatibility.

## `usbmark` contract

Host CLI:

```bash
usbmark \
  --device psp-street \
  --port 10000 \
  --direction read \
  --block 64K \
  --duration 30s \
  --repeats 3 \
  --output results/psp-street-usb.json
```

Flags:

| Flag | Meaning |
|---|---|
| `--device` | Label recorded in the result; `psp-street` or `psp-1000` |
| `--port` | PSPLink base port (`10000` or `11000`) |
| `--direction` | `read`, `write` or `duplex` |
| `--block` | Transfer block size; `1K`, `4K`, `16K`, `64K`, up to `1M` where supported |
| `--duration` | Measurement window |
| `--repeats` | Independent runs; minimum 3 |
| `--output` | JSON result path |

Device probe:

- Lives under `target/psp/usbmark/` and runs as a homebrew through PSPLink.
- Reads/writes a known pattern over `host0:` using the existing bridge.
- Timestamps with the device monotonic clock.
- Writes a JSON/TSV result to `host0:` and reports sequence gaps.
- A control ping is measured separately with `pspsh -p <port> -e "echo ping"` while bulk traffic runs; label it as control-plane responsiveness, not raw link RTT.

Bridge rules:

- Use the existing `usbhostfs_pc` processes; one per PID and base port.
- If a benchmark needs exclusive interface access, stop the bridge cleanly after `pspsh exit`; never kill it mid-transfer.
- Do not run two bridges for the same PID.

## Committed scope

| ID | Task | Owner | Size | State | Acceptance |
|---|---|---|---|---|---|
| S1-01 | Implement `tools/usbmark` host CLI | psp | M | In progress | Argument contract implemented and tested; transfer engine and JSON summary outstanding |
| S1-02 | Build the device-side probe | psp | M | Ready | Runs through PSPLink on ports 10000/11000; known pattern; sequence gaps reported |
| S1-03 | Measure the packet-size matrix | psp | M | Ready | Both PSPs; 1/4/16/64 KiB read, up to 1 MiB write, 4 MiB aggregate; 3 repeats |
| S1-04 | Measure control responsiveness under load | psp | M | Ready | Control ping p50/p95 recorded while bulk runs; labelled as control-plane latency |
| S1-05 | Record the baseline | psp | S | Ready | `docs/measurements/` entry for both devices with environment, hashes, method and raw logs |
| S1-06 | Validate the user-mode probe path | psp | M | Ready | Probe runs on both PSPs without kernel privileges; kernel-only needs documented with ADR-0008 |
| S1-07 | Revise protocol limits with measured values | psp | S | Ready | Max frames, rate assumptions and QoS budgets updated from evidence |
| S1-08 | Groom Sprint 2 | psp | S | Ready | Sprint 2 backlog is Ready |

## Measurement matrix

At minimum, record on both devices:

| Dimension | Values |
|---|---|
| Device | PSP Street (port 10000), PSP-1000 (port 11000) |
| Payload size | 1 KiB, 4 KiB, 16 KiB, 64 KiB read; up to 1 MiB write; 4 MiB aggregate transfer |
| Direction | Host→device, device→host |
| Concurrency | Bulk alone; bulk plus control ping |
| Repetition | At least 3 runs per point |
| Duration | Long enough to exclude startup; record the window |
| Metrics | Sustained MiB/s, p50/p95/p99, errors, resets, drops, control latency |

Do not report a single run as a throughput result. The published [case study](../analysis/psp-neural-networks.md) measured 22.81 MiB/s read and 14.90 MiB/s write for a 4 MiB transfer; reproduce or refute it on both consoles.

## Stretch

- Run the native GU and raylib-psp adapter stubs on both devices and record frame time.
- Add a saturation test that intentionally exceeds the link and verifies drop reporting.
- Add a clean link-loss and reconnect test.

## Out of scope

- Telemetry stream implementation.
- Trace recording.
- Remote Screen.
- Raw-USB benchmarking outside the PSPLink/USBHostFS stack.
- Final protocol tuning beyond the measured limits.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Existing `usbhostfs_pc` bridges own the USB interfaces | Cannot start a second bridge | Use the existing bridge; stop cleanly only if exclusive access is required | Open |
| Bridge killed mid-transfer | PSP side left mid-operation | Close `pspsh` first; never kill `usbhostfs_pc` abruptly | Open |
| USB driver or cable instability | Noisy results | Repeat runs; record resets; change cable/host port | Open |
| Host OS scheduling noise | Latency outliers | Record host load; use multiple runs | Open |
| Control traffic starves | Feature unusable under load | Measure explicitly; apply QoS design | Open |
| PSP-1000 has very little free memory | Probe allocation may fail | Keep the probe small; report allocation failure; no 512 KiB assumption | Open |

## Decisions needed

| Decision | Adopted | Needed by | ADR |
|---|---|---|---|
| Agent privilege | User-mode first; optional kernel PRX | S1-06 | [ADR-0008](../decisions/0008-target-agent-privilege.md) |
| Benchmark transport | PSPLink/USBHostFS, not raw USB | S1-01 | Record in sprint |
| Initial telemetry budget | Derived from measured throughput | S1-07 | Update protocol spec |
| Bulk capture policy | Opt-in, credit-gated | S1-07 | [ADR-0005](../decisions/0005-usb-link-qos.md) |

## Evidence and artifacts

- Measurement file under [`../measurements/`](../measurements/README.md):
- Raw logs:
- Per-device result JSON:
- Device identity and commit hashes:
- Control-ping results:
- Protocol spec updates:

## Definition of Done

- [ ] `usbmark` host tool builds and runs headlessly.
- [ ] Device probe runs through PSPLink on both ports.
- [ ] Throughput and latency matrix recorded for both PSPs with repetitions.
- [ ] Control responsiveness measured under bulk load.
- [ ] No unexplained packet loss or reset.
- [ ] User-mode probe path validated; kernel-only needs recorded.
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
- [Hardware matrix](../hardware.md)
- [Checkout matrix](../checkouts.md)
- [Measurement policy](../measurements/README.md)
- [Protocol spec](../specs/protocol.md)
- [USB QoS decision](../decisions/0005-usb-link-qos.md)
- [Target-agent privilege](../decisions/0008-target-agent-privilege.md)
- [Target runtime](../specs/target-runtime.md)
