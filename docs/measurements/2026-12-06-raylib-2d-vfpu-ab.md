# 2026-12-06 — 2D showcase: scalar vs VFPU trig, both consoles

> **Status:** Measured · **Follow-up to:** Sprint 32 · **Phase:** 8 follow-up
> **Device:** PSP Street (lane B, 64 MB, ARK-5) and PSP-1000 (lane A, 32 MB, ARK-4)
> **Library:** raylib-psp `57192548` (6.5-dev); toolchain psp-gcc 15.2.0

## Question

The profiler showed the 2D showcase's user CPU dominated by scalar libm trig.
Does routing `sinf`/`cosf` through the licence-clean VFPU helpers change the
frame, and is the benchmark therefore math-bound?

## Method

- Local copy of `psp_2d_showcase` in `target/psp/bench/raylib-2d/` (zlib,
  attribution kept). Scene unchanged: 1 300 sprites, 250 stars, 600 frames,
  vsync on, `SHOWCASE_FRAMES=600`.
- **base:** as shipped. **vfpu:** `USE_VFPU_TRIG=1`, `PSP_VFPU_HELPERS=1`,
  the VFPU thread attribute, `rlpsp_vfpu_init()`, and `sinf`/`cosf` mapped to
  `rlpsp_sinf`/`rlpsp_cosf` (helper error ~4.8e-7, from the upstream probe).
- Two runs per arm per console; `STAT`/`SPLIT` from the sample.
- Profiler: `sampler.prx` at 1 kHz for 2.5 s while the app ran; the app writes
  its own base/size; `hotpaths` with the matching ELF.

## Frame results

| Console | Arm | avg ms | work ms | swap ms | fps |
|---|---|---|---|---|---|
| Street | base | 19.708 | 6.817 | 12.891 | 50.7 |
| Street | vfpu | 19.432 | **3.127** | 16.305 | 51.5 |
| PSP-1000 | base | 29.356 | 10.241 | 19.115 | 34.1 |
| PSP-1000 | vfpu | 29.330 | **4.713** | 24.617 | 34.1 |

Work falls **54 %** on both consoles. The total frame does not move: the swap
wait absorbs exactly what the CPU stopped doing, because the frame is
presentation-bound.

## Profiler

| Arm | User samples | Trig share of user samples | Top symbols |
|---|---|---|---|
| base | 889 | ~61 % | `__ieee754_rem_pio2f` 26.8 %, `__kernel_cosf` 11.1 %, `__kernel_sinf` 10.0 %, `sinf` 8.4 %, `cosf` 4.5 % |
| vfpu | 406 | ~19 % | `rlpspDrawTextureQuadsEx` 30.3 %, `main` 26.1 %, `vfpu_sinf` 12.3 %, `vfpu_cosf` 6.4 % |

User samples halve (889 → 406), matching the work split. Attribution is 99.8 %
(1 unknown of 406) via the app's self-report.

## Correctness

The submitted geometry is identical across arms and consoles:

```
COUNT SHOWCASE frames=600 begins=0 ends=0 verts=0 binds=2404 unbinds=606 arrays=3000 arrayVerts=137006
```

Both arms complete 600 frames and the same sprite count.

## Verdict

- **CPU work: math-bound, confirmed.** VFPU trig removes about half the work.
- **Frame time: not math-bound.** On both consoles the frame is bound by
  presentation (swap wait); the Street gains 0.8 fps at most, the 1000 nothing.
- Adopting VFPU trig here would buy headroom for other work, not frame rate.
  It is recorded as a rejected *frame-time* optimisation with a measured
  headroom benefit.

## Provenance

Device runs on 2026-12-06; two runs per arm per console; the two arms differ
only in the trig mapping, the VFPU thread attribute and `-lpspmath`. Counts
are exact integers; sample shares carry their sample counts.
