# 2026-12-06 — Galaga audio output: f32 backend experiment

> **Status:** Listening-verified after the buffer fix; CPU neutral — not adopted as an optimisation · **Sprint:** 32b (S32b-04) · **Phase:** 8 follow-up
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

## Root cause of the first failure, and the fix

The first build was genuinely broken, not a mystery:

- The channel is reserved for **1024 frames**, but after the format change
  miniaudio delivered **512 frames** per callback.
- The old path zero-filled the second half and still sent 1024 frames, so the
  hardware played half-speed with a silent gap every block.
- Fix: buffer two 512-frame callbacks, convert them, and send one full
  1024-frame block (`studio/audio-f32-v2`, commit on the branch).
- Capture after the fix: `frameCount=512 frames=1024`, max 12631, RMS 4384,
  only 10 zero samples in 8192 — a continuous waveform.

**Listening:** confirmed clean on the Street (music and effects at the correct
pitch/speed).

## Corrected CPU result

| Lane | base user samples | f32 v2 user samples | Change |
|---|---|---|---|
| Street | 616 | 618 | neutral |
| PSP-1000 | 960 | 1 066 | worse |

The earlier −18 %/−8 % was measured on the broken output and does not survive
the fix. The f32 path removes the generic output converter but adds the same
work as a tight loop plus buffering; net CPU is neutral on the Street and worse
on the 1000. Frames stay at 60 fps either way.

## Decision

- **Listening: passed.** **CPU: no win.** The change is kept on the local
  branch as a correctness reference, **not adopted** as an optimisation and not
  installed over the SDK.
- The installed `libraylib.a` is restored to upstream.

## Item 2 — the remaining converter

Slow-path logging in `raudioPspReadFast` did not fire during gameplay, so the
`ma_pcm_convert` / channel-converter samples are not the callback read path.
The likely location is **load-time music conversion** (six WAV tracks) or the
decoder thread, not the steady frame. That needs a separate measurement with
the sampler started after loading, or an asset pre-conversion A/B (f32 stereo
WAVs). No change was made.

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
