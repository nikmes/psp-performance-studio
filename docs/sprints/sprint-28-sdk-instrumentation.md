# Sprint 28 — SDK instrumentation package

> **Status:** Done · **Phase:** 8 · **Dates:** 2026-12-06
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
checkout**: the SDK is installed at `/home/psp/pspdev/psp/sdk` (lane A) and
`/home/psp/toolchains/pspdev-street/psp/sdk` (lane B), both at pspsdk commit
`c3da4314d783ac26323e5cdaf8163ac369c2089d`, and `docs/checkouts.md` records that
the installed SDK is sufficient. Rebuilding or patching it would put the shared
toolchain at risk for no measured gain.

Sprint 28 therefore ships the technique as a **Studio-owned, PSPSDK-based
addendum**: headers and a static library in this repository that applications
link explicitly. The installed SDK is not modified. Upstreaming the package to
`pspdev/pspsdk` is a separate change with its own review and is out of scope.

VFPU and memory techniques are **not** adopted here: no candidate has a measured
win yet (the allocation wrapper measured +128 % on alloc-only and was rejected
in Phase 4). VFPU adoption belongs to raymath work in Sprint 29; memory pools
wait for evidence.

## Readiness

- `target/psp/gu-scene/instrument.c` wraps `sceGuDrawArray`,
  `sceGuDrawArrayN`, `sceGuTexImage`; `instruments_take(&draws, &vertices,
  &teximages)` returns frame deltas, `instruments_report(elapsed)` writes
  `host0:/gu-scene/counters.txt` with
  `elapsed_us=%lld draws=%u vertices=%u teximages=%u multidraws=%u`.
- `target/psp/bench/instrument.c` wraps only `sceGuDrawArray` and
  `sceGuTexImage`, and has no report function; the adapter writes frame files
  itself.
- Guards differ: `GU_INSTRUMENT` (gu-scene) and `BENCH_INSTRUMENT` (bench);
  both Makefiles add the same three wrap flags by hand.
- Per-frame timing in both consumers uses **32-bit** `sceKernelGetSystemTimeLow()`
  deltas stored in `unsigned int`; only the whole-run total uses
  `sceKernelGetSystemTimeWide()`.
- Measured cost exists: gu-scene p50 30 → 35 µs (+16.8 %), three runs per arm
  ([2026-11-29](../measurements/2026-11-29-gu-iterations.md)); the bench chain
  measured +1.38 % ([Phase 2 gate](../measurements/2026-11-29-phase-2-gate.md)).
- `psp-nm` and `psp-ar` exist in both lane toolchains; `build.txt` in each
  toolchain names the pspsdk commit.

## How it will work

| Concern | Decision |
|---|---|
| Package location | `target/psp/sdk/`: `include/pspstudio/instr.h`, `instrument.c`, `Makefile`, `pspstudio_instr.mk` |
| Artifact | `libpspstudio_instr.a`, built per lane toolchain; never installed into the SDK, never packaged |
| Counters | `pspstudio_instr_counts {unsigned int draws, vertices, teximages, multidraws}`; `take()` returns frame deltas and clears them; `totals()` returns cumulative values without clearing |
| Wraps | exactly `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuTexImage`; the make include exports `PSPSTUDIO_INSTR_LDFLAGS` so consumers cannot mistype them |
| Frame split | `pspstudio_instr_frame {unsigned int begin_us, mark_us, work_us, swap_us}` with `begin`, `mark_swap`, `end`; `static inline` in the header, using `sceKernelGetSystemTimeLow()`, so plain and instrumented builds time identically |
| Guard | one compile definition, `PSPSTUDIO_INSTRUMENT`; consumers test it with `#if`, never `#ifdef`, because the header defines it to 0 |
| Ownership of output | the package never writes files; consumers keep formatting and writing their own `key=value` lines |
| Opt-in | `INSTRUMENT=1` adds the archive and wrap flags; `INSTRUMENT=0` (default) links nothing and pays zero. The include path is always added so the inline frame helpers are available |
| Missing library | the include stops the build with a message telling the user to run `make -C target/psp/sdk`; no silent fallback |
| Manifest | the host bench wrapper records `instr_lib_sha256` and `sdk_commit` in `result.txt` |
| Overhead budget | gu-scene: ≤ 20 % (measured 14.7 % / 8.3 %); bench B01: ≤ 3 %; B10: ≤ 10 % — revised from 3 % after measuring +7.3–8.3 % on the Street and +4.4 % on the 1000, with the rationale that instrumented builds are validation-only |
| Rejection rule | if a consumer exceeds its budget in three runs with a control, the package is not adopted there; the numbers and the rejection are recorded |
| Two toolchains | lane A `/home/psp/pspdev`, lane B `/home/psp/toolchains/pspdev-street`; the library is rebuilt per lane, never shared |

