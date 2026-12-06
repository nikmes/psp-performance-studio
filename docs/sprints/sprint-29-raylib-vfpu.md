# Sprint 29 — VFPU math and loader copy in raylib-psp

> **Status:** Superseded — raylib-psp closed P11-S5 itself · **Phase:** 8 · **Dates:** written 2026-12-06

## Superseded (2026-12-06)

raylib-psp finished active development on 2026-12-06. At commit
`57192548` its Phase 11 is **done**: 052–054 closed, 055 at 6/7 (one task
parked with a reason), and **056 (P11-S5) closed 6/6** — the exact tasks this
sprint planned. The checkout is clean.

Every task below was therefore delivered upstream. We do not re-run it; doing
so would duplicate work and measure a tree that no longer changes. The useful
work left is on our side: verify the final pin, record provenance, and turn
the upstream results into our optimization catalog and regression baseline —
see the revised Phase 8 sequencing.

## Hold (2026-12-06)

Studio stops here until raylib-psp finishes its own in-flight phases. The
checkout is being actively changed by that project's Phase 11 (sprints
052–059, 071–074) and Phase 13 (sample porting), and this sprint would execute
P11-S5 — the same tasks. Starting now would duplicate work, measure a moving
tree and risk staging conflicts in someone else's repository.

**Re-open when all of these hold:**

1. raylib-psp's phase index marks Phase 11 closed (or at minimum P11-S5 closed
   by that project), and Phase 12/13 have reached a stable point.
2. `git -C /home/psp/raylib-psp status` is clean at a recorded commit.
3. No other worker is active on the checkout.

Then re-review this sprint against the new pin, re-run S29-01's reproduction,
and only then continue.

## Goal

Execute the open tasks of raylib-psp's own **P11-S5** sprint on the pinned
checkout: settle the loader-range copy, decide the VFPU thread-attribute cost,
and migrate only the math calls that win — each with a before/after measurement
on both consoles and a correctness check.

## Why this sprint, and why this shape

raylib-psp is far ahead of a blank port: `/home/psp/raylib-psp` at
`d7230789f26ca5d8b6e8cea05b60f3488d2d9513` has phases 0–10 and 14 closed, and
its Phase 11 is in progress. Its sprint
`docs/psp/sprints/056-phase11-vfpu-math-and-copy.md` is the authoritative task
list for VFPU math and copy, with four of six candidates already decided:

- `vfpu_sinf` 0.347 vs 1.207 µs, `cosf` 0.332 vs 1.200, `atan2f` 0.687 vs
  1.615, `powf` 0.501 vs 3.373, error ~4.8e-7 (sprint 074).
- GUM vec/mat/quat and the 64-byte VFPU copy measured **slower** at raylib's
  sizes; they stay opt-in.
- VFPU thread attribute measured at **~1 ms/frame** on a 2D workload that never
  rotates, so enabling it globally is a decision, not a formality.

Studio does not re-derive that work. It executes what P11-S5 still lists as
open, using the Studio harness for the frame-level A/B and the raylib-psp
probes for the microbenchmarks.

## Readiness

- Checkout clean at the pinned commit (verified 2026-12-06); no local changes.
- Build switches exist: `PSP_VFPU_HELPERS ?= 0`, `PSP_VFPU_SINCOS ?= 1`,
  `RLPSP_VFPU_COPY` and `RLPSP_VFPU_GUM` opt-in (`src/Makefile`, `src/rlpsp_math.h`).
- `psp-tests/math_probe` already times sinf/cosf/atan2f/powf, mat4/quat and the
  copy at 64 B, 256 B, 4 KiB and 1 MiB. It does **not** cover 4–64 KiB ±1,
  which is the loader range P11-S5 asks for.
- `psp-tests/matrix_probe`, `bunnymark`, `scene_2d` and the showcase pair exist;
  `tools/psp-bench.sh` owns device runs with a `PSP_DEVICE_APPROVED=1` guard.
- Studio's own raylib adapter (`target/psp/bench/raylib`) and `scripts/bench.sh`
  (lane A and B after Sprint 28) provide the frame-level measurement.
- Both lanes are available under the lock protocol.

## How it will work

