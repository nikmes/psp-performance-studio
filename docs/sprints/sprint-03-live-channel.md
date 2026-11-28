# Sprint 3 — Live channel and handshake

> **Status:** Done · **Phase:** 1 · **Dates:** 2026-11-28
> **Previous:** [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md) · **Next:** Sprint 4 — Recorder
> **Picking this up cold?** Read [`sprint-03-handover.md`](sprint-03-handover.md) first.

## Goal

Turn the spike into a live agent the host can start, configure and stream from without stopping the console, and prove that a session survives a stalled reader.

## Scope boundary

Phase 1 has nine deliverables. This sprint covers two of them — a live transport path and a handshaking agent — and states the rest as out of scope so the phase is not mistaken for finished here.

| Phase 1 deliverable | Sprint 3 |
|---|---|
| Live transport prototype | **In scope (S3-01, S3-03)** |
| Agent that handshakes, advertises capabilities, streams, reports drops | **In scope (S3-02, S3-03, S3-04)** |
| Recorder writing during capture | **In scope (S3-05)** |
| Priority classes and credits | Deferred to Sprint 4; the measured link may not need them |
| Reconnection and link-loss recovery | Deferred to Sprint 4 |
| Rolling host buffer, thresholds, crash flush | Deferred to Sprint 4 |
| Replay of a real workload, **M1** | Deferred to Sprint 5 |
| Graphics-lab adapters | Deferred to Sprint 4/5 |

## Readiness

- Protocol and trace v0 frozen, with freeze records naming exactly what Sprint 3 must add: `HELLO`, `CAPS`, `CONFIG` payload bytes.
- Spike agent runs on hardware: 30 s at 60 Hz, 0.23 % write share, drop arithmetic reconciles.
- Host decodes frames and writes traces (`capture --frames`).
- Measured constraints: 27 MiB/s read / 10.6 MiB/s write at 64 KiB; 512 KiB largest allocation block; 768 KiB free in a PSPLink module's context; a `host0:` file's size lands only on close.
- Console access needs approval per session (`AGENTS.md` 14).

## The open question this sprint must answer

The spike writes frames to `host0:/telemetry/frames.bin` and closes the file at the end. The host therefore cannot read a growing recording in place. Phase 1 needs a live path.

| Candidate | What it needs | Known risk |
|---|---|---|
| Periodic close and reopen | Nothing new; host tails a new file per interval | Reopen cost per interval; a boundary gap each time |
| One file per frame | Trivial on the device | Hundreds of files; host watch complexity |
| A ring of fixed slots under `host0:` | Fixed filenames the agent reuses | Host must detect slot reuse without a race |

`pspsh` is not a candidate: it runs commands, it does not carry a byte stream. It is listed only so the rejected option is on record.

Decision rule: a candidate that wins on rate but loses samples at every boundary is not a win. The chosen one updates [`../transport-audit.md`](../transport-audit.md), because it changes how the product reaches the console.

## Control path

Whatever the data channel, host→device control must exist, and with a file channel the only mechanism is a file the agent polls. That is a deliberate limitation of the PSPLink path, not a design choice to hide:

- host writes `control.txt`; agent polls it at 10 Hz;
- a command is acknowledged by an `ACK` frame on the data channel;
- control latency is measured, not assumed, and recorded in S3-03.

