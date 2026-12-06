# 2026-12-06 — Galaga profiling baseline

> **Status:** Measured · **Sprint:** 32b (S32b-01) · **Phase:** 8 follow-up
> **Device:** Street (lane B, 64 MB, ARK-5) and PSP-1000 (lane A, 32 MB, ARK-4)
> **Build:** Galaga `galaga-b2`, `AUTOPLAY=1 START_SCENE=2 SEED=1 RUN_SECONDS=8`, audio on
> **Library:** raylib-psp `57192548`; psp-gcc 15.2.0

## Question

Where does a real game spend its user CPU, and is there a candidate worth a
change?

## Method

Galaga was sampled at 1 kHz for 5 s while stage 1 ran under autoplay. The app
reports its own text base/size into `host0:/sampler/app.txt`; the sampler
appends it to the module table. ELF: `galaga.elf` (3,850 text symbols).

The only source change is that self-report, added in
`src/infra/raylib_impl/Game.cpp` (module name arrives quoted as `"galaga"`, so
the quotes are stripped before the match).

## Results

### Lane B — Street

| Share | Samples | Symbol |
|---|---|---|
| 16.2 % | 100 | `memset` |
| 14.4 % | 89 | `ma_pcm_convert` |
| 12.2 % | 75 | `ma_channel_converter_process_pcm_frames` |
| 11.0 % | 68 | `ma_pcm_f32_to_s16` |
| 8.0 % | 49 | `memcpy` |
| 6.5 % | 40 | `ma_device__handle_data_callback` |
| 3.1 % | 19 | `OnSendAudioDataToDevice` |
| 2.3 % | 14 | `DrawTexturePro` |

616 user samples, 2 unknown (**99.7 % attributed**). `STATS`: 57 fps at 5 s,
work 0.73 ms.

### Lane A — PSP-1000

| Share | Samples | Symbol |
|---|---|---|
| 17.1 % | 164 | `memset` |
| 15.1 % | 145 | `ma_pcm_convert` |
| 13.0 % | 125 | `ma_channel_converter_process_pcm_frames` |
| 9.3 % | 89 | `memcpy` |
| 8.3 % | 80 | `glTexImage2D` |
| 7.6 % | 73 | `ma_pcm_f32_to_s16` |
| 5.1 % | 49 | `ma_device__handle_data_callback` |
| 2.5 % | 24 | `OnSendAudioDataToDevice` |

960 user samples, 4 unknown (**99.6 % attributed**). `STATS`: 60 fps,
work 1.15 ms.

## Reading

- The **audio conversion chain** is the dominant user cost on both consoles:
  `ma_pcm_convert` + channel converter + `f32_to_s16` + device callback +
  `OnSendAudioDataToDevice` ≈ **47 % (Street) / 43 % (1000)** of user samples.
  `memset`/`memcpy` add another 24–26 % and are at least partly the same
  pipeline (buffer clear and copy).
- Game logic, sprites and text are small: `DrawTexturePro` 1.5–2.3 %,
  `GetGlyphIndex` 1.5 %, `DrawRectangleRec` 1.6 %.
- The frame is at 60 fps (57 during the 5 s window on the Street) with work
  under 1.2 ms: the game is presentation-bound, so an audio change buys
  headroom and underrun margin, not frame rate.

## Candidate

The converter is inside raylib's miniaudio path (`src/raudio.c`,
`src/platforms/raudio_psp.c`), not Galaga. The upstream project already made
the **read** side cheap (sprint 105: static 593 → 44 µs, stream 579 → 90 µs);
what remains here is the output conversion and buffer handling around the
device callback.

Changing it means a library experiment, which Sprint 32b's current rules
forbid. The decision is recorded for S32b-04: either allow a local, uninstalled
library branch for the A/B, or keep it as a fork candidate and close the target
with this evidence.

## Provenance

Two consoles, one 5 s sample each; sample counts shown. The workload is the
real game, not a synthetic scene. No emulator numbers.
