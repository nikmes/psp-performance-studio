# Sprint 35 — Vita telemetry live session

> **Status:** Ready · **Phase:** 9 · **Dates:** after Sprint 34
> **Previous:** [Sprint 34 — identity and capabilities](sprint-34-vita-identity-capabilities.md) · **Next:** Sprint 36 — recorder, replay and analysis

## Goal

Stream telemetry from the Vita into the Studio core, live, with the same
sequence, CRC, stale and drop semantics the PSP channel already has — without
forking the core.

## Readiness

- The transport and privilege level are chosen in Sprint 33 (ADR-0021); the
  identity handshake is in place from Sprint 34.
- Core already has: frame encode/decode, `LiveSession` state machine, trace
  import, stale threshold and quarantine accounting.
- The PSP file channel is the reference behaviour to match.

## How it will work

| Concern | Decision |
|---|---|
| Agent loop | a fixed-rate telemetry thread (60 Hz default), no per-frame heap allocation, buffers owned by the agent |
| Framing | `core/protocol` frames: sequence, CRC, stream id; heartbeat every 500 ms |
| Clock | HEARTBEAT/HEARTBEAT_ACK pairs give the offset; the host records it only from complete samples |
| Transport adapter | a `FrameSource` interface behind `LiveSession`: directory (PSP today) and Vita stream (new); the state machine stays shared |
| Start/stop | start after a successful handshake; stop flushes the final frame and marks the session |
| Drops | sequence gaps are counted, never smoothed; CRC failures are quarantined with a count |
| Stale | no frame for the threshold → `stale` with age; the UI shows it |
| Failure | missing agent, closed port, Wi-Fi loss and Vita sleep each produce a named error or state |
| Core isolation | the adapter lives in `core/transport`; no Vita headers, no platform socket types in core |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S35-01 | Agent telemetry loop | vita | M | S34-01 | Ready | the agent emits frames at the configured rate with sequence and CRC; a 60 s run produces no sequence gap and no CRC failure; CPU cost per frame is recorded |
| S35-02 | Vita frame source in the core | host | M | S35-01 | Ready | `LiveSession` accepts a Vita stream through a source interface; start/poll/stop and stale transitions are covered by an injected-clock test, same as the PSP path |
| S35-03 | Device run | vita | S | S35-02 | Ready | a ≥ 60 s session through the chosen transport records frames and records with 0 drops, 0 gaps; the trace verifies; identity is Vita |
| S35-04 | Failure modes | host | S | S35-02 | Ready | Wi-Fi loss, agent exit and a wrong IP each end in a named state/error; no case reports live with zero data, and no quarantined frame is silently dropped |

## Out of scope

- Recorder persistence and replay; Sprint 36.
- Analysis views over Vita metrics; Sprint 36.
- Kernel-assisted metrics; the privilege level may exclude them.
- Wi-Fi reconnection automation beyond a clean error and manual retry.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Wi-Fi jitter looks like drops | False drop reports | Sequence gaps are counted separately from late frames; heartbeat offset recorded; three runs | Planned |
| Agent allocation in the loop | The measurement changes the workload | Fixed buffers, no malloc in the frame path; assert with a counter | Planned |
| Core gains a platform dependency | The "no fork" criterion fails | Adapter uses plain byte buffers; a CI grep forbids Vita headers under `core/` | Planned |
| Port chosen by Sprint 33 conflicts with another service | Handshake fails | Port is a config value with a named default; the error says which port | Planned |

## Verification

- Host: the same live-session tests the PSP path uses, plus a Vita fixture
  stream; injected clock for stale.
- Device: 60 s run; sequence continuity; trace `verify`; identity printed.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- Agent source and its fixed-buffer proof (no `malloc` in the loop).
- Host test output for live/stale/stopped and the Vita fixture.
- Device trace and `verify` result.

## Definition of Done

- [ ] Vita frames stream into the shared `LiveSession`.
- [ ] Stale/drop/quarantine semantics match the PSP path.
- [ ] 60 s device run with 0 drops and a verifying trace.
- [ ] No Vita dependency under `core/`.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
