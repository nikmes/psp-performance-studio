# Sprint 9 — GE counters, frame time and draw calls

> **Status:** Ready · **Phase:** 3 · **Dates:** after Sprint 8
> **Previous:** [Sprint 8 — Aggregation and gate](sprint-08-aggregation-and-gate.md) · **Next:** Sprint 10 — Triggered GE list capture

## Goal

Put the counter picture on a frame boundary: how long each frame takes, what it
drew, and whether the two agree across runs.

## Readiness

- `target/psp/gu-scene/` runs 200 iterations of 10 draws; plain and `--wrap`
  instrumented builds both exist, and the counters are exact (2 000 draws,
  6 000 vertices).
- Instrumentation costs +7.6 % on this scene, three runs, spread under 2 %.
- The trace has `event` records and the recorder replays deterministically.
- USB read is 27.0 MiB/s at 64 KiB on lane B, so a frame record per iteration is
  not a bandwidth question.
- Phase 2 closed with cost-ranked hotpaths; CPU and GE are now measured by
  different instruments, which this sprint starts to join.

## How it will work

| Concern | Decision |
|---|---|
| Frame boundary | `sceGuSync(PSP_GU_SYNC_FINISH, 0)` ends a frame; time it with `sceKernelGetSystemTimeLow` on both sides |
| Frame record | one line per frame in `host0:/gu-scene/frames.txt`: `index elapsed_us draws vertices teximages` |
| Draw counts | the existing `--wrap` counters are reset per frame, so the record is per frame, not per run |
| Frame count | 200, the scene's existing iteration count; no new knob |
| Host ingestion | `capture --frames <file>` writes one `event` record per frame (index, duration, draws); no new container type |
| Summary | `trace-analyzer frames <trace>` prints count, p50, p99 and the draw total, with the slowest frame identified |
| Missing data | a frame with no counters (plain build) records `draws=-1` and the summary reports how many |
| Clock source | `sceKernelGetSystemTimeLow`, the same clock as every earlier measurement |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S9-01 | Per-frame timing in `gu-scene` | psp | M | S8-03 | Ready | `frames.txt` has 200 lines; each `elapsed_us` is the measured `sceGuSync` window; p50 and spread reported over three runs |
| S9-02 | Per-frame draw counts | psp | M | S9-01 | Ready | Every line reports exactly 10 draws, 30 vertices and 1 teximage except the setup frame; totals match the run-level counters from Sprint 6 |
| S9-03 | Host ingestion and summary | host | M | S9-02 | Ready | `capture --frames` produces a trace that `verify` accepts and `replay --summary` reports on; `frames` prints count, p50, p99 and total draws; a malformed line is counted, not dropped |
| S9-04 | Groom Sprint 10 | psp | S | S9-03 | Ready | `sprint-10-*.md` is Ready: triggered capture, bounded window, buffer sizing |

## Out of scope

- Triggered GE list capture and list inspection. That is Sprint 10.
- The unified CPU/GE/USB timeline. That is Sprint 11.
- Remote Screen and any frame-debugger UI.

## Measurement plan

| Question | How |
|---|---|
| Is frame time stable? | 200 frames × 3 runs; report p50, p99 and the spread of p50 |
| Do per-frame counts match the scene? | Compare each line with the scene's arithmetic; compare totals with the Sprint 6 counters |
| Does the trace round-trip? | `verify` after `capture --frames`; replay hash compared with the recorder's |
| What does per-frame recording cost? | Instrumented run with and without `frames.txt` writes, three runs each |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `sceGuSync` measures the CPU wait, not GE busy time | A "frame time" that omits parallel GE work | Name it "frame wall time"; GE-side timing is Sprint 10 | Known |
| Per-frame file writes perturb the frame | Cost attributed to the scene | Buffer frames in RAM, write once at the end | Open |
| A 60 Hz display makes every frame look equal | Spread hidden by vsync | Report raw `elapsed_us`, and state whether vsync was active | Open |
| Counter reset per frame changes overhead | Sprint 6 number no longer applies | Re-measure in this sprint and say so | Open |

## Definition of Done

- [ ] 200-frame capture on lane B, three runs, p50/p99 and spreads.
- [ ] `capture --frames` and `frames` tested, with a malformed-line case.
- [ ] Measurement file under `docs/measurements/` with provenance.
- [ ] Sprint 10 file ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-08-aggregation-and-gate.md`](sprint-08-aggregation-and-gate.md)
- Decisions: [`../decisions/0011-trace-format.md`](../decisions/0011-trace-format.md)