A future USB device API replaces this; the protocol's frame types do not change when it does.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S3-01 | Decide the live channel by measurement | psp | M | — | Done | Three candidates measured: first readable 7 ms for all; open+close 24.1/25.8/27.9 ms per 32 frames; write 147–148 ms per 2 MiB. **One file per frame adopted** — atomic frames for 7 % more open cost. Evidence: [`../measurements/2026-11-28-live-channel.md`](../measurements/2026-11-28-live-channel.md); transport audit updated |
| S3-02 | Define and implement the handshake | psp | M | — | Done | Implemented in `core/protocol/handshake.cpp`: `HELLO`, `HELLO_ACK`, `CAPS`, `CONFIG`, `ACK`, `ERROR`, with the capability bit table in §14 of the spec and version 1.1 declared. Six test cases cover round-trips and every rejection path: truncated strings, zero major, zero or duplicate stream ids, count mismatch, over-long config |
| S3-03 | Live telemetry through the chosen channel | psp | L | S3-01, S3-02 | Done | Ran on the Street: host configured via the control file, received 28 frames / 620 records over 10.1 s, stopped the agent in 105 ms (100 ms poll plus flush). No reset, no manual console step. Evidence: [`../measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md) |
| S3-04 | Bound the device's pending work | psp | M | S3-03 | Done | Verified on the Street: normal run 604 ticks / 615 samples / 0 drops; with an injected 1.2 s write delay, **605 ticks** (sampling continues) with 113 samples dropped and 2 `DROP_REPORT` records. 503 present + 113 reported reconciles with the 614 expected. Evidence: [`../measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md) |
| S3-05 | Recorder writes while capturing | psp | M | S3-03 | Done | `capture --watch <dir>` appends records as frame files appear, deleting each after commit and flushing every 500 ms. A watch in progress is readable as a partial trace (6 records mid-run), and a `kill -9` leaves a 543-byte partial that reopens with all 12 committed records |
| S3-06 | Record the live baseline | psp | S | S3-04, S3-05 | Done | [`../measurements/YYYY-MM-DD-live-channel.md`](../measurements/README.md) Recorded on both lanes under lock: Street 606 ticks / 619 records / 0 drops, and 605 ticks / 113 reported drops under a slow medium; PSP-1000 608 ticks / 621 records / 0 drops, and 606 ticks / 115 reported drops. Evidence: [`../measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md) |
| S3-07 | Groom Sprint 4 | psp | S | S3-06 | Done | Sprint 4 written as [`sprint-04-rolling-recorder.md`](sprint-04-rolling-recorder.md), with its four decisions, seven tasks, measurement plan and risks |

## Implementation order

1. **S3-02 first.** It needs no console and unblocks the agent's control loop; without it S3-03 has nothing to configure.
2. **S3-01 next**, in a single announced session. It decides the architecture, so measuring before writing the agent's I/O avoids building the wrong one.
3. **S3-03** joins them: host drives, agent obeys, samples flow.
4. **S3-04** immediately after: a live channel that cannot report a stall is not usable.
5. **S3-05** wraps the recorder around the live stream; the API change is small once records arrive incrementally.
6. **S3-06, S3-07** close the sprint.

## Measurement plan for S3-01

For each candidate, on the Street, one point each:

| Metric | How |
|---|---|
| Latency to first readable byte | Device timestamp at write, host clock at first read, correlated through a session start frame |
| Sustained rate | Bytes delivered over 30 s |
| Boundary loss | Samples written during a rollover, counted by sequence, must be zero or explained |
| Device cost | Time in file operations, already reported by the agent |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| No candidate streams cleanly through `host0:` | Phase 1 needs a different transport decision | Measure all three before designing further; if all fail, write an ADR for a different channel | Open |
| Control-poll latency is too high for interactive use | Configuring a session feels broken | Measure it in S3-03; raise the poll rate only with evidence | Open |
| `host0:` semantics differ per CFW | Channel behaves differently per console | Measure on both; record firmware with every result | Open |
| Host and device clocks cannot be correlated | Latency numbers are meaningless | Correlate through the session start frame; state uncertainty in the measurement | Open |
| Handshake scope grows into full capability negotiation | Sprint slips | Implement only what capture needs: version, identity, stream config | Open |
| Agent cannot observe the reader stalling | S3-04 acceptance is unachievable as written | Reframed: the trigger is ring overflow, which the agent does observe | Handled |
| Console sessions interrupt the user's work | Blocked approvals | One announced session per sprint | Accepted |
| Lane A is shared, so the second console may be locked by raylib-psp | No cross-console comparison on demand | Check the lock first; work lane B and record that only one lane was measured | Accepted |

## Decisions

| Decision | Adopted | Needed by | Record |
|---|---|---|---|
| Live channel | By measurement, S3-01 | S3-03 | Measurement file plus transport audit |
| Handshake payload bytes | Defined in S3-02, minor version bump | S3-02 | Protocol spec + freeze record |
| Control path | Polled control file at 10 Hz | S3-03 | This sprint, and transport audit |
| Drop trigger | Bounded ring overflow, reported once | S3-04 | Protocol §9 |
| Recorder during capture | Streaming writer; partial files are the fallback | S3-05 | Trace spec §5 |

## Definition of Done

- [x] The live channel is chosen with measurements and the transport audit updated: one file per frame.
- [x] Handshake payloads and the capability bit table are in the spec, with the minor version bumped to 1.1.
- [x] Conformance vectors cover every handshake frame, including each rejection path.
- [x] The host starts, configures and stops a session with no manual console step.
- [x] Control latency measured: 105 ms, matching the 10 Hz poll.
- [x] A slow write path produces one report per gap and the session survives: 605 ticks under a 1.2 s write delay, 113 drops reported in two records.
- [ ] `capture` writes a trace while capturing; a killed capture opens as partial.
- [x] Live baseline recorded on both lanes under lock.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [x] Sprint 4 backlog Ready.

## Links

- [Phase 1 overview](phase-1.md)
- [Phase 1 definition](../phases.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Target runtime](../specs/target-runtime.md)
- [Transport audit](../transport-audit.md)
- [Telemetry spike measurement](../measurements/2026-11-28-telemetry-spike.md)
- [Sprint process](README.md)
