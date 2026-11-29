# Sprint 9 — GE counters, per-iteration time and draw calls

> **Status:** Ready · **Phase:** 3 · **Dates:** after Sprint 8
> **Previous:** [Sprint 8 — Aggregation and gate](sprint-08-aggregation-and-gate.md) · **Next:** Sprint 10 — Triggered GE list capture

## Goal

Put the counter picture on an iteration boundary: how long each iteration of the
scene takes, what it drew, and whether the two agree across runs.

## Naming

`gu-scene` renders offscreen and never calls `sceGuSwapBuffers` or touches the
display. Its 200 loop bodies are **iterations**, not displayed frames, so this
sprint says iteration everywhere and reserves "frame" for Sprint 11, where the
timeline includes the display. Calling them frames would invite a vsync
question this scene cannot answer.

## Demo

On lane B: `iterations.txt` with 200 lines whose durations sum to `result.txt`'s
elapsed within 2 %; every line reading `10 draws / 30 vertices / 1 teximage`;
`capture --frame-times iterations.txt` producing a trace that `verify` accepts;
`trace-analyzer frames` printing count, p50, p99 and the slowest iteration.

## Readiness

- `target/psp/gu-scene/` runs 200 × 10 draws; plain and `--wrap` instrumented
  builds both exist and the counters are exact (2 000 draws, 6 000 vertices,
  201 texture images including setup).
- The wrapped counters are run totals written once at the end; this sprint adds
  a take-and-reset accessor so they can be read per iteration.
- `capture` already has a `--frames` option that imports files of **PSP1
  protocol frames**; this sprint therefore uses `--frame-times` and does not
  touch that path.
- The trace has an `event` record type with kinds 1 (sample) and 2 (module);
  kind 3 is unassigned and is claimed here.
- 200 iterations × 5 integers × 4 bytes = 4 KB of RAM to buffer, so the file is
  written once at the end rather than per iteration.
- Instrumentation costs +7.6 % on this scene over three runs.

## How it will work

| Concern | Decision |
|---|---|
| Iteration boundary | `t0` before `sceGuStart`, `t1` after `sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE)`; the interval is CPU submission plus the wait |
| Buffer | five `unsigned int` per iteration in a static array — index, elapsed_us, draws, vertices, teximages |
| Counter access | `instruments_take(unsigned int *draws, unsigned int *vertices, unsigned int *teximages)` returns the deltas since the previous call and resets; the plain build fills `0xFFFFFFFF` so the record can say "not instrumented" |
| Device file | `host0:/gu-scene/iterations.txt`: a `#` comment line, then 200 lines `index elapsed_us draws vertices teximages` |
| Formatting cost | integers are formatted once at the end; `snprintf` inside the loop would put itself in the measurement |
| Host option | `capture --frame-times <file>` — a new option; `--frames` stays the PSP1 packet importer |
| Trace record | `event`, kind 3, payload `u32 index, u32 elapsed_us, u32 draws, u32 vertices, u32 teximages` (21 bytes), provenance measured |
| Analysis | `trace-analyzer frames <trace>` prints count, p50 and p99 by nearest rank, total draws, and the slowest index; records whose payload is not 21 bytes are counted as malformed |
| Missing counters | `draws = 0xFFFFFFFF` is reported as `uninstrumented`, counted, never averaged with real values |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S9-01 | Per-iteration timing in `gu-scene` | psp | M | S8-03 | Ready | `iterations.txt` has 200 lines; their sum equals `result.txt`'s `elapsed_us` within 2 %; p50 reported over three runs with the spread |
| S9-02 | Per-iteration draw counts | psp | M | S9-01 | Ready | Every line reads 10 draws, 30 vertices, 1 teximage; window totals are 2 000 / 6 000 / 200, and the run total is 201 teximages once setup is included; the plain build writes `0xFFFFFFFF` on every line |
| S9-03 | Host ingestion and summary | host | M | S9-02 | Ready | `capture --frame-times` writes 200 kind-3 events; `verify` accepts; `replay --summary` reports them; `frames` prints count, p50, p99, total draws and the slowest index; a malformed line is counted and the import still succeeds |
| S9-04 | Groom Sprint 10 | psp | S | S9-03 | Ready | `sprint-10-*.md` is Ready: triggered capture, bounded window, buffer sizing |

## Out of scope

- Displayed frames and vsync. `gu-scene` has no display; that arrives with the
  timeline in Sprint 11.
- Triggered GE list capture and list inspection. That is Sprint 10.
- The unified CPU/GE/USB timeline. That is Sprint 11.
- Remote Screen and any frame-debugger UI.

## Measurement plan

| Question | How |
|---|---|
| Is per-iteration time stable? | 200 iterations × 3 runs; p50, p99, spread of p50 |
| Do the per-iteration times account for the run? | sum of lines versus `result.txt` elapsed, 2 % |
| Do per-iteration counts match the scene? | 10 / 30 / 1 per line; window totals versus Sprint 6's run totals |
| Does the trace round-trip? | `verify` after `capture --frame-times`; `replay --summary` record counts |
| What does the counter reset cost? | instrumented with per-iteration `take` versus Sprint 6's run-total instrumented median, three runs each |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `GU_SYNC_FINISH` measures the CPU wait, not GE busy time | A "time" that omits parallel GE work | Name it iteration wall time; GE-side timing is Sprint 10 | Known |
| Clock quantum is 1 µs on a ~30 µs iteration | Up to ~3 % quantisation per line | Report the quantum; compare p50 across runs, not single lines | Known |
| `--frames` already means PSP1 packet import | Two meanings for one flag | New option `--frame-times`; `--frames` untouched | Resolved |
| 200 × `snprintf` in the loop would distort | Measured time includes formatting | Buffer integers, format once at the end | Resolved |
| Counter take-and-reset changes overhead | Sprint 6's 7.6 % no longer applies | Re-measure and report beside it | Open |
| `gu-scene` main runs in the loader thread | A slow build could outlive the shell command | 200 iterations is ~7 ms; file write at the end is one call | Known |

## Definition of Done

- [ ] 200-iteration capture on lane B, three runs, p50/p99 and spreads.
- [ ] `capture --frame-times` and `frames` tested, including a malformed line and an uninstrumented record.
- [ ] Measurement file under `docs/measurements/` with provenance.
- [ ] Sprint 10 file ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-08-aggregation-and-gate.md`](sprint-08-aggregation-and-gate.md)
- Decisions: [`../decisions/0011-trace-format.md`](../decisions/0011-trace-format.md)
