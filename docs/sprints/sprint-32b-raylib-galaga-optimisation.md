# Sprint 32b — Profiling-driven pass: Galaga, 3D and the 2D batcher

> **Status:** Ready · **Phase:** 8 follow-up · **Dates:** after Sprint 32
> **Previous:** [Sprint 32 — raylib profiler](sprint-32-raylib-profiler.md) · **Next:** Sprint 33 — Vita toolchain and transport

Numbering: this is a bounded follow-up to Sprint 32, kept out of the Phase 9
sequence so Phase 9 stays 33–37.

## Goal

Use the profiler to find and, where the evidence supports it, remove real CPU
cost in three targets: the **Galaga** game, the **3D showcase**, and the
**2D batcher** path. Every change is A/B measured on both consoles; a change
that only moves CPU time into the swap wait is recorded as headroom, not sold
as a frame-rate gain.

## Why this sprint

Sprint 32 proved the instruments. The 2D VFPU A/B then showed the shape of the
problem: CPU work fell 54 % while the frame did not move, because both consoles
are presentation-bound in those scenes. The next pass must therefore target
work that either (a) sits on a path whose frame is CPU-bound, or (b) buys
measurable headroom for a real workload.

## Readiness

- `sampler.prx` + `hotpaths` work on arbitrary PRXs via the app self-report;
  `bench-raylib` provides GE-submission counts and per-frame GE lists.
- Galaga is at `/home/psp/galaga-psp` with source, a PRX and `STATS` lines
  (`fps`, `work`, heap/VRAM) already printed.
- The 2D showcase and its VFPU arm are in `target/psp/bench/raylib-2d`; the 3D
  showcase source is in the raylib-psp tree and can be copied the same way.
- `PSP_2D_BATCH=0|1` selects the batched/fallback 2D path in the sample build.
- Both lanes are available under the lock protocol.

## How it will work

Each target follows the same pipeline, and the sprint stops short of a change
when the profile does not justify one:

1. **Baseline** — sample ≥ 5 s at 1 kHz while the workload runs; record the top
   user symbols, attribution rate, and the workload's own frame/work figures.
2. **Threshold** — a candidate is worth changing only if it is ≥ 10 % of user
   samples **and** the frame path is CPU-bound (work + swap leaves slack), or
   the change is pure waste (recomputed invariants, doubles on a float path).
3. **One change per target** — smallest diff, same scene, control and
   change and control again.
4. **Verdict** — frame delta is a gain; work-only delta is headroom; no delta
   is a rejection. All three are recorded.

### Targets

| Target | First measurement | Candidate if the profile supports it |
|---|---|---|
| Galaga (real game) | hotpaths + `STATS` on both lanes, attract mode and one stage | the top app-side function: collision, AI, sprite update, audio mix, or an invariant recomputed per frame |
| 3D showcase | hotpaths, specifically `__muldf3`/`__unpack_d` share | remove double math from the CPU frame path in the copied sample, or hoist per-frame invariants |
| 2D B05 / bunnymark | counters + GE lists, then `PSP_2D_BATCH=0|1` | keep the batched path or fix the vertex/bind cost it exposes; no library change |

### Rules

- **Galaga is another project.** Work on a local branch `studio/profiling`, stage
  only its source files, do not push to its remotes, and leave its build
  artifacts out of this repository.
- **No raylib-psp library changes.** Upstream is frozen; candidates are
  app-side or a future fork decision.
- **No re-testing upstream rejections** (GUM, VFPU copy, fixed heap, boot clock).
- **Presentation bound is a verdict, not a failure.** A work-only win is
  recorded as headroom with its number.
- **One variable per experiment**, control/change/control, both consoles.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S32b-01 | Galaga baseline | psp | M | Sprint 32 | Ready | Galaga sampled ≥ 5 s on both lanes with ≥ 95 % user attribution; top 10 symbols and `STATS` work/fps recorded; the top candidate and its share named |
| S32b-02 | 3D showcase baseline | psp | M | S32b-01 | Ready | 3D showcase sampled on both lanes; `__muldf3`/`__unpack_d` share quantified; a candidate is either defined (≥ 10 %) or the target is closed with the number |
| S32b-03 | 2D batcher and B05 | psp | M | S32b-01 | Ready | B05/bunnymark counters and GE lists recorded; `PSP_2D_BATCH=0|1` work delta measured on both lanes; a keep/fix verdict recorded |
| S32b-04 | One change per justified target | psp | L | S32b-01..03 | Ready | at most three changes, each with control/change/control on both consoles; frame gain, headroom or rejection recorded; no change without a profile share above the threshold |
| S32b-05 | Catalog and docs | all | S | S32b-04 | Ready | measurement file under `docs/measurements/`; catalog rows for every verdict; Phase 8 follow-up note updated; no library or Vita changes |

## Out of scope

- Changing raylib-psp or any of its upstream files.
- Vita (Phase 9 starts at Sprint 33).
- A full benchmark suite or new scenes; the existing workloads are enough.
- Frame-rate claims on presentation-bound scenes; only work/headroom numbers.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Galaga source belongs to another project | Accidental upstream change | Local branch, stage only its paths, no push, record the commit | Planned |
| Small user-sample counts on vsync-bound scenes | Noisy hotpath shares | Sample ≥ 5 s at 1 kHz; report sample counts; repeat if < 500 user samples | Planned |
| A change moves work into the swap | False "gain" | Report frame and work separately; headroom-only verdict | Known |
| Profiling flags change code layout | Timing shifts | Control/change/control on the same build flags | Planned |
| Lane A busy | Delayed cross-console arm | Lock first; lane B first, record a gap if A is held | Accepted |

## Verification

- Sampler traces imported with `capture --samples`; `hotpaths` with each app's
  ELF; attribution rate printed.
- Counters/lists through `bench-raylib` and `gelists`/`timeline`.
- Galaga `STATS` lines and the 2D/3D `STAT`/`SPLIT` lines.
- `scripts/ci-local.sh` green; `mkdocs build --strict` passes.

## Evidence and artifacts

- `docs/measurements/2026-12-XX-raylib-galaga-profiling.md`.
- Galaga branch/commit and the exact change, if any.
- Per-arm frame/work tables for both consoles.
- Catalog rows: gain, headroom or rejected.

## Definition of Done

- [ ] Three baselines recorded with attribution rates.
- [ ] Every target has a verdict: change with A/B, headroom, or rejection.
- [ ] No raylib-psp library or Vita file changed.
- [ ] Catalog and measurement file updated.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
