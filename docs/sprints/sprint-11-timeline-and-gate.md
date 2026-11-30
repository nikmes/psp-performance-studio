# Sprint 11 — Timeline, stall classification and the Phase 3 gate

> **Status:** Ready · **Phase:** 3 · **Dates:** after Sprint 10
> **Previous:** [Sprint 10 — Triggered GE list capture](sprint-10-ge-list-capture.md) · **Next:** Phase 4 — Memory, VFPU, Media Engine and cache

## Goal

Put CPU build time, GE wait time and list content on one indexed timeline,
classify a deliberately planted stall with a rule written down before the run,
and close Phase 3 on evidence.

## Demo

Three traces from one session: a busy run with zero stalls, a mixed run with
exactly 20 planted stalls among 180 normal windows, and an all-stall run that
the tool refuses to classify and says why. Then the gate numbers: 100 % index
join and the transfer percentage of a frame.

## What is measurable, and what is not

`sceGuSync` returns when the list has been processed; the time between
`sceGuFinish` and that return is the CPU **waiting**, not GE busy time. GE busy
time would need a completion timestamp from the GE interrupt, which no sprint
has built. This sprint therefore reports three separate quantities — build,
wait, and list content — and never labels wait as GE time.

USB has no event stream in the trace: host and device share no clock, so the
gate's "CPU/GE/USB correlation" is satisfied as a CPU–GE index join plus a USB
**budget** measurement, and the gate document states that limitation instead of
implying a three-way clock alignment that was never measured.

## How it will work

| Concern | Decision |
|---|---|
| Window split | `build_us` = `t0` to after `sceGuFinish`; `wait_us` = from there to after `sceGuSync`; `elapsed_us` remains their sum plus nothing else |
| Device file | `iterations.txt` gains two fields: `index elapsed_us build_us wait_us draws vertices teximages`; a 5-field line (Sprint 9 format) is still accepted and marked `no split` |
| Trace events | kind 3 unchanged (index, elapsed, counters); **kind 5** added: `u32 index, u32 build_us, u32 wait_us` (13 bytes); kind 4 stays list metadata |
| Import | `capture --frame-times <file> --ge-lists <file>` writes kind 3/5 from the text file and kind 4 from the list file; a missing or empty list file is reported and the import still succeeds |
| Join | by `index`, never by wall time; a window without a captured list prints `no list`, a list without a window prints `orphan` |
| Alignment target | **100 %** of kind-4 events must join a kind-3 index, and **100 %** of windows must carry a split when the file has 7 fields; anything else fails the gate rather than being tolerated |
| Stall fixture | `STALL_EVERY=N` and `STALL_US=M` build knobs: every Nth iteration calls `sceKernelDelayThread(M)` after `t0` and before `sceGuStart`, so the delay lands in `build_us` |
| Classification rule | within one trace, compute the median `build_us` of windows sharing a command count, using only counts with at least 10 windows; a window is `stall` if `build_us > 5 × that median` and `wait_us < build_us`; `ge-wait` if `wait_us > build_us`; otherwise `cpu`; if no count has 10 windows, every window is `unclassified` with the reason printed |
| Uniform traces | an all-stall trace has no normal population, so the rule cannot fire; the tool prints `uniform, no outlier` and does **not** call those windows CPU-bound |
| Transfer budget | trace bytes divided by the measured USB read rate (27.0 MiB/s, 2026-11-28), stated as a percentage of the 16.7 ms frame budget |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S11-01 | Split, import and join | psp+host | M | S10-03 | Ready | `iterations.txt` carries 7 fields; `capture --frame-times --ge-lists` writes kind 3, 4 and 5; `trace-analyzer timeline` prints per window: index, build, wait, commands, class; captured list indexes all join; a 5-field file imports with `no split` rows |
| S11-02 | Stall classification | psp+host | M | S11-01 | Ready | Busy run: 0 stalls in 3/3. Mixed run (`STALL_EVERY=10`): exactly 20 `stall` and 180 `cpu` per run, 3/3. All-stall run (`STALL_EVERY=1`): tool prints `uniform, no outlier` and classifies none as CPU |
| S11-03 | Transfer budget | host | S | S11-01 | Ready | Trace bytes per 200 windows divided by 27.0 MiB/s, reported as a percentage of 16.7 ms, with the rate and its date; the gate target is ≤ 5 % |
| S11-04 | Phase 3 gate | all | S | S11-03 | Ready | Gate document lists: per-iteration time, bounded list capture, the draw-opcode experiment, stall classification, bandwidth, index-join percentage, and the explicit statement that GE busy time is not measured |

## Out of scope

- GE completion timestamps from the GE interrupt. A later phase needs its own
  privilege and timing work.
- Display frames and vsync. Nothing in this phase touches the display.
- A GUI timeline view. It starts in Phase 6.

## Measurement plan

| Question | How |
|---|---|
| Does the device record a real split? | `build_us + wait_us ≤ elapsed_us` on every line; violations counted, not averaged |
| Do the records join? | Every kind-4 index has a kind-3 record; report the percentage, target 100 % |
| Is the classification right? | Busy, mixed and all-stall fixtures; expected counts stated in S11-02 before the runs |
| Does the transfer fit? | Bytes per run over 27.0 MiB/s as a share of 16.7 ms |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| CPU wait is not GE time | A timeline that overstates GE certainty | Three quantities, separate names; the gate says wait is not GE busy | Known |
| A uniform trace cannot be classified | An all-stall run would look like 200 CPU windows | The rule reports `uniform, no outlier`; the gate uses a mixed fixture for correctness | Resolved |
| Delay placement | A delay between `finish` and `sync` would masquerade as GE wait | The fixture delays before `sceGuStart`, inside `build_us` | Resolved |
| Scheduler drift on small delays | Planted stalls missed or false positives | `STALL_US=5000` against a ~35 µs window; 5× threshold leaves two orders of magnitude of margin | Known |
| 7-field format vs Sprint 9 tools | Old parsers would see a malformed line | Parser accepts 5 and 7 fields; 5-field rows print `no split` | Resolved |
| USB host and device clocks differ | Wall-time joins would be wrong | Join on index; wall time only for the transfer budget | Resolved |

## Definition of Done

- [ ] Busy, mixed and all-stall runs, 3/3/1, with the expected class counts.
- [ ] Join percentage and transfer percentage in the measurement file.
- [ ] Gate document under `docs/measurements/` with provenance.
- [ ] Sprint 12 (Phase 4) ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-10-ge-list-capture.md`](sprint-10-ge-list-capture.md)
- Next phase: [`phase-4.md`](phase-4.md)
