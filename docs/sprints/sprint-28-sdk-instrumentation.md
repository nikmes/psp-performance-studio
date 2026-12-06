# Sprint 28 — SDK instrumentation package

> **Status:** Ready · **Phase:** 8 · **Dates:** after Phase 7 gate
> **Previous:** [Phase 7 gate](../measurements/2026-12-06-phase-7-gate.md) · **Next:** Sprint 29 — measured raylib-psp improvements

## Goal

Turn the two instrumentation mechanisms that already have hardware evidence —
link-time `--wrap` GE counters and the work/swap frame split — into one reusable
SDK-side package, adopt it in both existing consumers, and prove on both
consoles that counts are identical and the overhead stays inside the measured
budget.

## Why this shape, and not a PSPSDK patch

Phase 8's deliverable says "adopted GE/VFPU/memory techniques in PSPSDK
instrumentation and helpers". The pinned workspace has **no PSPSDK source
checkout**: the SDK is installed at `/home/psp/pspdev` and
`/home/psp/toolchains/pspdev-street`, and `docs/checkouts.md` records that the
installed SDK is sufficient. Rebuilding or patching it would put the shared
toolchain at risk for no measured gain.

Sprint 28 therefore ships the technique as a **Studio-owned, PSPSDK-based
addendum**: headers and a static library in this repository that applications
link explicitly. The installed SDK is not modified. Upstreaming the package to
`pspdev/pspsdk` is a separate change with its own review and is out of scope.

VFPU and memory techniques are **not** adopted here: no candidate has a
measured win yet (the allocation wrapper measured +128 % on alloc-only, and was
rejected in Phase 4). VFPU adoption belongs to raymath work in Sprint 29;
memory pools wait for evidence.

## Readiness

- `target/psp/gu-scene/instrument.c` and `target/psp/bench/instrument.c` already
  implement the same counters twice, with `-Wl,--wrap` flags in two Makefiles.
- Measured cost exists: gu-scene p50 30 → 35 µs (+16.8 %), three runs per arm
  ([2026-11-29](../measurements/2026-11-29-gu-iterations.md)); the bench chain
  measured +1.38 % ([Phase 2 gate](../measurements/2026-11-29-phase-2-gate.md)).
- The bench adapter already records `frame`, `preswap` and `swap` per run
  (`target/psp/bench/native/main.c`), so the split helper has a real consumer.
- Both lanes are available under the lock protocol; no console state is needed
  beyond a run.

## How it will work

| Concern | Decision |
|---|---|
| Package location | `target/psp/sdk/`: `include/pspstudio/instr.h`, `instrument.c`, `Makefile`, `pspstudio_instr.mk` |
| Artifact | `libpspstudio_instr.a`, built per lane toolchain with `psp-gcc -O2 -G0 -Wall -Wextra`; never installed into the SDK |
| Counters | `pspstudio_instr_counts {draws, vertices, teximages, multidraws}`; `take()` returns frame deltas and clears them; `totals()` returns cumulative values without clearing |
| Wraps | exactly `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuTexImage`; the make include exports `PSPSTUDIO_INSTR_LDFLAGS` so consumers cannot mistype them |
| Frame split | `pspstudio_instr_frame {begin_us, work_us, swap_us}` with `begin`, `mark_swap`, `end`; time source `sceKernelGetSystemTimeWide()` |
| Opt-in | `INSTRUMENT=1` adds include path, library and wrap flags; `INSTRUMENT=0` (default) links nothing and pays zero |
| Output | consumers keep printing the existing `key=value` lines; no format change, existing scripts and importers unchanged |
| Manifest | the bench wrapper records `instr_lib_sha256` and `sdk_commit` in `result.txt`; `make clean` is mandatory between modes and documented |
| Overhead budget | gu-scene: instrumented p50 ≤ 20 % above plain (measured 16.8 %); bench B01/B10: ≤ 3 % above plain (chain measured 1.38 %) |
| Rejection rule | if a consumer exceeds its budget in three runs with a control, the package is not adopted there; the numbers and the rejection are recorded |
| Two toolchains | lane A uses `/home/psp/pspdev/bin`, lane B `/home/psp/toolchains/pspdev-street/bin`; the library is rebuilt per lane, never shared |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S28-01 | Package surface and build | psp | M | Phase 7 gate | Ready | `target/psp/sdk` builds `libpspstudio_instr.a` with both lane compilers, warnings clean; `psp-nm` exports `pspstudio_instr_take`, `pspstudio_instr_totals`, `pspstudio_instr_frame_begin`, `pspstudio_instr_frame_mark_swap`, `pspstudio_instr_frame_end`; an `INSTRUMENT=0` consumer links without the library |
| S28-02 | Adopt in `gu-scene` | psp | M | S28-01 | Ready | local `instrument.c` deleted; `DRAWS=10` reports draws 10, vertices 30, teximages 1 per iteration in both modes; instrumented p50 ≤ 20 % above plain over three runs on lane B, with a control run |
| S28-03 | Adopt in the native bench adapter | psp | M | S28-01 | Ready | B01 and B10 counts identical to the committed baseline (`result.txt`); `instr_lib_sha256` and `sdk_commit` present; p50 delta ≤ 3 % on B01; `preswap`/`swap` files still produced |
| S28-04 | Cross-console A/B | psp | S | S28-02, S28-03 | Ready | plain/instrumented/plain ×3 on lane A (PSP-1000) and lane B (Street); counts identical; per-model p50 and p99 recorded with the toolchain commit and console; measurement file under `docs/measurements/` |
| S28-05 | Docs and Sprint 29 grooming | all | S | S28-04 | Ready | `docs/specs/sdk-instrumentation.md` documents API, flags, overhead and the no-SDK-modification boundary; Phase 8 status updated; Sprint 29 scoped against raylib-psp commit `d1a9ccd7`; no file under `/home/psp/raylib-psp` is modified |

