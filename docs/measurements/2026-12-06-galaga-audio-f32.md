# 2026-12-06 — Galaga audio output: f32 backend experiment

> **Status:** Rejected — audible distortion · **Sprint:** 32b (S32b-04, first candidate) · **Phase:** 8 follow-up
> **Device:** Street (lane B) and PSP-1000 (lane A)
> **Branch:** `/home/psp/raylib-psp` `studio/audio-f32`, commit `ee103663` (local, not pushed)
> **Installed SDK:** untouched; Galaga linked the branch library by absolute path

## Question

Galaga's profile put ~43–47 % of user CPU in the audio conversion chain. The
upstream read side is already fast (sprint 105). Can the **output** side stop
running miniaudio's generic per-frame converter?

## Change

- `OnPspDeviceInit`: `playback->format` changed from `ma_format_s16` to
  `ma_format_f32`.
- `OnPspDeviceWrite`: receives f32 and converts to s16 in one tight loop with
  clamp, instead of `memcpy`.
- A marker log (`AUDIO: studio f32 output`) proves the branch library is the
  one linked; Galaga was linked as
  `LIBS="/tmp/audio-lib/libraylib.a -lpng …"`, never by installing over the SDK.

## Results (5 s, autoplay, stage 1)

| Lane | Arm | User samples | `f32_to_s16` | `ma_pcm_convert` | channel conv. | `OnPspDeviceWrite` | fps |
|---|---|---|---|---|---|---|---|
| Street | base | 616 | 61 | 82 | 80 | — | 60 |
| Street | audio | **503** | **0** | 89 | 75 | 12 | 60 |
| PSP-1000 | base | 960 | 73 | 145 | 125 | — | 60 |
| PSP-1000 | audio | **881** | **0** | 143 | 119 | 47 | 60 |

- User CPU samples fall **18 %** on the Street and **8 %** on the PSP-1000.
- `ma_pcm_f32_to_s16` disappears; `ma_pcm_convert` and the channel converter
  remain at roughly the same absolute cost, so they are **not** the output
  conversion — they belong to the read path, which sprint 105 already
  optimised elsewhere.
- Frames stay at 60 fps; the frame-thread `work` figure moves within noise
  (0.65 → 0.76 ms Street, 1.15 → 1.92 ms 1000), so this is **headroom**, not a
  frame gain.

## Correctness

- The app starts its audio device (`17 sounds + 6 tracks`), the music decoder
  thread runs, and no audio error is logged.
- **Listening was not verified.** The user must confirm music/sfx are clean
  before this is considered adoptable.

## Decision — rejected

- **Listening failed.** On the Street the output was described as "very shaky,
  like trembling and slow" — pitch/speed wrong, not a clean conversion. The CPU
  numbers above are therefore not an adoptable headroom claim: the output is
  invalid.
- The branch `studio/audio-f32` is kept only as a record; it is not adopted,
  not installed, and the working `libraylib.a` is restored.
- Likely causes to investigate if revisited: the frame/channel contract between
  miniaudio and the custom backend, or the block pacing after removing the
  internal converter. Do not retry without an ear check and a waveform capture.
- The remaining read-side converter is untouched and still the audio CPU cost.

## Reproduce

```bash
cd /home/psp/raylib-psp && git checkout studio/audio-f32
make -C src PLATFORM=PLATFORM_PSP -j8
cp src/libraylib.a /tmp/audio-lib/libraylib.a
cd /home/psp/galaga-psp && make clean
make -j8 RUN_SECONDS=8 AUTOPLAY=1 START_SCENE=2 SEED=1 \
  LIBS="/tmp/audio-lib/libraylib.a -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu \
        -lstdc++ -lm -lpspaudio -lpthread -latomic -lpspdebug -lpspdisplay \
        -lpspge -lpspctrl -lpspnet -lpspnet_apctl"
```

## Provenance

One 5 s sample per arm per console; sample counts shown. Frame figures from the
game's `STATS`. The installed SDK was restored to its upstream `libraylib.a`
after the runs; the branch keeps the experiment.
