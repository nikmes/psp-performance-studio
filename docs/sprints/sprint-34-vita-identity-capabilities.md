# Sprint 34 — Vita device identity and capability negotiation

> **Status:** Ready · **Phase:** 9 · **Dates:** after Sprint 33
> **Previous:** [Sprint 33 — toolchain, deploy, transport](sprint-33-vita-toolchain-transport.md) · **Next:** Sprint 35 — Vita telemetry live session

## Goal

Make a Vita session identify itself through the shared protocol — device type,
model, firmware, backend version and capabilities — and make the host store
that identity, show it, and refuse cross-target comparisons.

## Readiness

- `core/protocol/handshake.hpp` already carries `device_type` (`kDeviceTypePsp`
  default) and a 64-bit capability bitmap; the protocol spec reserves
  `device_type=2` for Vita.
- The trace format records device model/firmware as session metadata; the
  benchmark manifest carries a device block.
- Sprint 33 chose the transport and the privilege level (ADR-0021).
- The PSP handshake path is exercised by the live session and its tests.

## How it will work

| Concern | Decision |
|---|---|
| Agent handshake | reuse `core/protocol` from the Vita agent; no second codec |
| Device type | `2`; never inferred from an IP or a file extension |
| Identity fields | `device_type`, model, firmware, VitaCompanion version, backend version, capability bitmap |
| Capabilities | advertise only what the chosen privilege level can deliver; unknown bits are zero, not guessed |
| Metric scope | metric IDs are `(device_type, metric_id)`; the Vita registry starts with only metrics the agent measures |
| Host switch | `--device auto|psp|vita` on the CLI and the reference UI; `auto` trusts `HELLO_ACK`, never a port number |
| Trace metadata | device type and identity written into the trace session block and the benchmark manifest |
| Comparison guard | `compare_benchmarks` and the Benchmarks view refuse samples from different device types unless `method_id` and metric definition match; the refusal is a visible verdict, not a zero |
| Unknown fields | a host that does not know a Vita metric records it as opaque and does not invent units |
| Tests | fixture `HELLO_ACK` for Vita; refusal test for a mixed PSP/Vita comparison |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S34-01 | Agent HELLO/HELLO_ACK | vita | M | S33-04 | Ready | the agent answers a handshake with `device_type=2`, model, firmware, backend version and a capability bitmap; the host prints the same values; no field is invented when the device cannot provide it |
| S34-02 | Host device switch and identity | host | M | S34-01 | Ready | `--device auto` follows `HELLO_ACK`; `--device psp|vita` rejects a mismatch with a named error; the UI shows the target in the status bar and the trace view |
| S34-03 | Trace and manifest metadata | host | M | S34-01 | Ready | a recorded Vita session stores `device_type=2` and its identity; replay prints them; a PSP trace still loads unchanged; the trace-format spec documents the field |
| S34-04 | Comparison guard and tests | host | S | S34-03 | Ready | a PSP-vs-Vita comparison returns an explicit `incomparable` verdict with the reason; a same-target comparison still works; doctest and CTest cover both |

## Out of scope

- Telemetry streams and frame capture; Sprint 35.
- A Vita metric registry beyond the fields the agent actually measures.
- GUI redesign; the existing status bar and trace pages are enough.
- Cross-target performance claims of any kind.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Identity silently defaults to PSP | A Vita trace labelled as PSP poisons comparisons | The agent must send `device_type=2`; the host rejects a missing field in a Vita transport rather than defaulting | Planned |
| Trace format change breaks PSP replays | Old traces fail to load | Add an optional session field with a backward-compatible default; round-trip both fixtures | Planned |
| Capability bits exceed what userland can do | The host waits for data that never comes | Capabilities are derived from the ADR-0021 privilege level, with a test that an unadvertised feature is refused | Planned |

## Verification

- Host: doctest for handshake parsing and the comparison guard; CTest.
- Device: the agent's HELLO_ACK values compared with the values printed by the
  host; a mismatched `--device` produces the documented error.
- Traces: a Vita trace and a PSP trace both load; `replay` prints the correct
  identity for each.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- Agent handshake log and the host's printed identity.
- A Vita trace header and a PSP trace header side by side.
- Comparison-guard test output.

## Definition of Done

- [ ] Vita identity round-trips through the shared protocol.
- [ ] Trace/manifest metadata recorded and replayable.
- [ ] Cross-target comparison refused with a named reason.
- [ ] PSP traces and tests unchanged.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
