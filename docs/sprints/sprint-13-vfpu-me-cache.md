# Sprint 13 — VFPU, Media Engine, cache and the Phase 4 gate

> **Status:** Done · **Phase:** 4 · **Dates:** 2026-12-04
> **Previous:** [Sprint 12 — Memory map](sprint-12-memory-map.md) · **Next:** Phase 5 — Graphics lab and benchmarks

## Goal

Price the VFPU honestly, record exactly what the Media Engine and cache APIs do
and do not allow, and close Phase 4 with a provenance audit rather than a
feature list.

## Readiness

- [ADR-0015](../decisions/0015-vfpu-canonical-benchmark.md) fixes the shape: a
  4×4 matrix multiply, scalar and VFPU on the same data, cycles per operation
  and FLOP/s, and whether transpose cost is included.
- `pspvfpu.h` and `libpspvfpu.a` provide context and matrix-set management, not
  maths; this toolchain ships no VFPU sample, so the kernel is hand-written
  inline assembly.
- `PSP_THREAD_ATTR_VFPU` is `0x4000` in `pspthreadman.h`; the main thread is not
  created with it.
- **Media Engine:** a header scan finds no `sceMe*` entry point. PSPSDK exposes
  only codec wrappers — `libpspmpeg.a` (`sceMpegInit`), `pspaudiocodec.h`
  (`sceAudiocodecInit`) and `pspvideocodec.h` (`sceVideocodecInit`) — and the
  MPEG one is callable without data.
- **Cache:** no miss-counter API exists in this SDK; cache calls are
  maintenance operations, not counters.
- Sprint 12's memory report gives the execution context for any VFPU timing.

## How it will work

| Concern | Decision |
|---|---|
| Thread | the benchmark runs in a thread created with `PSP_THREAD_ATTR_VFPU`; the main thread is not VFPU-attributed, and a test without the attribute is not attempted because it corrupts state invisibly |
| Inputs | matrices of small integers 0–7 held as floats; every partial product and sum is exact in float32, so scalar and VFPU results must match bit-for-bit regardless of summation order |
| Kernel | scalar triple loop versus VFPU `vmmul.q`; B is transposed before the timed loop, so transpose cost is **excluded** and the ADR's requirement to state that is met |
| Smoke first | a one-instruction VFPU test compiles and runs before the kernel, so an assembly-syntax error fails immediately instead of after 100 000 iterations |
| Iterations | 100 000 multiplies per mode, same data |
| Timing | `sceKernelGetSystemTimeLow` around the loop; three runs per mode; median, spread and the ratio with both times |
| Derived metrics | 112 floating-point operations per matmul; FLOP/s and cycles per operation are **derived** from the time and the documented 333 MHz clock, and labelled derived |
| Media Engine check | two facts, no aspiration: the header scan result (`no sceMe entry point`) and `sceMpegInit()`'s return code, followed by `sceMpegFinish()` |
| Custom ME code | **not attempted**: no supported entry point, and an undocumented boot path is out of scope and unsafe. The file says `custom_me=not_supported` |
| Cache check | list the methods tried — cache maintenance calls, any CPU counter register read — with each result; the verdict is `unavailable` unless a method is validated |
| Provenance audit | every Phase 4 metric gets `measured / derived / documented / unavailable` and a link |
| Gate | the Phase 4 gate document labels each metric and states what is disabled |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S13-01 | VFPU kernel benchmark | psp | M | S12-04 | Ready | Scalar and VFPU results are bit-for-bit equal; three runs each give medians and spreads; ratio reported with both times; FLOP/s and cycles/op labelled derived; transpose excluded and stated |
| S13-02 | Media Engine availability | psp | S | S13-01 | **Done** | `me.txt` records `api_audit=no_sceMe_entry`, `sceMpegInit=<code>`, `custom_me=not_supported`; no claim that any code ran on the ME |
| S13-03 | Cache verdict | psp | S | S13-02 | **Done** | `cache.txt` lists each method tried with its result and ends `cache_misses=unavailable` unless one is validated with numbers; the footprint view is unchanged |
| S13-04 | Phase 4 gate | all | S | S13-03 | **Done** | Gate document labels every Phase 4 metric measured/derived/documented/unavailable, links its evidence, and states what is disabled |

## Out of scope

- A general VFPU math library. The benchmark prices the unit; it does not become one.
- Running custom code on the Media Engine.
- Decoding audio or video to exercise the codecs. `sceMpegInit` proves the
  subsystem initialises; it does not prove a decode.
- Cache simulation or inferred miss rates.
- The graphics lab. It starts in Phase 5.

## Results

Measured 2026-12-04 — [`../measurements/2026-12-04-vfpu-me-cache.md`](../measurements/2026-12-04-vfpu-me-cache.md), gate in [`../measurements/2026-12-04-phase-4-gate.md`](../measurements/2026-12-04-phase-4-gate.md):

| Result | Value |
|---|---|
| VFPU | **2.92×** over three runs, bit-exact; scalar 370.6 ms vs VFPU 126.8 ms per 100 000 matmuls |
| VFPU derived | 1 234 vs 422 cycles/matmul at the documented 333 MHz |
| ME codec start | `sceMpegInit` = `0x8002013A` (`LIBRARY_NOT_YET_LINKED`) |
| Custom ME | `not_supported`: no `sceMe*` entry point |
| Cache | probe hung the console; `cache_misses=unavailable`, method rejected as unsafe |

## Measurement plan

| Question | How |
|---|---|
| How much faster is VFPU? | Same kernel, same inputs, three runs each, medians quoted |
| Is the result correct? | Bit-for-bit comparison before timing |
| What does the ME allow? | Header audit plus `sceMpegInit`'s return code; one run each way |
| Is there a cache counter? | Methods tried and their results; `unavailable` is a valid answer |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| VFPU state across threads | Corruption that never appears single-threaded | `PSP_THREAD_ATTR_VFPU` on the benchmark thread; state it in the result | Known |
| Inline-assembly syntax | A failed build after a long session | One-instruction smoke build first | Resolved |
| Float summation order | A false bit-for-bit failure | Integer-valued inputs make every partial exact | Resolved |
| The optimiser removes the scalar loop | A fake speedup | `noinline`, volatile accumulation, correctness check first | Known |
| `sceMpegInit` fails on this CFW | A recorded error code, not a failure to hide | The code is the result; no retry loop | Known |
| "Unavailable" read as failure | A gate item that looks unmet | The gate's criterion is an honest label, not a number | Known |

## Definition of Done

- [x] VFPU benchmark measured, correctness first.
- [x] ME and cache verdicts recorded with their attempts.
- [x] Gate document with the provenance table.
- [x] Sprint 14 (Phase 5) ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-4.md`](phase-4.md)
- Previous sprint: [`sprint-12-memory-map.md`](sprint-12-memory-map.md)
- Decision: [`../decisions/0015-vfpu-canonical-benchmark.md`](../decisions/0015-vfpu-canonical-benchmark.md)
