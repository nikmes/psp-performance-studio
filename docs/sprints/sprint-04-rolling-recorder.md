# Sprint 4 — Rolling recorder and crash safety

> **Status:** Ready · **Phase:** 1 · **Dates:** TBD (one week)
> **Previous:** [Sprint 3 — Live channel and handshake](sprint-03-live-channel.md) · **Next:** Sprint 5 — Replay, real workload, gate

## Goal

Make a capture safe to leave running: bounded disk, honest session boundaries, a readable prefix after a fault, and a flow-control story that matches what the channel can actually do.

## Scope boundary

Phase 1's remaining deliverables are the rolling host buffer, the device safety buffer with crash flush, priority classes and credits, and reconnection. This sprint covers those. **M1** and a real instrumented workload stay in Sprint 5, with the phase gate.

## Readiness

- Streaming recorder exists: `capture --watch <dir>` appends as frames arrive, deletes consumed files, flushes every 500 ms.
- Agent v3: sampler and writer threads, 256-slot ring, `DROP_REPORT` on overflow, verified on both lanes.
- Lane discipline: check → lock → work → unlock; lane B default, lane A under lock.
- Retention and trigger defaults are in [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md).

## Decisions this sprint must make

| Decision | Options | Recommendation | Needed by |
|---|---|---|---|
| Flow control on a file channel | Implement `CREDIT`; or drop-and-report only | **Drop-and-report only.** A file channel applies no backpressure, so credits would be decoration. Keep ADR-0005 as the design for a real USB API and record the deferral in an ADR | S4-01 |
| What crash flush can mean in user mode | Kernel PRX; or agent-side flush on stop | **Agent-side flush, limitation stated.** An application fault takes the agent with it, and user mode cannot catch it | S4-04 |
| Session identity in the trace | Timestamp only; or explicit marker records | **Marker record on `HELLO_ACK` and on a gap in frame sequence**, so two sessions never look like one | S4-02 |
| Rolling window default | ADR-0013's 7 days / 20 GiB; or minutes | Keep ADR-0013 for finalized traces, add a **configurable in-session window** so a soak cannot fill the disk | S4-03 |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S4-01 | Decide flow control for the file channel | psp | S | — | Ready | ADR accepted stating that credits are deferred because the channel has no backpressure; protocol §10 carries a note; no `CREDIT` frame is sent that cannot be honoured |
| S4-02 | Session markers and reconnect | psp | M | S4-01 | Ready | A marker record when `HELLO_ACK` arrives and when frame numbering jumps; killing and restarting the agent mid-capture produces two clearly separated sessions; no fabricated continuity |
| S4-03 | Rolling retention in the recorder | psp | M | — | Ready | `capture --retain <size|time>` deletes oldest **finalized** traces first; pinned traces and partials are never deleted automatically; test fills the window offline |
| S4-04 | Crash-safe device path | psp | M | S4-02 | Ready | Agent flushes its ring on stop; a mid-run session kill leaves a partial trace ending at a session marker; the application-fault limitation is written down, not implied |
| S4-05 | Ten-minute soak on lane B | psp | M | S4-03, S4-04 | Ready | 10 min at 60 Hz: zero unexplained samples, disk growth linear, replay reproduces the summary hash; drops, if any, are reported |
| S4-06 | Measure recorder overhead | psp | S | S4-05 | Ready | Host RSS, bytes per minute, chunk count and write share recorded in `docs/measurements/` against ADR-0013 |
| S4-07 | Groom Sprint 5 | psp | S | S4-06 | Ready | Sprint 5 plan Ready, including what "real workload" will mean and how the gate is judged |

## Implementation order

1. **S4-01 first.** It decides whether three later tasks carry credit machinery at all.
2. **S4-03 in parallel**: retention is pure host code and protects the soak.
3. **S4-02** next: markers are host-side but depend on the session policy.
4. **S4-04** then touches the agent; batch the device work into one locked session.
5. **S4-05** runs the soak with retention on.
6. **S4-06** measures during and after the soak; **S4-07** closes.

## Measurement plan

| Question | How |
|---|---|
| Does a long capture lose data silently? | 10 min soak; compare agent tick count, records in trace, and reported drops |
| Is disk growth bounded? | Bytes per minute, and the retention window actually deleting |
| Does a restart look like a restart? | Kill the agent, restart, inspect markers and session count |
| What does recording cost the host? | RSS, CPU time and write share during the soak |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Phase 1's wording expects credits, and this sprint may defer them | Gate dispute later | Write the ADR now, with the measured reason, and cite it at the gate | Open |
| An application fault kills the agent with the app | "Crash flush" promises more than user mode can deliver | State the limitation; leave the kernel path to a later ADR | Open |
| Retention deletes something the user wanted | Lost evidence | Only finalized traces, oldest first; partials and pinned traces excluded | Open |
| Soak fills the disk on a 20 GiB policy | Machine unusable | Run with a small configured window | Open |
| Device session collides with raylib-psp | Corrupted timings | Lane lock, check first, unlock on every path | Known |
| PSP-1000 has 298 KiB largest block | Agent plus buffers must fit | Keep the ring static; measure on lane A only under lock | Known |

## Definition of Done

- [ ] Flow-control ADR accepted; protocol note updated.
- [ ] Session markers implemented; restart produces two separated sessions.
- [ ] Retention deletes only finalized, unpinned traces, oldest first.
- [ ] Agent flushes on stop; a killed session leaves a partial with a marker.
- [ ] Ten-minute soak on lane B: zero unexplained samples, replay hash identical.
- [ ] Recorder overhead measured and written up.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Sprint 5 Ready.

## Links

- [Phase 1 overview](phase-1.md)
- [Phase definition](../phases.md)
- [ADR-0002 host-side recording](../decisions/0002-host-side-recording.md)
- [ADR-0005 USB link QoS](../decisions/0005-usb-link-qos.md)
- [ADR-0013 telemetry and retention budgets](../decisions/0013-telemetry-and-retention-budgets.md)
- [Trace format](../specs/trace-format.md)
- [Transport audit](../transport-audit.md)
- [Sprint process](README.md)
