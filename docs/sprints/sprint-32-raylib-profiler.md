# Sprint 32 — Raylib profiler attribution and counters

> **Status:** Ready · **Phase:** 8 follow-up · **Dates:** after 2026-12-06
> **Previous:** [Phase 8 gate](../measurements/2026-12-06-phase-8-gate.md) · **Next:** Sprint 33 — Vita toolchain and transport

## Goal

Make Studio's profiler routine on raylib-psp benchmarks: symbolizable CPU
samples without patching files, exact per-frame draw counts, and — if the
driver exposes a list boundary — GE list capture.

## Why this sprint exists

A first exploratory run on the final raylib-psp pin (`57192548`) proved the
paths but exposed three gaps:

- Our kernel sampler collected **4 881 samples, 0 dropped** while
  `psp_2d_showcase` ran, but its module table resolved only 16 of 51 entries;
  all 1 789 user samples were `unknown`.
- After rebuilding the sample file with the inferred base (`0x08804000`), the
  same trace ranked cleanly: `__ieee754_rem_pio2f` 26.4 %, `__kernel_cosf`
  13.2 %, `rlpspDrawTextureQuadsEx` 13.1 %, `__kernel_sinf` 11.5 %,
  `main` 10.8 %, `sinf` 6.9 %. The data was always there; the attribution was
  not.
- The raylib adapter reports `counts=partial`, `total_draws=0` and `lists=0`:
  raylib's `pspgu` driver does not emit our instrumentation.

## Readiness

- `target/psp/sampler/sampler.prx` samples via a kernel alarm and writes
  `PSPSAMP1`; `capture --samples` and `trace-analyzer hotpaths` consume it.
- `sceKernelGetModuleIdListForKernel(ids, size, &count, user_mods_only)` exists
  in `libpsploadcore_kernel_660.a`; the user-level `sceKernelQueryModuleInfo`
  is the only info call in the SDK and is documented as broken in kernel mode
  on old firmware. In today's run the list returned 51 ids but only 16 resolved
  to a name/base — the app was among the unresolved.
- `target/psp/bench/raylib` links the final library and writes
  frame/preswap/swap files; `scripts/bench.sh --adapter raylib` runs it.
- `target/psp/sdk` provides link-time counters and the wrap flags (Sprint 28).
- `tools/pspgu` calls `sceGuStart`/`sceGuFinish` around each submitted list
  (`egl.c`), so a link-time wrap can see the list pointer and the byte count.
  The `PSPGE1` container stores one list per index; the importer joins by
  window index.

## How it will work

| Concern | Decision |
|---|---|
| Attribution | first try `sceKernelGetModuleIdListForKernel(..., user_mods_only=1)` plus `sceKernelQueryModuleInfo`; if the info call still refuses user modules, the raylib adapter **self-reports** its own base/size into a small header the sampler reads, and the mechanism used is recorded |
| Module match | by the module's own name (`psp_2d_showcase`) and text base/size, exactly as `hotpaths --symbols name=elf` expects |
| Honest unknown | samples outside every recorded range stay `unknown` and are counted; no base is guessed in the tool |
| Counters | link `libpspstudio_instr` into the raylib adapter with the three wrap flags; per frame, take the **GE submission** counts and write them into the 5-field rows |
| Count semantics | these are driver submissions, not raylib API calls; the native adapter counts the same layer, so they are comparable, but equality is not assumed — a difference is a finding, not a failure |
| GE lists | wrap `sceGuStart` to remember the list pointer and `sceGuFinish` to copy the list after the real call returns the byte count; the adapter publishes a frame index so each captured list is tagged; one list per frame (the largest submitted during that frame) because the container joins by index |
| Overhead | counters and list copy are measured against the plain adapter; the list copy is capped per frame |
| Evidence | one measurement file with frames, counts, hotpaths and timeline for the 2D and 3D showcases |

## Commands

```bash
export PSPDEV=/home/psp/pspdev
export PATH=$PSPDEV/bin:$PATH

# Counters + list capture in the adapter (package built per toolchain first)
make -C target/psp/sdk
make -C target/psp/bench/raylib clean
make -C target/psp/bench/raylib INSTRUMENT=1

PSP_LANE_OWNER=studio-1 scripts/bench.sh --adapter raylib --bench B10 --runs 2 --out /tmp/raylib-b10

# Sampler while the app runs (lane B example)
ROOT=/home/psp/psp-lanes/street
mkdir -p "$ROOT/sampler"
printf 'rate_hz=1000\nduration_ms=5000\n' > "$ROOT/sampler/request.txt"
cp <app>.prx target/psp/sampler/sampler.prx "$ROOT/"
PSP_LANE_OWNER=studio-1 /home/psp/raylib-psp/tools/psp-lane.sh --lane b lock --purpose "S32" >/tmp/lock 2>&1 </dev/null
pspsh -p 10000 -e reset; sleep 7
( printf "./<app>.prx\n"; sleep 2; printf "./sampler.prx\n"; sleep 9 ) | timeout 90 pspsh -p 10000
```

