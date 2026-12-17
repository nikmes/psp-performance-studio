# 2026-12-17 — Storm-street 2D demo benchmark and CPU profile

> **Status:** Measured · **Scope:** `raylib-psp` `psp_2d_storm_street` (storm-street demo)

## Environment

| Field | Value |
|---|---|
| Date | 2026-12-17 |
| Device model | PSP Street (E1000), 64 MB — lane B |
| Motherboard revision | not re-queried this session |
| Firmware / CFW / HEN | ARK-5 (lane B baseline per existing measurements) |
| CPU / GPU clock | default PSP clocks (not overclocked) |
| Storage medium | `host0:` via PSPLink, root `/home/psp/psp-lanes/street` |
| Host OS and version | Linux, host `psp` |
| PSPLink / USBHostFS revision | `pspsh` / `usbhostfs_pc` lane B on port 10000 |
| Measurement (repository) commit | `psp-performance-studio` `6fa25ce` |
| Checkout commit hashes | `raylib-psp` `5775090a8` + uncommitted working tree (storm demo, PSP culler fix, bench instrumentation); `libmeaudio` `45c8582` |
| Library / driver | installed `libraylib.a` sha256 `5f472a483147833b…`; pspgu driver **b63**; `BUILD id=unknown opt=-O3 batch=1 merge=1 direct=1 fastquad=1 cull=1 sincos=1 texfmt=8888 gcc=15.2.0` |
| Method | Fixed 600-frame deterministic runs (`FRAMES=600`) with `STAT`/`SPLIT` from `GetFrameTime` and wrapped `eglSwapBuffers`; two runs per arm; CPU profile with Studio sampler (`tools/psp-profile.sh`, 1000 Hz, 5 s after 2 s warmup, self-report symbols) |
| Provenance | Measured (timings, counts, samples, hotpaths); binds/frame derived from code |
| Raw artifacts | `/home/psp/evidence/storm-bench-20261217/` (`vsync1_run{1,2}.log`, `vsync0_run{1,2}.log`, `.elf`, `storm_profile.{prx,elf}`, `profile1/`) |
| Related sprint | ad-hoc measurement of the storm-street demo (Sprint 133 follow-up work) |

## Build and demo configuration

- Demo: `psp-tests/samples/psp/psp_2d_storm_street` (240×136 virtual ×2; 3 parallax
  layers; Light2D half-res target; traffic pool max 3 visible; pedestrians; moon; rain +
  thunder audio stream; `suspense.mod` on the ME sequencer, sample data attenuated 12 dB
  in RAM).
- Demo CFLAGS: `-Wall -O2 -I… -DPLATFORM_PSP -DGRAPHICS_API_OPENGL_11 -DPSP_BATCH=1`
  plus `-DWRAP_COUNTERS -DWRAP_GU_ONLY` and `-Wl,--wrap=sceGuDrawArray
  -Wl,--wrap=eglSwapBuffers`. Native backend (`NATIVE=1`), no `libGL`.
- Note: in the fixed-frame benchmark build, per-60-frame `FRAME` logs are suppressed;
  `STORM` audio/music stays enabled (real workload).

## Benchmark results — PSP Street, lane B, 600 frames, 2 runs each

| Arm | Run | avg (ms) | fps | work (ms) | swap (ms) | GE draws / frame |
|---|---|---|---|---|---|---|
| `VSYNC=1` | 1 | 20.460 | 48.9 | 15.134 | 5.325 | 17.007 (`gudraws=10204`) |
| `VSYNC=1` | 2 | 20.488 | 48.8 | 15.135 | 5.353 | 17.007 |
| `VSYNC=0` | 1 | 15.453 | 64.7 | 15.371 | 0.081 | 17.007 |
| `VSYNC=0` | 2 | 15.436 | 64.8 | 15.356 | 0.080 | 17.007 |

- Run-to-run repeatability: 0.002–0.028 ms average, 0.001 ms work.
- The frame work is ~15.1–15.4 ms against the 16.683 ms 60 Hz period (~1.3–1.5 ms
  headroom). The `VSYNC=1` average of 20.46 ms means the frame is **not locked at
  60 fps** on this build: it alternates between one and two vsync periods (~49 fps
  average), consistent with work sitting close to the period plus jitter.
- `gudraws` is one `sceGuDrawArray` per GE submission: 10,204 / 600 = **17.0 GE draws
  per frame**. The counter harness runs in `WRAP_GU_ONLY` mode, so GL-level texture
  bind counts are not collected here; code audit of the frame path finds 4 texture
  binds per frame (shapes → light falloff → lightmap target → shapes) — derived, not
  measured by this wrap build.
- 480×272 pixels, 4 textures in the steady frame; 10204 GE draws / 600 frames.

## CPU profile — `tools/psp-profile.sh`, 1000 Hz, 5 s, warmup 2 s

Profile build: `FRAMES=0 VSYNC=1 PSP_PROFILE_SELF=1`; module `psp_2d_storm_street`
(ELF symbols self-reported). Summary: **4933 samples — 3726 user, 1207 kernel,
0 unknown (100.0 % user attributed)**.