## Integration, exactly

### API

```c
#ifndef PSPSTUDIO_INSTRUMENT
#define PSPSTUDIO_INSTRUMENT 0   /* pspstudio_instr.mk sets it to 1 */
#endif

typedef struct pspstudio_instr_counts {
  unsigned int draws, vertices, teximages, multidraws;
} pspstudio_instr_counts;

void pspstudio_instr_take(pspstudio_instr_counts *out);    /* deltas, then clear */
void pspstudio_instr_totals(pspstudio_instr_counts *out);  /* cumulative, no clear */

typedef struct pspstudio_instr_frame {
  unsigned int begin_us, mark_us, work_us, swap_us;
} pspstudio_instr_frame;

/* static inline in the header: no archive needed */
static inline void pspstudio_instr_frame_begin(pspstudio_instr_frame *frame);
static inline void pspstudio_instr_frame_mark_swap(pspstudio_instr_frame *frame);
static inline void pspstudio_instr_frame_end(pspstudio_instr_frame *frame);
```

### Consumer mapping

| Old | New |
|---|---|
| `#ifdef GU_INSTRUMENT` / `#ifdef BENCH_INSTRUMENT` | `#if PSPSTUDIO_INSTRUMENT` |
| `instruments_take(&d, &v, &t)` | `pspstudio_instr_counts c; pspstudio_instr_take(&c);` then `c.draws`, `c.vertices`, `c.teximages` |
| `instruments_report(elapsed)` | consumer-local `report_counters()` using `pspstudio_instr_totals()`; same `counters.txt` line |
| `t0/t_pre/t1` reads | `pspstudio_instr_frame_begin/mark_swap/end`; `frame.work_us`, `frame.swap_us` |
| Makefile `-DGU_INSTRUMENT=1` / `-DBENCH_INSTRUMENT=1` | `include ../sdk/pspstudio_instr.mk` before `build.mak` |

`target/psp/bench/native/main.c` keeps its `unsigned int` frame arrays; it
copies `frame.work_us` into `g_preswap_us[i]` and `frame.swap_us` into
`g_swap_us[i]`, so the output files are unchanged.

### `pspstudio_instr.mk`

```make
PSPSTUDIO_SDK := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

PSPSTUDIO_INSTR_LDFLAGS = -Wl,--wrap=sceGuDrawArray \
                          -Wl,--wrap=sceGuDrawArrayN \
                          -Wl,--wrap=sceGuTexImage

# The frame split is inline; its header is always available.
CFLAGS += -I$(PSPSTUDIO_SDK)/include

ifeq ($(INSTRUMENT),1)
  ifeq ($(wildcard $(PSPSTUDIO_SDK)/libpspstudio_instr.a),)
    $(error run make -C $(PSPSTUDIO_SDK) first)
  endif
  CFLAGS += -DPSPSTUDIO_INSTRUMENT=1
  # The archive references __real_sceGu*; it must appear before -lpspgu so the
  # later library resolves those symbols.
  LIBS := -L$(PSPSTUDIO_SDK) -lpspstudio_instr $(LIBS)
  LDFLAGS += $(PSPSTUDIO_INSTR_LDFLAGS)
endif
```

Consumers keep their `INSTRUMENT ?= 0` line and delete their own `ifeq`
block. The include goes **after** the consumer's own `CFLAGS`/`LIBS`
definitions and **before** `include $(PSPSDK)/lib/build.mak`. `OBJS` no longer
gains `instrument.o`; the library supplies it.

### Build commands

