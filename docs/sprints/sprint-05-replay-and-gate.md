# Sprint 5 — Replay, real workload, Phase 1 gate

> **Status:** Done · **Phase:** 1 · **Dates:** 2026-11-29
> **Previous:** [Sprint 4 — Rolling recorder and crash safety](sprint-04-rolling-recorder.md) · **Next:** Phase 2 — Profiling

## Goal

Prove the pipeline on an actual application rather than the spike agent, show replay is reproducible, and close Phase 1 against its exit criteria with evidence — including the two criteria Sprint 4 did not cover: a **30-minute** capture and a **forced fault**.

## Scope boundary

This sprint ends Phase 1. No profiling: no CPU sampling, no GE counters, no SDK instrumentation.

## Readiness

- Live capture with sessions, markers, quarantine and retention, verified on both lanes.
- A ten-minute soak closed exactly (36 603 expected, 36 603 present, 0 drops).
- Replay with a content hash; index rebuild verified.
- Candidate applications exist and fit the load budget (sizes measured):

| Artifact | Size | Role | Fits beside the agent? |
|---|---|---|---|
| `ge_probe.prx` (raylib-psp `psp-tests`) | 209 698 | M1 workload: real application, GE work | yes, 210 K + 177 K ≈ 387 K of ~750 K |
| `gu_window.prx` | 173 870 | native GU adapter sample | yes |
| `math_probe.prx` | 192 586 | fallback workload if GE cannot run | yes |
| raylib-linked samples | ~1.0–1.1 MB | raylib adapter sample | **no** — exceeds the 298 KiB largest block; see risk |

## Gate criteria mapping

Phase 1's exit criteria, each mapped to the task that produces its evidence. Anything not met is named at the gate rather than discovered there.

| Phase 1 criterion | Task | What evidence will say |
|---|---|---|
| 30-minute capture, zero unexplained loss at the agreed rate | S5-01 | tick count reconciled against records + drops, over 30 min |
| Replay produces identical summaries and rankings | S5-02 | identical content hash; **rankings deferred** to Phase 2 (no two comparable metrics yet) |
| A forced application fault preserves the final buffered seconds | S5-06 | loss bounded by one batch and reported; the trace ends at a marker |
| Every stream reports rate and drops; no silent gaps | S5-01, S5-03 | `STREAM_INFO` carries `nominal_rate_hz`; drops counted; markers on gaps |
| Link loss and reconnect do not corrupt the recording | S4-02 evidence, S5-07 | session separation proven on both lanes; a physical unplug is not testable here and is stated as such |
| Every memo investigation target demonstrated or marked unsupported | S5-07 | a table of targets, each with a verdict |
| **M1**: one real workload captured and replayed headlessly | S5-03, S5-04 | a real application's footprint in the trace, replay hash stable |
| Graphics-lab adapters running | S5-05 | both samples run; no frame-time claim |

## Decisions

