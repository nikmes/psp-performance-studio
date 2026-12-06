# Sprint 32b — Profiling-driven pass: Galaga, 3D and the 2D batcher

> **Status:** In progress — S32b-01 done; audio experiment headroom-only; 3D and batch pending · **Phase:** 8 follow-up · **Dates:** after Sprint 32
> **Previous:** [Sprint 32 — raylib profiler](sprint-32-raylib-profiler.md) · **Next:** Sprint 33 — Vita toolchain and transport

Numbering: this is a bounded follow-up to Sprint 32, kept out of the Phase 9
sequence so Phase 9 stays 33–37.

## Goal

Use the profiler to find and, where the evidence supports it, remove real CPU
cost in three targets — the **Galaga** game, the **3D showcase** and the
**2D batcher** — with **B05/bunnymark** measured as supporting evidence. Every
change is A/B measured on both consoles; a change that only moves CPU time into
the swap wait is recorded as headroom, not sold as a frame-rate gain.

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
  (`fps`, `work`, heap/VRAM). Its assets are already deployed at
  `/home/psp/psp-lanes/{street,p1000}/galaga/res`; the app resolves
  `host0:/galaga/` when the memory stick copy is absent.
- Galaga builds deterministically with `FRAMES`/`RUN_SECONDS`, `AUTOPLAY=1`,
  `START_SCENE=2`, `SEED=1`; `GALAGA_GU_STATS=1` is the default.
- The 3D showcase lives at
  `psp-tests/samples/psp/psp_showcase` and needs `psp_counters.c/.h` and
  `psp_regress.c/.h`; its Makefile wraps the double helpers to produce the
  `REGRESS` counts, so a natural profile build must not carry those wraps.
- The 2D showcase copy in `target/psp/bench/raylib-2d` already supports
  `PSP_2D_BATCH=0|1`; `psp_2d_bunnymark` and B05 are separate workloads.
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
| Galaga (real game) | hotpaths + `STATS` on both lanes, `AUTOPLAY=1`, `START_SCENE=2`, 8 s | the top app-side function: collision, AI, sprite update, audio mix, or an invariant recomputed per frame |
| 3D showcase | hotpaths on a **natural build** (no double wraps); the stock `REGRESS` build supplies exact double counts | remove double math from the CPU frame path in the copied sample, or hoist per-frame invariants |
| 2D batcher | `PSP_2D_BATCH=0|1` on the 2D showcase copy: work, counters and GE lists | keep the batched path or fix the vertex/bind cost it exposes; no library change |
| B05 / bunnymark | counters and GE lists on the existing adapter/sample | batcher/vertex cost; a finding for the catalog, not a library change |

### Rules

- **Galaga is another project.** Work on a local branch `studio/profiling`, stage
  only its source files, do not push to its remotes, and leave its build
  artifacts out of this repository.
- **No raylib-psp library changes.** Upstream is frozen; candidates are
  app-side or a future fork decision.
- **No re-testing upstream rejections** (GUM, VFPU copy, fixed heap, boot clock).
- **Presentation bound is a verdict, not a failure.** A work-only win is
  recorded as headroom with its number. A change is accepted if it produces a
  frame gain **or** ≥ 5 % less work with identical output; otherwise it is
  reverted and recorded as a rejection.
- **Natural build for hotpaths.** The double-helper wraps in the 3D showcase
  Makefile are instrumentation; profile a build without them and take exact
  double counts from the stock `REGRESS` build separately.
- **One variable per experiment**, control/change/control, both consoles.

### Files touched

| File | Change |
|---|---|
| `/home/psp/galaga-psp/src/infra/raylib_impl/Game.cpp` | app self-report (`host0:/sampler/app.txt`) on a local branch; no other gameplay change until a candidate is chosen |
| `target/psp/bench/raylib-3d/` | copy of `psp_showcase` + `psp_counters` + `psp_regress`, with a `REGRESS_WRAPS` switch: off for the natural profile/A-B, on for the stock `REGRESS` numbers |
| `target/psp/bench/raylib-2d/` | existing copy; only `PSP_2D_BATCH=0|1` builds, plus the chosen 2D change if one is justified |
| `target/psp/bench/raylib/` | existing B05 adapter; counters already wired |
| `docs/measurements/2026-12-XX-raylib-galaga-profiling.md` | new evidence file |
| `docs/analysis/optimization-catalog.md` | verdict rows |

### Commands

```bash
export PSPDEV=/home/psp/pspdev PATH=$PSPDEV/bin:$PATH

# Galaga baseline (deterministic, 8 s of stage 1)
cd /home/psp/galaga-psp
make -j8 FRAMES=0 RUN_SECONDS=8 AUTOPLAY=1 START_SCENE=2 SEED=1

# 3D showcase copy
make -C target/psp/bench/raylib-3d REGRESS_WRAPS=0

# 2D batch A/B
make -C target/psp/bench/raylib-2d PSP_2D_BATCH=1
make -C target/psp/bench/raylib-2d PSP_2D_BATCH=0

# Sampler while the app runs (lane B example)
ROOT=/home/psp/psp-lanes/street
printf 'rate_hz=1000\nduration_ms=5000\n' > "$ROOT/sampler/request.txt"
cp <app>.prx target/psp/sampler/sampler.prx "$ROOT/"
( printf "./<app>.prx\n"; sleep 1; printf "./sampler.prx\n"; sleep 7 ) | timeout 60 pspsh -p 10000
```

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S32b-01 | Galaga baseline | psp | M | Sprint 32 | **Done** | Galaga built `AUTOPLAY=1 START_SCENE=2 SEED=1 RUN_SECONDS=8`, with the self-report added on a local copy; sampled on both lanes with 99.7 % / 99.6 % user attribution; top symbols and `STATS` in [`2026-12-06-galaga-profiling.md`](../measurements/2026-12-06-galaga-profiling.md); top candidate: the audio conversion chain, ~43–47 % of user samples |
| S32b-02 | 3D showcase baseline | psp | M | S32b-01 | Ready | copy builds in `target/psp/bench/raylib-3d` with `REGRESS_WRAPS=0`; sampled on both lanes; `__muldf3`/`__unpack_d` share quantified from hotpaths and the stock `REGRESS` counts; a candidate is defined (≥ 10 %) or the target is closed with the number |
| S32b-03 | 2D batcher, B05 and bunnymark | psp | M | S32b-01 | Ready | B05 adapter and `psp_2d_bunnymark` counters/lists recorded; 2D showcase `PSP_2D_BATCH=0|1` work delta measured on both lanes; a keep/fix verdict recorded per workload |
| S32b-04 | One change per justified target | psp | L | S32b-01..03 | **In progress** | audio output f32 experiment: root-caused and fixed (512→1024 frame buffering), listening clean; CPU neutral/worse, so **not adopted**; branch kept as a correctness record; 3D and batch changes pending |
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
