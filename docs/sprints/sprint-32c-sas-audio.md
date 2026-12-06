# Sprint 32c — SAS audio backend spike behind the raylib API

> **Status:** Rejected — SAS is a main-CPU mixer and the references do not use it · **Phase:** 8 follow-up · **Dates:** 2026-12-06
> **Previous:** [Sprint 32b — Galaga/3D/batch profiling](sprint-32b-raylib-galaga-optimisation.md) · **Next:** Sprint 33 — Vita toolchain and transport

Numbering: another bounded follow-up, kept out of Phase 9 (33–37).

## Goal

Prove whether PSPSDK's **SAS mixer** can carry raylib's audio on PSP — sounds
mixed off the main CPU — **without changing raylib's public audio API**, and
measure the CPU and listening result on Galaga.

## Can raylib's API stay unchanged?

**At source level, yes, if the structs stay untouched.** `raylib.h` exposes:

```c
typedef struct AudioStream {
    rAudioBuffer *buffer;       // opaque internal pointer
    rAudioProcessor *processor; // opaque internal pointer
    unsigned int sampleRate, sampleSize, channels;
} AudioStream;
typedef struct Sound { AudioStream stream; unsigned int frameCount; } Sound;
typedef struct Music { AudioStream stream; unsigned int frameCount; bool looping;
                       int ctxType; void *ctxData; } Music;
```

The two internal pointers are opaque, so a SAS backend can keep its voice and
buffer state behind `stream.buffer` without adding fields or changing any
signature. A raylib developer keeps calling `LoadSound`, `PlaySound`,
`SetSoundVolume`, `LoadMusicStream`, `UpdateMusicStream` … unchanged.

What they **can** notice, and the sprint must document rather than hide:

| Area | miniaudio today | SAS constraint |
|---|---|---|
| Simultaneous sounds | effectively bounded by memory | **32 SAS voices**; a 33rd sound needs a policy (oldest/quietest) |
| Stream processors (`AttachAudioStreamProcessor`) | per-frame callbacks | not available in SAS; must fall back or be refused with a log |
| Music streaming | decoded and mixed by miniaudio | SAS voices hold a buffer; long music likely needs the `sceAudio` channel path |
| Pitch/pan/volume | per sound and per music | SAS per-voice pitch/volume; music pitch may need resampling or refusal |
| Latency | block pacing | SAS grain (recommended size) sets granularity |
| Non-PSP builds | miniaudio | unchanged; SAS code stays behind `PLATFORM_PSP` |

So the promise is **API-compatible, not behaviour-identical**. The sprint's job
is to find which of the table's rows actually cost us on Galaga.

## Readiness

- `pspsascore.h` provides `__sceSasInit`, `__sceSasSetVoicePCM`,
  `__sceSasSetPitch`, `__sceSasSetVolume`, `__sceSasCore`; `libpspsascore.a`
  and `libpspsascore` imports are installed.
- SAS needs the AV modules loaded first: `sceUtilityLoadAvModule(PSP_MODULE_AV_AVCODEC)`
  and `PSP_MODULE_AV_SASCORE` (`psputility_avmodules.h`, `psputility_modules.h`);
  `SceSasCore` is 3 616 bytes and must be **64-byte aligned**; the grain is
  64–2048 frames (multiple of 64), voices 1–32, rate fixed at 44 100 Hz.
- Galaga's assets are 44.1 kHz mono s16 — the SAS mix rate — so no resampling
  is needed for the common case.
- The audio path currently in use (miniaudio on a worker thread) and its
  measured cost are known: ~43–47 % of user samples in Galaga, frame
  presentation-bound at 60 fps.
- The f32 output experiment was rejected for audible distortion; SAS is a
  different route, not a retry of that change.
- Sampler + `hotpaths` + Galaga `STATS` provide the measurement.

## Prerequisites, exactly

| Item | Decision |
|---|---|
| AV modules | load AVCODEC and SASCORE with `sceUtilityLoadAvModule`; a failure is a named rejection, not a silent fallback |
| Core storage | `static SceSasCore` with 64-byte alignment, or aligned allocation; `sizeof` is 3 616 B |
| Grain | start at `PSP_SAS_GRAIN_SIZE` (256); `__sceSasCore` fills one interleaved s16 stereo grain, sent with `sceAudioOutputBlocking` |
| Output channel | reserve `sceAudioChReserve` at the grain size; SAS buffer format is interleaved stereo s16 |
| Voices | `maxvoices` up to 32; the policy for a 33rd sound is decided by measurement |
| Build | `RAUDIO_SAS=1` on PSP, link `-lpspsascore -lpsputility -lpspaudio`; default stays miniaudio |
| Hybrid | sounds go through SAS; music/streams keep the `sceAudio` channel path, so the two coexist as separate hardware channels |