`libGL.a` references `sceGuDrawArray`, `sceGuTexImage`, `sceGuStart` and
`sceGuFinish` (verified with `psp-nm`), so the counter wraps and the list hook
will see the driver's own calls.

## Files touched

| File | Change |
|---|---|
| `target/psp/sampler/main.c` | ForKernel list attempt, self-report fallback, second scan; no format change unless a field is added (then bump `PSPSAMP1` and the reader together) |
| `target/psp/bench/raylib/main.c` | `INSTRUMENT` include, per-frame `pspstudio_instr_take`, frame marker for the GE hook, `count_source=gu_submission` |
| `target/psp/bench/raylib/gecap.c` | `__wrap_sceGuStart`/`__wrap_sceGuFinish`, largest-list-per-frame buffering, `PSPGE1` writer |
| `target/psp/bench/raylib/Makefile` | `INSTRUMENT ?= 0` + `include ../../sdk/pspstudio_instr.mk`; GE wrap flags behind `GE_CAPTURE=1` |
| `scripts/bench.sh` | no change required; the result gains `count_source` from the device file |
| `docs/measurements/2026-12-XX-raylib-profiler.md` | new evidence file |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S32-01 | Sampler module attribution | psp | M | Phase 8 gate | Ready | a raylib app sampled while running is listed with name, base and size by at least one mechanism (`GetModuleIdListForKernel` + `QueryModuleInfo`, or the adapter's self-report); `hotpaths` attributes ≥ 95 % of user samples without editing the samples file; the mechanism and the unknown count are recorded; sampler drops unchanged |
| S32-02 | Counters in the raylib adapter | psp | M | S32-01 | Ready | frame rows carry GE-submission draws/vertices/teximages instead of the sentinel; `trace-analyzer frames` reports `total_draws > 0` and the value is stable across runs; B01 and B10 counts are compared with the native adapter and every difference is recorded with its cause; the result keeps `counts=partial` and adds `count_source=gu_submission` |
| S32-03 | GE list capture from pspgu | psp | L | S32-02 | Ready | wrapping `sceGuStart`/`sceGuFinish` captures at most one list per frame (the largest submitted in that frame) into a `PSPGE1` file whose index is the adapter's frame index; `gelists` parses it and the timeline shows `lists > 0` on frames that submitted a list; if the driver's multi-list pattern or the container cannot represent the capture, the task is deferred with the exact blocker and no fabricated lists |
| S32-04 | End-to-end evidence | all | S | S32-02, S32-03 | Ready | 2D and 3D showcases run with sampler and counters on both lanes; one measurement file carries frames, hotpaths, counts and (if captured) lists; the trig ranking is recorded as a workload finding, not a library claim; `mkdocs build --strict` passes |

## Out of scope

- Changing raylib or its driver as a library feature; the hook is measurement-only.
- Re-running the optimisation work; raylib-psp development is finished.
- Fixing the workload's trig cost; the sprint measures and records it.
- Vita; Phase 9 starts at Sprint 33.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Kernel module-info API refuses user modules | Attribution stays unknown | Try the ForKernel list first; if the info call still fails, the adapter self-reports base/size and the mechanism is recorded | Known |
| App loads after the sampler's first scan | Missing module entry | Scan at request time while the app runs; the self-report is written at app start | Planned |
| `--wrap` also catches pspgu-internal calls | Counts differ from native | Compare against the native adapter, report both, and state that these are driver submissions | Planned |
| Multi-list frames do not fit one-list-per-index | Lists mis-joined to frames | Capture the largest list per frame; record how many lists were submitted; defer a format extension if that is not enough | Planned |
| List copy distorts the frame | False timing | Cap the copy, measure instrumented vs plain, keep list capture out of timing arms | Planned |
| Lane busy during the long runs | Delayed evidence | Lock; use lane B first, lane A for cross-console | Accepted |

## Verification

- `capture --samples` + `hotpaths --symbols psp_2d_showcase=<elf>` on lane B.
- `scripts/bench.sh --adapter raylib` for B01/B10, both arms.
- `trace-analyzer frames`, `gelists`, `timeline` on the captured traces.
- `scripts/ci-local.sh` green; `mkdocs build --strict` passes.

## Evidence and artifacts

- Sampler output and module table before/after the fix.
- Hotpaths ranking for the 2D and 3D showcases.
- `result.txt` with `counts=exact` and the per-frame counts.
- Measurement file: `docs/measurements/2026-12-XX-raylib-profiler.md`.

## Definition of Done

- [ ] User-module attribution works without patching the sample file.
- [ ] Counts are exact on B01/B10 and match the native adapter.
- [ ] GE list capture works, or is deferred with the exact blocker.
- [ ] End-to-end evidence on both lanes.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