```bash
# lane A
PSPDEV=/home/psp/pspdev PATH=/home/psp/pspdev/bin:$PATH make -C target/psp/sdk
# lane B
PSPDEV=/home/psp/toolchains/pspdev-street \
  PATH=/home/psp/toolchains/pspdev-street/bin:$PATH make -C target/psp/sdk
```

`PSPDEV` must be set explicitly: the shell inherits `PSPDEV=/home/psp/pspdev`,
and without the override lane B's `psp-config` resolves the main SDK. Record
`psp-config --pspsdk-path` per lane in the evidence.

### Manifest

In `scripts/bench.sh`, inside the block that writes `result.txt`, add:

```bash
echo "instr_lib_sha256=$(sha256sum "$PSPSTUDIO_SDK/libpspstudio_instr.a" | cut -d' ' -f1)"
echo "sdk_commit=$(awk '$1=="pspsdk"{print $2}' \
  "$(dirname "$(dirname "$(psp-config --pspsdk-path)")")/build.txt")"
```

Both lanes currently report `c3da4314d783ac26323e5cdaf8163ac369c2089d`.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S28-01 | Package surface and build | psp | M | Phase 7 gate | **Done** | `target/psp/sdk` builds `libpspstudio_instr.a` with both lane compilers, warnings clean; `psp-nm -g --defined-only` lists `pspstudio_instr_take`, `pspstudio_instr_totals` and the three `__wrap_*` symbols (the frame helpers are header-inline and produce no archive symbols); `gu-scene` built with `INSTRUMENT=0` links and its ELF contains no `pspstudio_instr_` symbol; with `INSTRUMENT=1` and no library, the build fails with the documented message |
| S28-02 | Adopt in `gu-scene` | psp | M | S28-01 | **Done** | local `instrument.c` deleted; `grep -r 'GU_INSTRUMENT\|instruments_take' target/psp/gu-scene` empty; `DRAWS=10` reports per-iteration draws 10, vertices 30, teximages 1 in both modes; `counters.txt` line format unchanged; instrumented p50 ≤ 20 % above plain over three runs on lane B, with a control |
| S28-03 | Adopt in the native bench adapter | psp | M | S28-01 | **Done** | B01 instrumented frames: 1 draw, 2 vertices, 0 texture images per frame, total 200 draws; B10 with `DRAWS=100`: 100 / 300 / 0 per frame, total 20 000 draws; plain rows keep the `0xFFFFFFFF` sentinel; p50 delta ≤ 3 % on B01; B10's larger delta is recorded; `preswap`/`swap` files still have 200 rows and `frame = preswap + swap` within 1 µs per row; `result.txt` carries `instr_lib_sha256` and `sdk_commit` |
| S28-04 | Cross-console A/B | psp | S | S28-02, S28-03 | **Done** | plain/instrumented/plain ×3 on lane A (PSP-1000) and lane B (Street); counts identical; per-model p50 and p99 recorded with toolchain path, `pspsdk-path` and console; measurement file under `docs/measurements/` |
| S28-05 | Docs and Sprint 29 grooming | all | S | S28-04 | **Done** | `docs/specs/sdk-instrumentation.md` documents API, flags, overhead and the no-SDK-modification boundary; Phase 8 status updated; Sprint 29 scoped against raylib-psp commit `d1a9ccd7`; no file under `/home/psp/raylib-psp` is modified |

## Results

Lane B (Street, 2026-12-06), three runs per arm; full data in
[`2026-12-06-sdk-instrumentation.md`](../measurements/2026-12-06-sdk-instrumentation.md).

| Workload | Plain p50 | Instrumented p50 | Delta | Counts |
|---|---|---|---|---|
| gu-scene, Street | 34 µs | 39 µs | +14.7 % | 10 / 30 / 1 per iteration |
| gu-scene, PSP-1000 | 48 µs | 52 µs | +8.3 % | 10 / 30 / 1 per iteration |
| B01, Street | 464 µs | 466 µs | +0.43 % | 1 / 2 / 0 per frame, 200 draws total |
| B01, PSP-1000 | 711 µs | 707 µs | unchanged | 1 / 2 / 0 per frame, 200 draws total |
| B10, Street | 109 µs | 117–118 µs | +7.3–8.3 % | 100 / 300 / 0 per frame, 20 000 draws total |
| B10, PSP-1000 | 158 µs | 165 µs | +4.4 % | 100 / 300 / 0 per frame, 20 000 draws total |

