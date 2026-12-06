# 2026-12-06 — Galaga music as f32 stereo: asset pre-conversion A/B

> **Status:** Measured — no steady-frame gain · **Sprint:** 32b (audio follow-up)
> **Device:** Street (lane B) · **Music:** 6 tracks converted, 17 sounds unchanged

## Question

The Galaga profile showed `ma_pcm_convert` and the channel converter at
~25 % of user samples. Pre-converting the six music WAVs (44.1 kHz mono s16)
to **44.1 kHz stereo f32** should make the stream conversion an identity and
remove that cost. Does it?

## Method

- Generated float32 stereo WAVs for the six music files; the 17 short sounds
  stayed s16.
- Galaga normally prefers `ms0:/PSP/GAME/GALAGA/` when its font probe succeeds.
  To isolate the asset change, the experiment forced `host0:/galaga/` and used
  a `GALAGA_AUDIO_DIR` build switch (`format44k` vs `format44k-f32`).
- Same deterministic flags (`AUTOPLAY=1 START_SCENE=2 SEED=1`), sampler at
  1 kHz for 5 s, started 1 s after launch.
- Both arms loaded `17 sounds + 6 tracks`; frame `STATS` stayed 60 fps.

## Results

| Arm | User samples | `f32_to_s16` | `ma_pcm_convert` | channel conv. |
|---|---|---|---|---|
| host0, s16 music | 351 | 43 | — | — |
| host0, f32 music | 347 | 48 | — | — |

- The read-side converters **do not appear in either steady-state arm**.
- The output `f32_to_s16` remains in both (the backend is s16; this experiment
  did not change it).
- No steady-frame gain from the f32 music files.

## What the earlier 43–47 % was

The earlier profile had the sampler running while the **ms0 assets were still
loading/converting**; the converter share was load-time work, not a per-frame
cost. That also explains why the `raudioPspReadFast` slow-path logging never
fired during gameplay.

Caveat: the host0 baseline (351 user samples) is not comparable with the
earlier ms0 run (616); the within-run A/B above is.

## Verdict

- **No steady-frame win.** Asset pre-conversion is not adopted.
- The audio converter cost is **load-time**. If load time matters, that is a
  separate measurement (boot/load split), not a frame optimisation.
- Sources, assets and the console build were restored; the temporary
  `format44k-f32` directory was removed from the lane root.

## Next

The steady-frame audio cost that remains is the s16 output conversion
(`f32_to_s16`), which the f32-backend experiment addressed but did not make
cheaper. The audio line can be closed unless load time becomes a target.
