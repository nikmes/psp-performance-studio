# Sprint 3 — Live channel and handshake

> **Status:** Ready · **Phase:** 1 · **Dates:** TBD (one week)
> **Previous:** [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md) · **Next:** Sprint 4 — Recorder

## Goal

Turn the spike into a live agent the host can start, configure and stream from without stopping the console, and prove that a session survives a slow or stalled reader.

## Readiness

- Protocol and trace v0 are frozen with conformance vectors (Sprint 2).
- The spike agent runs on hardware: 30 s at 60 Hz, 0.23 % write share, exact drop reconciliation.
- The host decodes frames and writes traces (`capture --frames`).
- Measured transport: 27 MiB/s read / 10.6 MiB/s write at 64 KiB; 512 KiB largest allocation block; 768 KiB free in a PSPLink module's context.
- Console access requires the user's approval for each session (`AGENTS.md` 14).

## The open question this sprint must answer

The spike writes frames to `host0:/telemetry/frames.bin` and closes the file at
the end. A file's size is recorded on close, so the host cannot read a
growing recording in place. Phase 1 needs a live path.

Candidates, to be decided by measurement in S3-01, not by preference:

| Candidate | What it needs | Risk |
|---|---|---|
| Periodic close and reopen | Nothing new; the host tails a new file per interval | Reopen cost per interval; a gap at every boundary |
| One file per frame | Trivial on the device | Hundreds of files; host watch complexity |
| A second `host0:` root as a ring of slots | Fixed filenames, agent reuses slots | Host must detect slot reuse without races |
| The PSPLink shell's own byte stream | `pspsh` can run commands, not stream | Not a data channel |

The sprint starts by measuring the first three, because the answer decides the agent's architecture and cannot be guessed from the protocol.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S3-01 | Decide the live channel by measurement | psp | M | — | Ready | Each candidate measured for latency to first readable byte, bytes/s sustained, and loss at the boundary; one adopted with numbers in the measurement file |
| S3-02 | Implement the session handshake | psp | M | S3-01 | Ready | `HELLO`/`HELLO_ACK`/`CAPS`/`CONFIG`/`ACK` payloads in `core/protocol` and the agent; version mismatch and bad config rejected with the right error code; round-trip tests |
| S3-03 | Live telemetry through the chosen channel | psp | L | S3-01, S3-02 | Ready | Host starts the agent, configures streams, and receives samples without stopping the console; a session is closed cleanly from the host |
| S3-04 | Survive a stalled reader | psp | M | S3-03 | Ready | Reader paused for N seconds: agent drops by policy, reports each gap once, resumes without a session restart |
| S3-05 | Recorder writes while capturing | psp | M | S3-03 | Ready | `capture` writes a PSPTRACE as samples arrive, not from a finished file; a killed capture leaves a readable partial |
| S3-06 | Record the live baseline | psp | S | S3-04, S3-05 | Ready | Measurement file with latency, sustained rate, drop behaviour and overhead for both consoles |
| S3-07 | Groom Sprint 4 | psp | S | S3-06 | Ready | Sprint 4 backlog Ready per the Definition of Ready |

## Implementation order

1. **S3-01 first.** Every other task depends on how bytes reach the host. Measuring three candidates is cheaper than building the wrong one.
2. **S3-02 in parallel** with S3-01: the handshake payloads are pure code and do not depend on the channel.
3. **S3-03** once both land: this is the first time the agent is driven by the host rather than by a request file.
4. **S3-04** immediately after: a live channel that cannot report a stall is not usable for telemetry.
5. **S3-05** then wraps the recorder around the live stream.
6. **S3-06, S3-07** close the sprint.

## Measurement plan for S3-01

For each candidate, on the Street:

| Metric | How |
|---|---|
| Latency to first readable byte | Device timestamp at write, host clock at first successful read |
| Sustained rate | Bytes delivered to the host over 30 s |
| Boundary loss | Samples written during a rollover, counted by sequence |
| Cost on the device | Time in file operations, as the spike already reports |

Record all four in `docs/measurements/YYYY-MM-DD-live-channel.md`. A candidate that wins on rate but loses samples at every boundary is not a win.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| No candidate streams cleanly through `host0:` | Phase 1 needs a different transport decision | Measure all three before designing further; if all fail, write an ADR for a different channel | Open |
| `host0:` file semantics differ per CFW | Channel behaves differently on the two consoles | Measure on both; record firmware with each result | Open |
| Handshake scope grows into full capability negotiation | Sprint slips | Implement only what capture needs: version, identity, stream config, credits | Open |
| Console sessions interrupt the user's work | Blocked approvals | Batch device work into one session per sprint, announced in advance | Accepted |
| Drop policy is untested against a real stall | Live data looks clean but is not | S3-04 is a first-class task, not a stretch | Open |

## Decisions

| Decision | Adopted | Needed by | Record |
|---|---|---|---|
| Live channel | By measurement, S3-01 | S3-03 | Measurement file plus ADR if it changes the transport decision |
| Drop policy under stall | Drop oldest, report once per gap | S3-04 | Protocol §9 |
| Handshake minimum | Version, identity, stream config | S3-02 | Protocol §7–§8 |
| Recorder writes during capture | Yes; partial files are the fallback | S3-05 | Trace spec §5 |

## Definition of Done

- [ ] The live channel is chosen with measurements, not preference, and recorded.
- [ ] Handshake payloads implemented and tested, including rejection paths.
- [ ] The host can start, configure and stop a session without touching the console.
- [ ] A stalled reader produces reported gaps and the session survives.
- [ ] `capture` writes a trace while capturing; a killed capture opens as partial.
- [ ] Live baseline recorded for at least the Street, with the PSP-1000 if accessible.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Sprint 4 backlog Ready.

## Links

- [Phase 1 overview](phase-1.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Target runtime](../specs/target-runtime.md)
- [Transport audit](../transport-audit.md)
- [Telemetry spike measurement](../measurements/2026-11-28-telemetry-spike.md)
- [Sprint process](README.md)
