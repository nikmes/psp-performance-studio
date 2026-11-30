# Sprint 11 — Timeline, stall classification and the Phase 3 gate

> **Status:** Ready · **Phase:** 3 · **Dates:** after Sprint 10
> **Previous:** [Sprint 10 — Triggered GE list capture](sprint-10-ge-list-capture.md) · **Next:** Phase 4 — Memory, VFPU, Media Engine and cache

## Goal

Put CPU iteration time, GE list content and the cost of getting the data to the
host on one time base, classify a stall whose cause is known, and close Phase 3
on evidence.

## What is measurable, and what is not

`sceGuSync` measures the CPU's wait for the list, not GE busy time. The GE-side
number would need the GE interrupt and a completion timestamp per list, which no
sprint has built. This sprint therefore builds a **CPU-and-list timeline** and
labels the GE side as inferred from list content, never as measured. The gate
text says so rather than letting a reader assume more.

## How it will work

| Concern | Time base | Source |
|---|---|---|
| Iteration window | device `sceKernelGetSystemTimeLow` | Sprint 9's `iterations.txt` |
| List content | same iteration index | Sprint 10's `lists.bin` |
| Host transfer | wall clock on the host | measured USB rates, 27.0 MiB/s read |
| Event encoding | `event` kind 4: `u32 index, u32 words, u32 commands, u32 draw_commands` | list metadata, appended after the kind-3 iteration records |
| Alignment | both device writers use the same clock and the same iteration index | join on `index`, not on wall time |
| Stall fixture | two variants: a busy loop (CPU) and a timed wait (`sceKernelDelayThread` with a known duration) | classification must name which one from the window shape alone |
| Bandwidth check | trace bytes divided by the measured read rate | reported against the frame budget |
| Classification rule | a window whose duration exceeds its own list's command count by a set ratio, with no CPU work between windows, is a wait; a window with work is CPU-bound | the rule is stated before the fixture runs, not chosen after |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S11-01 | Join iterations and lists in one trace | host | M | S10-03 | Ready | `capture --frame-times --ge-lists lists.bin` writes kind-3 and kind-4 events sharing an index; `trace-analyzer timeline` prints per-iteration CPU window, list commands and draw commands, with an explicit `no list` row where capture did not trigger |
| S11-02 | Stall classification | psp+host | M | S11-01 | Ready | A busy build and a delay build, three runs each; the rule names each run's cause correctly in 6/6, and a mixed run is classified per window, not per run |
| S11-03 | Transfer budget | host | S | S11-01 | Ready | Trace bytes per 200 iterations, divided by 27.0 MiB/s, reported as a percentage of the 16.7 ms frame budget with the measured rate and its date |
| S11-04 | Phase 3 gate | all | S | S11-03 | Ready | Gate document lists: per-iteration time, list capture bounded and exact, opcode experiment, stall classification, bandwidth, and the explicit statement that GE busy time is not measured |

## Out of scope

- GE completion timestamps from the GE interrupt. That is a later phase and
  needs its own privilege and timing work.
- Display frames and vsync. Nothing in this phase touches the display.
- A GUI timeline view. It starts in Phase 6.

## Measurement plan

| Question | How |
|---|---|
| Do iteration and list records join? | Every captured index has both; every other index has `no list` |
| Is the classification right? | Known-cause fixtures, 6/6; the rule is written down before the runs |
| Does the transfer fit the budget? | Bytes per run, rate 27.0 MiB/s, percentage of 16.7 ms |
| What does joining cost? | Host-side only; no device change |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| CPU wait is not GE time | A "timeline" that overstates GE certainty | The document and the tool say `inferred`, never `measured`, on the GE side | Known |
| USB host and device clocks differ | Wall-time joins would be wrong | Join on iteration index; use wall time only for the transfer budget | Resolved |
| A classifier tuned after seeing results | The gate proves nothing | Rule written in this sprint before the fixture runs | Known |
| Delay fixtures drift with scheduler load | Classification noise | Three runs each; a run that fails is reported, not averaged away | Open |

## Definition of Done

- [ ] 3 runs per fixture; classification table in the measurement file.
- [ ] Transfer budget computed from measured bytes and a dated rate.
- [ ] Gate document under `docs/measurements/` with provenance.
- [ ] Sprint 12 (Phase 4) ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-10-ge-list-capture.md`](sprint-10-ge-list-capture.md)
- Next phase: [`phase-4.md`](phase-4.md)
