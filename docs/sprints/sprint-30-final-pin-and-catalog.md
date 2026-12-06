# Sprint 30 — Final raylib-psp pin, verification and optimization catalog

> **Status:** Done · **Phase:** 8 · **Dates:** 2026-12-06
> **Previous:** [Sprint 29 — superseded](sprint-29-raylib-vfpu.md) · **Next:** Sprint 31 — Phase 8 gate

## Goal

Close the raylib-psp line honestly: verify the final commit on both consoles,
record the pin, and turn the upstream results plus our own instrumentation work
into the optimization catalog the promise page requires.

## Why this replaced the game-features sprint

raylib-psp finished active development on 2026-12-06. Its Phase 14 already
delivered complete games as integration tests, its Phase 11 closed the
optimisation work, and Sprint 29's P11-S5 tasks were delivered upstream. Adding
tilemaps, physics or scenes to a finished upstream from this repository would
fork it, which the program rules forbid. The remaining Studio obligations are
verification, provenance and the catalog.

## Readiness

- `/home/psp/raylib-psp` clean at `57192548`; Phase 11 done, P11-S5 6/6.
- The final `libraylib.a` is installed in the PSPDEV prefix and matches
  `src/libraylib.a` byte-for-byte (`ed14d226…`).
- The two showcase samples and the PSPLink lanes are available; both consoles
  were confirmed free for this run.
- Sprint 28 delivered the Studio-side instrumentation package; its numbers are
  already recorded.

## How it will work

| Concern | Decision |
|---|---|
| Pin | `57192548` in `manifests/raylib-psp.txt`, `docs/checkouts.md` and the catalog |
| Verification | clean rebuild of both showcase samples against the final library, run on both consoles via PSPLink |
| Timing mode | the samples' own `STAT`/`SPLIT` lines, vsync on, 600 frames; no new instrumentation |
| Provenance | upstream numbers are labelled "measured upstream at pin"; our runs are labelled separately and are not merged |
| Catalog | adopted and rejected techniques from raylib-psp phases 5–11 plus Sprint 28, each with its evidence location |
| CI guard | a script compares the manifest commit with the checkout; it skips when the checkout is absent, so CI on another machine does not fail |
| No SDK change | the run uses the installed library; no driver rebuild, no `pspgu-build.sh` |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S30-01 | Verify the pin and the library | psp | S | — | **Done** | checkout clean at `57192548`; installed `libraylib.a` sha256 equals `src/libraylib.a`; recorded |
| S30-02 | Device smoke, both consoles | psp | M | S30-01 | **Done** | 2D and 3D showcases rebuilt from clean and run on Street and PSP-1000; `STAT`/`SPLIT` recorded; no module-load failure on the second attempt |
| S30-03 | Optimization catalog | host | M | S30-02 | **Done** | `docs/analysis/optimization-catalog.md` lists adopted and rejected techniques with evidence; upstream and Studio measurements are labelled separately |
| S30-04 | Manifest and CI guard | host | S | S30-01 | **Done** | `manifests/raylib-psp.txt` + `scripts/check-raylib-pin.sh`; the script fails on a mismatch and skips when the checkout is absent; wired into `scripts/ci-local.sh` |
| S30-05 | Gate grooming | all | S | S30-03 | **Done** | numbers and provenance ready for Sprint 31; Phase 8 status updated |

## Results

Our clean rebuild and device runs at `57192548` (600 frames, vsync on):

| Sample | Console | avg ms | work ms | swap ms | fps |
|---|---|---|---|---|---|
| 2D showcase | Street 64 MB | 19.710 | 6.818 | 12.892 | 50.7 |
| 2D showcase | PSP-1000 32 MB | 29.358 | 10.243 | 19.115 | 34.1 |
| 3D showcase | Street 64 MB | 33.391 | 19.239 | 14.152 | 29.9 |
| 3D showcase | PSP-1000 32 MB | 33.417 | 30.569 | 2.848 | 29.9 |

The PSP-1000 2D row reproduces upstream's final profile almost exactly
(29.407 / 10.290 / 19.116). The 3D total matches (33.443) while the work/swap
split differs from the upstream table; the difference is recorded, not merged.

One failed first attempt on the PSP-1000 (`0x80020190`, module load) was caused
by the console still running a previous process; after a reset the same PRX
loaded and ran. The reset procedure in the sprint notes now includes that wait.

## Out of scope

- Re-implementing raylib game features or optimisations upstream already shipped.
- Bit-identical reproduction of upstream's measurement setup; only totals are compared.
- A Vita raylib port; assessed separately and not part of Phase 8.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Upstream numbers and ours are merged by accident | False provenance | Separate columns and labels in the catalog | Resolved |
| A stale resident app causes `0x80020190` | A run looks like a library failure | Reset and wait; rerun documented | Resolved |
| The pin guard fails on machines without the checkout | False CI failure | Script skips when the path is absent | Resolved |

## Definition of Done

- [x] Pin, library hash and device runs recorded.
- [x] Catalog written with provenance.
- [x] Manifest and CI guard.
- [x] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