## How it will work

| Concern | Decision |
|---|---|
| Build switch | `RAUDIO_SAS=1` on PSP only; default stays miniaudio; non-PSP untouched |
| Public API | `raylib.h` must not change; state lives behind `AudioStream.buffer` |
| Sounds | SAS voices: `__sceSasSetVoicePCM` at load, allocate a voice on `PlaySound`, free on stop/end |
| Music/streams | `sceAudio` output channel fed s16 PCM; decoder stays on the CPU; no miniaudio converter |
| Voice policy | 32 voices; a 33rd is refused with a log or steals the oldest, decided by measurement |
| Unsupported features | stream processors and any unsupported pitch/seek path are logged and either fall back to miniaudio or refused; never silently ignored |
| Measurement | one-voice microbenchmark; Galaga A/B (user samples, frame, listening); both consoles |
| Correctness | listening is part of acceptance; a CPU win with broken output is a rejection |
| Scope of the change | local raylib-psp branch, never installed over the SDK; a single link-time A/B |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S32c-01 | SAS one-voice baseline | psp | M | Sprint 32b | **In progress** | AV modules load, init and voice calls return 0, CPU ~170 µs/grain; output layout still unexplained and the tone is not yet confirmed — see [`2026-12-06-sas-probe.md`](../measurements/2026-12-06-sas-probe.md) |
| S32c-02 | API-compatible sound backend | psp | L | S32c-01 | Ready | `LoadSound`/`PlaySound`/stop/volume/pitch/alias work through the unchanged `raylib.h`; a sample builds with no source change; `git diff raylib.h` empty; the 33rd-voice policy is explicit and logged |
| S32c-03 | Music/stream path | psp | M | S32c-02 | Ready | one streamed track plays through its own `sceAudio` channel while SAS plays sounds; `UpdateMusicStream` keeps it fed; seek/loop/pitch behaviour documented as supported or refused |
| S32c-04 | Galaga A/B and listening | psp | M | S32c-03 | Ready | base vs SAS on both consoles: user samples, frame `STATS`, and a listening verdict; rejected if the output is not clean |
| S32c-05 | Decision and docs | all | S | S32c-04 | Ready | measurement file, catalog row, and a clear verdict: adopt as an optional PSP backend, or reject with the failing row; API limits documented either way |

## Out of scope

- Custom Media Engine code, ME loader or cache protocol; SAS is the supported path.
- Changing raylib's public structs or function signatures.
- Non-PSP audio backends.
- Re-testing the rejected f32 output experiment.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| AV module load fails on the console/CFW | SAS cannot initialise | Named rejection with the return code; no fallback that pretends to mix | Known |
| 32-voice limit | Sounds drop under load | Voice policy with a logged refusal/steal; measure Galaga's peak | Known |
| SAS streaming is not miniaudio streaming | Music path may need a different design | `sceAudio` channel path; document the difference | Planned |
| Stream processors cannot run | Existing effects disappear | Refuse with a log, or fall back to miniaudio when a processor is attached | Planned |
| Grain latency | Perceived lag or crackle | Use the recommended grain; test on both consoles | Planned |
| Listening cannot be automated | A CPU win with bad audio could be recorded as success | Listening is an explicit acceptance step; no adoption without it | Known |

## Verification

- One-voice probe and Galaga on both lanes with the sampler.
- `hotpaths` for base vs SAS; `STATS` frame/work.
- API check: `git diff` on `raylib.h` is empty; a sample builds unchanged.
- Listening verdict from the user.
- `scripts/ci-local.sh` green; `mkdocs build --strict` passes.

## Commands

```bash
export PSPDEV=/home/psp/pspdev PATH=$PSPDEV/bin:$PATH

# Library arm (RAUDIO_SAS is added by the sprint)
cd /home/psp/raylib-psp
make -C src PLATFORM=PLATFORM_PSP RAUDIO_SAS=1 -j8

# App link: SAS plus the existing audio/utility libraries
LIBS="-L/path/to/branch/lib -lraylib -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu \
      -lstdc++ -lm -lpspaudio -lpspsascore -lpsputility -lpthread -latomic"
```

The library arm is linked by absolute path or `-L` order; the installed SDK is
never overwritten.

## Evidence and artifacts

- `docs/measurements/2026-12-XX-sas-audio.md`.
- Branch/commit in `/home/psp/raylib-psp` (local, not pushed), never installed over the SDK.
- Catalog row: adopted as optional backend, or rejected with the failing constraint.

## Definition of Done

- [ ] One-voice SAS path measured.
- [ ] Sound API works with an unchanged `raylib.h`.
- [ ] Music/stream path works or is explicitly refused.
- [ ] Galaga A/B on both consoles with a listening verdict.
- [ ] Catalog and API-limit docs updated.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
