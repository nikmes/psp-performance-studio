# 2026-12-06 — Raylib profiling: attribution, counters and GE lists

> **Status:** Measured · **Sprint:** 32 · **Phase:** 8 follow-up
> **Device:** PSP Street (lane B), ARK-5, 64 MB
> **Library:** raylib-psp `57192548` (6.5-dev), installed `libraylib.a` `ed14d226…`
> **Toolchain:** `/home/psp/pspdev`, psp-gcc 15.2.0

## Question

Can Studio's profiler run routinely on raylib-psp benchmarks: symbolizable CPU
samples, per-frame GE counts, and GE list capture?

## CPU attribution (S32-01)

`bench-raylib` ran B10 while `sampler.prx` sampled at 1 kHz for 2 s:

- 1 960 samples, 0 dropped (49 user, 1 911 kernel).
- The module table now carries `BenchRaylib` at `0x08804000`, size `0xec8c8`,
  appended from the app's own report.
- `hotpaths --symbols BenchRaylib=bench-raylib.elf`: 48 of 49 user samples
  attributed (**98 %**), one `unknown`.

The self-report is what made it work: `sceKernelGetModuleIdListForKernel` is
available, but the only info call (`sceKernelQueryModuleInfo`) still refuses
user modules from the kernel module on this firmware. The mechanism is recorded
rather than hidden.

An earlier run on `psp_2d_showcase` (600 frames) produced 4 881 samples and the
workload ranking already reported: libm trig (`__ieee754_rem_pio2f` 26.4 %,
`__kernel_cosf` 13.2 %, `__kernel_sinf` 11.5 %, `sinf`/`cosf` 11 %) — a
workload finding, not a library claim.

## Counters (S32-02)

`count_source=gu_submission` in the result; these are driver submissions, not
raylib API calls.

| Bench | Per frame | Native adapter | Reading |
|---|---|---|---|
| B01 | 1 draw / 2 vertices / 0 tex | 1 / 2 / 0 | identical |
| B10 | 1 draw / 300 vertices / 0 tex | 100 / 300 / 0 | raylib batches 100 triangles into one draw |

- Frame 0 of B10 also reports 1 texture image (first-use upload); later frames 0.
- Frame p50 stayed in the 15.6–16.7 ms vsync band with counters linked.
- `trace-analyzer frames` reports `total_draws=200` for B10 (1 draw × 200
  frames), not 20 000 — the batching is visible in the data.

## GE lists (S32-03)

`geCap.c` wraps `sceGuStart`/`sceGuFinish` and keeps the largest list submitted
per frame. B10 produced **200 lists, 0 malformed**:

| Frame | Words | Draw commands |
|---|---|---|
| 0 | 216 | 2 |
| 1–199 | 8 | 1 |

`trace-analyzer timeline` joins them by index and shows `list=216w/216c/2d`
then `list=8w/8c/1d`. The reading is display-list reuse: the static scene is
submitted once and later frames only submit their small setup list. This is
recorded as observed behaviour, not as a claim that every raylib frame re-emits
its geometry.

## What this means

- Attribution, counts and list capture now work on a real raylib benchmark.
- Counts describe GE submissions; API-level counts would need hooks above
  `rlgl`, which is out of scope.
- The trig concentration is the workload's; the library's own development is
  finished, so it is catalog evidence, not a patch request.

## Reproduce

```bash
make -C target/psp/sdk
make -C target/psp/bench/raylib clean && make -C target/psp/bench/raylib INSTRUMENT=1 GE_CAPTURE=1
PSP_LANE_OWNER=studio-1 scripts/bench.sh --adapter raylib --bench B10 --runs 1 --out /tmp/b10
# sampler run: start the app, load sampler.prx one second later
```

## Provenance

Device run on lane B, 2026-12-06. Counts and lists are exact integers from the
captured files; hotpath percentages are sample shares with the sample count
shown. No emulator numbers are used.