## Out of scope

- Patching, rebuilding or reinstalling PSPSDK. The installed SDK stays byte-identical.
- VFPU and memory helper adoption; both need a measured candidate first.
- Any change to `/home/psp/raylib-psp`; Sprint 29 owns that work.
- New counters beyond draws, vertices, texture images and multi-draws.
- Automatic plugin-style discovery; consumers opt in in their Makefile.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `--wrap` only catches direct calls, not function pointers or inline paths | Counts could silently under-report | Document the limit; consumers call through `sceGu*` directly; a known-miss test is recorded | Known |
| Instrumentation changes code layout, so timing moves for reasons unrelated to counters | False overhead conclusion | Interleaved plain/instrumented/plain runs, three each, with a control; report per-run, not pooled | Planned |
| Lane A is shared | A run can be blocked or noisy | Lock first; fall back to lane B and record the gap | Accepted |
| Two toolchains produce different code | Cross-console comparison confounded | Report per-lane toolchain commit; never compare absolute times across lanes as a technique effect | Planned |
| Library accidentally packaged or installed with the SDK | Consumers link it silently | No install rule; path is repository-local; manifest records only the hash | Planned |
| Budget exceeded after adoption | Instrumentation cost outweighs the evidence | Rejection rule above; revert the consumer and record it | Planned |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Upstream the package to `pspdev/pspsdk` | separate change vs never | after S28-04 | none yet; record in the catalog (Sprint 31) |

## Verification

- Host: `scripts/ci-local.sh` stays green (the package is cross-only; no host
  test is invented for it).
- Cross: both lane compilers build the library; `psp-nm` symbol check.
- Device: counts equal between plain and instrumented builds; three-run
  overhead with controls; `result.txt` carries the library hash and SDK commit.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- Build: `target/psp/sdk/libpspstudio_instr.a`, per lane.
- Symbol check: `psp-nm --defined-only` output in the sprint note.
- Measurement file: `docs/measurements/2026-12-XX-sdk-instrumentation.md`
  (date fixed at the run; both consoles, per-arm p50/p99).
- Demo: build gu-scene twice from the same tree, run both on the Street, show
  identical counts and the p50 delta.

## Definition of Done

- [ ] Package builds with both lane toolchains, warnings as errors.
- [ ] `gu-scene` and the native bench adapter consume it; local copies removed.
- [ ] Counts identical; overhead inside the stated budget on both consoles, or
      the adoption is reverted and the rejection recorded.
- [ ] Manifest lines (`instr_lib_sha256`, `sdk_commit`) present.
- [ ] `docs/specs/sdk-instrumentation.md` and Phase 8 status updated.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
- [ ] No change to the installed SDK or to `/home/psp/raylib-psp`.