| Share | Samples | Symbol |
|---|---|---|
| 39.3 % | 1466 | `psp_2d_storm_street!DrawRectanglePro` |
| 15.2 % | 567 | `psp_2d_storm_street!memcpy` |
| 8.6 % | 320 | `psp_2d_storm_street!rlpspNativeGetMatrixModelview` |
| 3.7 % | 139 | `psp_2d_storm_street!DrawRectangle` |
| 3.4 % | 126 | `psp_2d_storm_street!main` |
| 3.2 % | 121 | `psp_2d_storm_street!fillAudioBuffer` |
| 2.5 % | 95 | `psp_2d_storm_street!drawTree.constprop.0` |
| 2.4 % | 89 | `psp_2d_storm_street!__ieee754_rem_pio2f` |
| 2.3 % | 84 | `psp_2d_storm_street!drawSkylineTile` |
| 1.6 % | 59 | `psp_2d_storm_street!drawLightConeLocal…` |
| 1.5 % | 56 | `psp_2d_storm_street!drawCloudsTile` |
| 1.3 % | 50 | `psp_2d_storm_street!__kernel_cosf` |
| 1.2 % | 45 | `psp_2d_storm_street!__kernel_sinf` |
| 1.2 % | 45 | `psp_2d_storm_street!rlGetMatrixModelview` |
| 1.0 % | 39 | `psp_2d_storm_street!lrintf` |
| 0.8 % | 30 | `psp_2d_storm_street!UpdateAudioStreamInLockedState…` |
| 0.8 % | 30 | `psp_2d_storm_street!sinf` |
| 0.7 % | 25 | `psp_2d_storm_street!DrawRectangleRec` |

## Reading

- **Rectangle/cull path dominates.** `DrawRectanglePro` (39.3 %) + the per-rectangle
  modelview fetch (`rlpspNativeGetMatrixModelview` 8.6 % + `rlGetMatrixModelview`
  1.2 %) + `DrawRectangle`/`DrawRectangleRec` (4.4 %) account for about **53 % of CPU**.
  This scene emits thousands of small rectangles per frame, and the PSP culler now calls
  `rlGetMatrixModelview()` and transforms the bounds on every one. This is the largest
  single lever: cache the camera transform once per frame / avoid per-rectangle matrix
  lookup, or skip the cull when the transform is a known 2D camera.
- **`memcpy` 15.2 %** is the next largest item. Its caller was not isolated in this
  run; the likely candidates are the pspgu arena copies of batched vertex runs per
  flush (`arenaCopy` / buffer staging) and audio stream conversion copies. Needs a
  call-graph/deeper attribution pass before treating as a target.
- **Trig (~5.7 %)** from `sinf`/`cosf`/`__kernel_*`/`__ieee754_rem_pio2f` comes from
  per-frame motion math (car/glitch, exhaust, wheels, pedestrians, wind). VFPU
  `PSP_SinCos` or cheaper precomputed tables would reduce it.
- **Audio ~5 %** (`fillAudioBuffer` 3.2 %, stream update 0.8 %, `lrintf` 1.0 %) is the
  rain/thunder generator and stream conversion on the main CPU; the MOD track itself
  runs on the ME (not in these hotpaths).
- Scene drawing functions (trees, skyline, clouds, cones) are individually small
  (1–2.5 % each), confirming the cost is in the shared rectangle submission path, not
  the per-object art code.

## Raw evidence

- `vsync1_run1.log`, `vsync1_run2.log` — `STAT n=600 avg=20.460/20.488 work=15.134/15.135
  swap=5.325/5.353`, `COUNT STORM … gudraws=10204`.
- `vsync0_run1.log`, `vsync0_run2.log` — `avg=15.453/15.436`, `work=15.371/15.356`.
- `profile1/hotpaths.txt`, `profile1/samples.bin`, `profile1/meta.txt`,
  `profile1/summary.txt` — sampler run, 4933 samples, 100 % user attribution.

## Sprint 134 follow-up (2026-12-17) — result

Measured on PSP Street (Lane B, lib `eec74419…`, driver `b63`), two runs per arm:

| stage | VSYNC=0 work | notes |
|---|---|---|
| baseline (T0) | 15.369 / 15.360 ms | VSYNC=1 20.487/20.486 ms, work 15.142/15.147; profile 4932/3694 user |
| T1 cull transform cache | 13.915 / 13.912 ms | `rlpspNativeGetCull2D`, capture 0 diff |
| T2 pinned no-copy sprite batch | 11.970 / 11.975 ms | `pspguDrawSpritesPinned`, capture 0 diff |
| T4/T5/T6 demo culling + trig/audio | **8.450 / 8.450 ms** | −45.0 % from baseline; VSYNC=1 16.789/16.790 ms, 59.6 fps; capture 0 diff |
| T5 `TRIG_VFPU=1` arm | 7.972 / 7.977 ms | −48.1 %; capture pixel diff 0/130560 |

Final profile: 4882 samples (2604 user, 2278 kernel, 1 unknown), `DrawRectanglePro` 53.0 % of user,
`fillAudioBuffer` 4.8 %, `DrawRectangle` 4.7 %, `drawSkylineTile` 4.1 %, `drawRain` 3.8 %; `memcpy`
and `lrintf` no longer in the top paths. Gates: `basic_shapes`/`batch_check` captures 0 diff,
`psp_showcase` `FBHASH 86b1e3c2` and capture 0 diff, `light2d_probe` PASS. Evidence under
`/home/psp/evidence/p7s8/`.