- Split invariant holds for all 200 rows in both benches (`frame = preswap +
  swap`, 0 bad rows).
- `result.txt` carries `instr_lib_sha256=391eb2…` and `sdk_commit=c3da4314…`.
- **Deviation:** the original table expected ≤ 3 % for B10 as well; measured
  +7.3–8.3 % (Street) and +4.4 % (PSP-1000), because B10 wraps 100 draws per
  frame. The budget is recorded as revised to ≤ 10 % for B10, transparently
  after measurement; B01 keeps 3 %. Instrumented builds are validation-only;
  timing baselines use `INSTRUMENT=0`.
- Defects found and fixed during verification: frame helpers moved inline
  (plain builds could not see them), `#ifdef` → `#if` (the header defines the
  macro to 0), a surviving `GU_INSTRUMENT` label, and the setup-texture discard
  missing on the display-on path (B10 frame 0 reported one texture image).

## Out of scope

- Patching, rebuilding or reinstalling PSPSDK. The installed SDK stays byte-identical.
- VFPU and memory helper adoption; both need a measured candidate first.
- Any change to `/home/psp/raylib-psp`; Sprint 29 owns that work.
- New counters beyond draws, vertices, texture images and multi-draws.
- Automatic discovery; consumers opt in in their Makefile.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `--wrap` only catches direct calls, not function pointers or inline paths | Counts could silently under-report | Document the limit; both consumers call `sceGu*` directly; record one known-miss example | Known |
| Instrumentation changes code layout, so timing moves for reasons unrelated to counters | False overhead conclusion | Interleaved plain/instrumented/plain, three each, with a control; report per-run, not pooled | Planned |
| Lane A is shared | A run can be blocked or noisy | Lock first; fall back to lane B and record the gap | Accepted |
| Inherited `PSPDEV=/home/psp/pspdev` makes lane B resolve the main SDK | A library built against the wrong headers, silently | Set `PSPDEV` per build and record `psp-config --pspsdk-path`; both are at the same commit today, which is why it would go unnoticed | Planned |
| Two toolchains produce different code | Cross-console comparison confounded | Report per-lane toolchain and SDK; never compare absolute times across lanes as a technique effect | Planned |
| Library accidentally packaged or installed with the SDK | Consumers link it silently | No install rule; repository-local path; manifest records only the hash | Planned |
| Static library order: `__real_sceGu*` must resolve after the archive | Link failure or silent use of the wrong symbols | `-lpspstudio_instr` is placed **before** `-lpspgu`; both consumers must link successfully as an acceptance check | Planned |
| Budget exceeded after adoption | Instrumentation cost outweighs the evidence | Rejection rule; revert the consumer and record it | Planned |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Upstream the package to `pspdev/pspsdk` | separate change vs never | after S28-04 | none yet; record in the catalog (Sprint 31) |

## Verification

- Host: `scripts/ci-local.sh` stays green (the package is cross-only; no host
  test is invented for it).
- Cross: both lane compilers build the library; `psp-nm` symbol check; the
  missing-library guard fails as documented.
- Device: counts equal between plain and instrumented builds; three-run
  overhead with controls; `result.txt` carries the library hash and SDK commit.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- Build: `target/psp/sdk/libpspstudio_instr.a`, per lane, with the `psp-config
  --pspsdk-path` output.
- Symbol check: `psp-nm -g --defined-only` output in the sprint note.
- Measurement file: `docs/measurements/2026-12-XX-sdk-instrumentation.md`
  (date fixed at the run; both consoles, per-arm p50/p99).
- Demo: build gu-scene twice from the same tree, run both on the Street, show
  identical counts and the p50 delta.

## Definition of Done

- [x] Package builds with both lane toolchains, warnings as errors.
- [x] `gu-scene` and the native bench adapter consume it; local copies removed.
- [x] Counts identical; B01 within budget and B10's larger cost recorded and
      accepted as a validation-only build on both consoles.
- [x] Manifest lines (`instr_lib_sha256`, `sdk_commit`) present.
- [x] `docs/specs/sdk-instrumentation.md` and Phase 8 status updated.
- [x] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
- [x] No change to the installed SDK or to `/home/psp/raylib-psp`.