| Concern | Decision |
|---|---|
| Work location | `/home/psp/raylib-psp`, new branch `studio/p11-s5`, based on the pinned commit; no push to any remote |
| Authority | raylib-psp's `docs/psp/sprints/056-phase11-vfpu-math-and-copy.md`; this sprint adds Studio's frame-level evidence and updates that file's results |
| Copy experiment | extend `math_probe` with 4, 8, 16, 32, 64 KiB and ±1 around each; adopt `rlpsp_copy64` for the loader only if it wins by > 5 % with alignment and tail correctness |
| Attribute experiment | measure the per-frame cost of `PSP_THREAD_ATTR_VFPU` on a non-rotating 2D workload with vsync disabled; keep the attribute only where a VFPU call is actually used in that workload |
| Math adoption | per operation, not per library; migrate `sinf`/`cosf`/`atan2f`/`powf` call sites only where the frame path uses them and the measured win survives the frame-level A/B |
| Correctness | absolute/relative error recorded; visual check of the rotating-text and rotation-heavy scenes; existing PSP samples still build |
| Measurement protocol | vsync off (`PSP_DISABLE_VSYNC=1`), CPU-zone timer, interleaved control/change/control, three runs per arm, median and p95 with a confidence interval; no single-run claims |
| Consoles | both lanes: A = PSP-1000 `/home/psp/pspdev`, port 11000, root `/home/psp/psp-lanes/p1000`; B = Street `pspdev-street`, port 10000, root `/home/psp/psp-lanes/street` |
| Staging | `git status` before every commit; stage only sprint paths; commit messages carry `P11-S5` |
| Vendor material | `LOCAL-REFERENCES.md` is gitignored and uses vendor paths; never stage it and never copy vendor text into code or docs |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S29-01 | Pin, branch and reproduce | psp | S | Sprint 28 | Ready | checkout clean at `d7230789`; branch `studio/p11-s5` created; `math_probe` on lanes A and B reproduces 074's trig table within noise (sinf ~0.35 vs ~1.2 µs, atan2 ~0.69 vs ~1.6, powf ~0.50 vs ~3.37); results recorded with toolchain and console |
| S29-02 | Loader-range copy | psp | M | S29-01 | Ready | `math_probe` covers 4/8/16/32/64 KiB and ±1; `rlpsp_copy64` vs `memcpy` recorded per size on both consoles; adoption only if > 5 % faster with `ok=1` at every size; otherwise rejected with the numbers |
| S29-03 | VFPU thread attribute | psp | M | S29-01 | Ready | per-frame cost of the attribute measured on a non-rotating 2D workload with vsync off; p50/p95 delta recorded; the attribute is enabled only for workloads/calls that use VFPU math, with the cost stated |
| S29-04 | Migrate the winning calls | psp | L | S29-02, S29-03 | Ready | each migrated call site names the measured win; rotating text, `scene_2d` and B05/B10 measured on both consoles; max relative error ≤ 1e-6 where claimed, visual output unchanged; no renderer change beyond the call sites |
| S29-05 | Docs and Sprint 30 grooming | all | S | S29-04 | Ready | raylib-psp `056-…md` results updated on the branch; Studio measurement file under `docs/measurements/`; Phase 8 status updated; Sprint 30 scoped (tilemaps, physics, scenes, animation, particles) against the same pin; no push to a raylib-psp remote |

## Out of scope

- Re-measuring GUM vec/mat/quat or the 64-byte copy at sizes already decided.
- VFPU for frame-accumulated state (camera, timers, physics); it stays integer/FPU.
- Renderer changes outside the migrated call sites; matrix/camera work belongs to their phase 10.
- Replacing renderer vertex copies or texture upload with the loader copy.
- Emulator numbers as evidence; PPSSPP is a functional check only.
- Pushing to, or rewriting, the raylib-psp remotes; the branch stays local and is recorded by commit.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Another worker changes `/home/psp/raylib-psp` mid-sprint | Base moves; results not comparable | Re-check `HEAD` before every run; if it moved, record the new pin and re-run the baseline | Planned |
| VFPU without the thread attribute | Corrupted state across switches, invisible in PPSSPP | Every thread that calls a helper carries `PSP_THREAD_ATTR_VFPU`; verify per call site | Known |
| Attribute cost swamps the trig win | A "free" offload costs a millisecond per frame | S29-03 decides before S29-04; the attribute stays scoped | Known |
| Frame-level noise hides a small win | False adoption or false rejection | Vsync off, interleaved arms, three runs, median/p95 with CI | Planned |
| Copy claim at large sizes does not hold at 4–64 KiB | Wrong adoption for the loader | Measure every size and ±1; adopt only with `ok=1` and > 5 % | Planned |
| License contamination from the local vendor notes | Distribution risk | `LOCAL-REFERENCES.md` never staged; no vendor text copied; ADR-0016 gate before promotion | Known |
| Lane A is shared | Blocked or noisy run | Lock first; fall back to lane B and record the gap | Accepted |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Promote any raylib-psp change into a pin for Studio's adapters | same pin vs separate pin | S29-05 | record in Sprint 31 catalog |

## Verification

- Device: `math_probe` on both lanes for S29-01/S29-02; `psp-bench.sh` or the
  showcase pair with vsync off for S29-03/S29-04; Studio `scripts/bench.sh`
  with `--adapter raylib` where the adapter applies.
- Correctness: `ok=1` on every copy size; error bounds for each migrated call;
  visual parity on the rotating scenes; existing samples build.
- Repo: `git status` in `/home/psp/raylib-psp` clean except the branch's staged
  paths; Studio `scripts/ci-local.sh` green; `mkdocs build --strict` passes.

## Evidence and artifacts

- raylib-psp branch `studio/p11-s5`, commits labelled `P11-S5`.
- Probe output (`MATH …` lines) archived per run under `/tmp` and summarised in
  the measurement file.
- Studio measurement: `docs/measurements/2026-12-XX-raylib-vfpu.md`.
- Demo: rotating text at the same visual output, with the frame-time delta on
  both consoles.

## Definition of Done

- [ ] Checkout pinned and branched; no push.
- [ ] Copy and attribute experiments decided with numbers on both consoles.
- [ ] Every migrated call has a measured win and an error bound.
- [ ] Frame-level A/B on both consoles with controls.
- [ ] raylib-psp 056 results and Studio measurement file updated.
- [ ] No vendor material staged; no unrelated file touched.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