| Decision | Adopted | Why |
|---|---|---|
| What M1 means in Phase 1 | A real application running **while** the agent streams; `mem.main_free` reflects it; the capture replays identically | Frame time needs Phases 2–3; requiring it fails the gate for work the phase does not do |
| Rankings at the gate | Deferred, recorded | Rankings need at least two comparable metrics |
| Adapters "running" | Both samples execute; no benchmark claim | The suite is Phase 5 |
| Forced fault | `pspsh -e reset` mid-capture | The only fault this platform can inject without risking the console |
| 30-minute capture | A separate run from the ten-minute soak | The gate says 30; the ten-minute result stays as Sprint 4 evidence |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S5-01 | Thirty-minute capture on lane B | psp | M | S4-05 | Done | 108 005 ticks, 109 806 samples expected and present, 0 drops: reconciled by `scripts/reconcile.py`. Replay hash identical twice, 2 592 chunks verified. Evidence: [`../measurements/2026-11-29-thirty-minute-capture.md`](../measurements/2026-11-29-thirty-minute-capture.md) |
| S5-02 | Replay determinism at scale | psp | S | S5-01 | Done | Same hash twice; a trace with one damaged chunk reports `damaged_chunks: 1` and summarises 109 803 records instead of failing |
| S5-03 | Capture a real workload (M1) | psp | M | S5-01 | Done | `ge_probe` and the agent ran together for 120 s: 7 201 ticks, 7 322 samples reconciled, `mem.main_free` 308 224 against 753 664 agent-alone — a 445 KiB footprint. Load order matters: the workload must load first |
| S5-04 | Replay the workload trace headlessly | psp | S | S5-03 | Done | Hash `91814224f2f19b38` twice; provenance reported as `spike.counter` synthetic and `mem.main_free` measured |
| S5-05 | Graphics-lab adapters run | psp | M | — | Done | `gu_window` runs with a 391 734-byte screenshot as evidence. Raylib cannot run via PSPLink: the library alone yields 1 117 470 bytes for a minimal program against a 298 496-byte block. EBOOT from the stick named as the alternative; no frame-time claim |
| S5-06 | Forced fault preserves the tail | psp | M | S5-03 | Done | Reset at 25 s: 24.0 s of samples captured, loss ≈1 s (one batch), markers 2 (session start and capture stop). No gap is fabricated because no later sample exists to reveal one; a partial file appears only when the capture itself is killed, not when the agent dies |
| S5-07 | Phase 1 gate review | psp | S | S5-01..S5-06 | Done | Gate recorded in [`phase-1-gate.md`](phase-1-gate.md): all eight criteria assessed, memo targets table with verdicts, five exceptions named with their phase |
| S5-08 | Groom Phase 2 | psp | S | S5-07 | Done | Sprint 6 written as [`sprint-06-profiler-block.md`](sprint-06-profiler-block.md): probe the profiler block, decide sampling, GU counters, symbols |

## Implementation order

1. **S5-02's fixture is the 30-minute trace**, so S5-01 first — one long device session.
2. **S5-03, S5-05, S5-06** share a second session: workload, adapters, fault. Batch them.
3. **S5-04** follows on the host.
4. **S5-07** writes the gate with evidence in hand; **S5-08** closes.

## Measurement plan

| Question | How |
|---|---|
| Does 30 minutes change the loss picture? | reconciliation of ticks vs records + drops |
| Can a real application and the agent coexist? | both loaded, memory stream moving, no load failure (`0x80020190` if not) |
| What does a reset actually cost? | frames written before and after, marker position, loss in samples |
| Can raylib run on this lane at all? | load attempt; if it fails, the error and the size are the evidence |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Two modules cannot coexist in partition 1 | M1 has no concurrent workload | Measure first; fall back to `math_probe` (192 K) or record the limitation | Open |
| raylib PRX is ~1.0 MB against a 298 KiB block | The raylib adapter cannot run via PSPLink | Demonstrate the limit, name the EBOOT path as the alternative, and do not claim it ran | Open |
| 30-minute run collides with another lane user | Lost session | Lane lock; check first | Known |
| A reset loses the current batch | "Final seconds" not preserved | Acceptance bounds loss at one batch and requires it reported | Open |
| A physical unplug cannot be tested | Link-loss criterion only partly evidenced | State the limitation in the gate; session restart stands in for reconnect | Accepted |

## Definition of Done

- [x] 30-minute capture reconciled with zero unexplained samples.
- [x] Replay hash identical twice; damaged chunk reported and summarised around.
- [x] Workload captured concurrently with the agent; file size and hash recorded.
- [x] Workload trace replays identically without the console.
- [x] `gu_window` runs; the raylib block limit is demonstrated with two builds.
- [x] Forced fault: trace ends at a capture_stop marker, loss ≈1 s.
- [x] Phase 1 gate recorded with the criteria table and memo-target verdicts.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [x] Phase 2 first sprint Ready.

## Links

- [Phase 1 overview](phase-1.md)
- [Phase definition](../phases.md)
- [Sprint 4](sprint-04-rolling-recorder.md)
- [ADR-0017 flow control](../decisions/0017-flow-control-on-file-channel.md)
- [Measurements](../measurements/README.md)
- [Sprint process](README.md)
