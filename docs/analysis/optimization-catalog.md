# Optimization catalog

> **Status:** Living · **Pin:** raylib-psp `57192548` (6.5-dev) · **Verified:** 2026-12-06

What was adopted, what was rejected, and where the evidence lives. Upstream
measurements were taken by the raylib-psp project at the pinned commit; the
Studio verification rows are our own device runs. They are labelled separately
and never merged.

## raylib-psp techniques

| Area | Technique | Verdict | Evidence |
|---|---|---|---|
| rlgl | Batched sprite submission replaces per-sprite GL calls | **Adopted** | raylib-psp sprint 009; 1,000 sprites at 60 fps |
| Backend | Native GU driver (`tools/pspgu`) replaces pspGL | **Adopted** | raylib-psp phase 5; 2,375 sprites at 60 fps, 2D byte-identical |
| Textures | CLUT and mipmap paths | **Rejected** | raylib-psp phase 6 measurements (no win at the sizes used) |
| Textures | Swizzle, VRAM residency and per-texture formats | **Adopted selectively** | raylib-psp phase 6; formats measured, default stays 8888 |
| 2D | Text/tilemap/shape/particle fast paths | **Adopted** | raylib-psp phase 7; cache strips measured null |
| Audio | `sceAudio` output path | **Adopted** | raylib-psp phase 9; 8 sounds + 1 stream, 0 dropouts in 18,000 frames |
| Audio | SAS / Media Engine offload | **Deferred** | raylib-psp phase 9; dropped with the reason recorded |
| 3D | Baked/quarantined mesh path, cull classification | **Adopted** | raylib-psp phase 10; 60 fps at N=50, 0 arena resets |
| 3D | GUM matrix/vector paths | **Rejected** | raylib-psp phase 10 and sprint 074; scalar faster at raylib's sizes |
| Renderer | `-O3` | **Adopted** | raylib-psp sprint 053; 3D 32.77 → 29.04 ms |
| Renderer | `-Os`, `-G8`, `-ffast-math` | **Rejected** | raylib-psp sprint 053; +62 %, +48 %, broken clip classifier |
| General | Integer frame clock | **Parked** | raylib-psp sprint 055; < 0.1 ms of a 29 ms frame |
| VFPU | `sinf`/`cosf`/`atan2f`/`powf` helpers (lazy) | **Adopted** | raylib-psp sprints 056/074; 0.35 vs 1.21 µs and similar |
| VFPU | GUM vec/mat/quat; 64-byte copy | **Rejected** | raylib-psp sprint 074; measured slower |
| Copy | VFPU copy for the loader | **Rejected** | raylib-psp sprint 058; no win at loader sizes |
| Load | `sceIo` one-allocation `LoadFileData` | **Adopted** | raylib-psp sprint 058 |
| Heap | Declaring a fixed heap size | **Rejected** | raylib-psp sprint 057; default is stable over 30 min |
| Startup | 333 MHz at boot | **Rejected as a boot win** | raylib-psp sprint 059; PLL switch costs 139 ms |
| Startup | Deferring font/audio init | **Rejected** | raylib-psp sprint 059; no slack in the first frame |
| Power | AC-only finding; battery APIs unusable | **Recorded** | raylib-psp sprint 059; the drops were power, not software |

Sprint 29's planned work (P11-S5) is **not** in this table as a Studio
contribution: raylib-psp closed it upstream. See
[`../sprints/sprint-29-raylib-vfpu.md`](../sprints/sprint-29-raylib-vfpu.md).

## Studio contributions

| Area | Technique | Verdict | Evidence |
|---|---|---|---|
| Instrumentation | Link-time GU counters + frame split as one package | **Adopted** | Sprint 28; counts exact on both consoles, gu-scene +14.7 % / +8.3 %, B01 +0.43 % / unchanged, B10 +7.3–8.3 % / +4.4 % |
| Instrumentation | Counting `sceGuDrawArrayN` | **Adopted** | Sprint 28; multi-draw visible, no count change on the scenes that do not use it |

## Studio verification at the pin

Clean rebuild of the two showcase samples against the final library, both
consoles, 600 frames, vsync on:

| Sample | Console | avg ms | work ms | swap ms | fps |
|---|---|---|---|---|---|
| 2D showcase | Street 64 MB | 19.710 | 6.818 | 12.892 | 50.7 |
| 2D showcase | PSP-1000 32 MB | 29.358 | 10.243 | 19.115 | 34.1 |
| 3D showcase | Street 64 MB | 33.391 | 19.239 | 14.152 | 29.9 |
| 3D showcase | PSP-1000 32 MB | 33.417 | 30.569 | 2.848 | 29.9 |

The PSP-1000 2D row reproduces upstream's final profile (29.407 / 10.290 /
19.116). The 3D total matches upstream (33.443 ms) while the work/swap split
differs; that difference is recorded rather than explained away.

## Studio profiling findings

Observed with Studio's profiler on raylib-psp benchmarks at the pin; these are
workload findings, not library changes (development is finished).

| Finding | Evidence |
|---|---|
| The 2D showcase spends about half its user CPU in libm trigonometry | sampler + `hotpaths`: `__ieee754_rem_pio2f` 26.4 %, `__kernel_cosf` 13.2 %, `__kernel_sinf` 11.5 % |
| raylib batches 100 B10 triangles into one GE draw | adapter counters: 1 draw / 300 vertices per frame vs native 100 / 300 |
| A static scene's large display list is reused; later frames submit a small setup list | GE capture: frame 0 216 words / 2 draws, frames 1–199 8 words / 1 draw |
| VFPU trig on the 2D showcase cuts CPU work 54 % (6.82 → 3.13 ms Street, 10.24 → 4.71 ms PSP-1000) but leaves the frame unchanged: both are presentation-bound | [`2026-12-06-raylib-2d-vfpu-ab.md`](../measurements/2026-12-06-raylib-2d-vfpu-ab.md) |
| Galaga's user CPU is dominated by the audio conversion chain (~43–47 %), not gameplay; the frame is presentation-bound | [`2026-12-06-galaga-profiling.md`](../measurements/2026-12-06-galaga-profiling.md) |
| f32 audio backend, corrected with 512→1024 frame buffering: listening passes, CPU neutral/worse — **not adopted**; converter cost is likely load-time |
| f32 stereo music assets: no steady-frame change; the converter share seen earlier was load-time, not per-frame — **not adopted** |
| 3D showcase: merge/classify dominate; `__muldf3` not in the top ten — double hypothesis rejected | [`2026-12-06-raylib-3d-and-batch.md`](../measurements/2026-12-06-raylib-3d-and-batch.md) |
| 2D batcher: work 12.6 → 6.8 ms and vertices 16× lower; batched path kept | same file | [`2026-12-06-galaga-audio-f32.md`](../measurements/2026-12-06-galaga-audio-f32.md) |

## How to re-verify

```bash
scripts/check-raylib-pin.sh
cd /home/psp/raylib-psp/psp-tests/samples/psp/psp_showcase && make clean && make FRAMES=600 VSYNC=1
```

Then load the PRX through the lane script and read the `STAT`/`SPLIT` lines.
The pin is recorded in `manifests/raylib-psp.txt` and checked by
`scripts/check-raylib-pin.sh`.

## Provenance

- Upstream rows: raylib-psp's own sprint documents at the pinned commit,
  measured on physical PSP hardware by that project.
- Studio rows: Sprint 28 and this verification, measured on the same two
  consoles; device, toolchain and library hash are in the sprint and
  measurement files.
- No emulator number is used as evidence anywhere in this table.
