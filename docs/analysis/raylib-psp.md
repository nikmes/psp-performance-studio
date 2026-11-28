# raylib-psp — Performance Study

> **Status:** Draft · **Date:** 2026-11-28 · **Commit:** `d1a9ccd7374ae520145fb7ab9d05111d7f54cf78`
> **Checkout:** `/home/psp/raylib-psp` (branch `master`, `6.2-431-gd1a9ccd7`)

## Scope

Studied: the PSP build path, the on-device measurement harness and the GE driver substitution mechanism. Not studied: the raylib renderer internals beyond the PSP driver boundary, the audio path, or any scene content.

This note is about **method**, not about raylib's feature set. The value for PSP Performance Studio is that this checkout already runs the kind of measurement loop Studio intends to automate, on the same two consoles.

## Observed techniques

| Technique | Evidence (path/line) | Claimed benefit | Verified? |
|---|---|---|---|
| Device work behind an explicit approval guard (`PSP_DEVICE_APPROVED=1`), refusing otherwise | `tools/psp-bench.sh:21`, `:66` | An agent or script cannot reset a console by accident | Yes, read |
| Scene driven by frame index, so frame *N* is identical on every build | `tools/psp-bench.sh:7` | A/B runs compare the same work, not a similar-looking scene | Yes, read |
| Two runs per point with a 2 % disagreement warning | `tools/psp-bench.sh:11`, `--tolerance` | Catches a noisy point instead of averaging it away | Yes, read |
| Machine-readable summary lines printed by the sample itself: `STAT n= avg= fps=` and `SPLIT n= work= swap=` | `psp-tests/samples/psp/psp_showcase/main.c:178-179` | The harness parses numbers the device produced, not numbers the host inferred | Yes, read |
| Frame split into work time and buffer-swap time | same, `SPLIT` | Separates CPU/GE work from presentation cost — a distinction Studio needs | Yes, read |
| Link-time `--wrap` counters for draws/binds | `tools/psp-bench.sh:9` | Instrumentation without editing the library source | Yes, read |
| Installed library hash recorded per run; `--rebuild` required to change it | `tools/psp-bench.sh:12`, `:31` | A run names the exact library that produced it | Yes, read |
| Content hash over object files instead of the archive, because the archive embeds `__DATE__` | `tools/pspgu-build.sh:19-21` | Reproducible build identity where archive bytes are not stable | Yes, read |
| GE driver substitution: `pspGL` replaced by `pspgu` over `libGL.a`, with `--restore`, `--check`, `--verify-repeat` | `tools/pspgu-build.sh:1-24` | Driver-level comparisons on one application binary | Yes, read |
| VRAM returned by lowering depth: 272 KiB back with `--depth=0` | `tools/pspgu-build.sh:6` | Quantified memory cost of one feature, stated as a lever | Reported, not measured here |
| Reset-then-pipe deployment: `pspsh -e "reset"`, then pipe `./x.prx` into `pspsh` with a timeout sized to the frame count | `tools/psp-bench.sh:125-127` | Unattended on-device runs with a bounded runtime | Yes, read |

## What Studio should adopt

- **The approval guard, verbatim in spirit.** Any Studio path that resets, flashes or overwrites on the device must require an explicit, per-session opt-in. This belongs in the target-agent design, not only in shell scripts.
- **Deterministic scenes keyed to frame index.** Studio's benchmark runner should take the frame index as the only source of animation state, so a rerun is comparable by construction.
- **The `STAT`/`SPLIT` split.** "Work" and "swap" are different bottlenecks; a single ms figure hides which one moved. Studio's timeline should carry both from day one.
- **Hash-of-what-was-run.** Every measurement manifest should record a content hash of the built artefact, not a file timestamp.
- **Parse device-printed lines as the primary evidence.** A host-side stopwatch measures the host and the USB link, not the console.

## What Studio should measure

- Whether the 2 % run-to-run tolerance holds on the Street at 333 MHz for a comparable scene, or whether two runs are insufficient — the 10–30 % fault rates seen elsewhere suggest the harness needs a control run, not just a repeat.
- The real cost of the driver substitution path: does swapping `libGL.a` change the application binary, and therefore the code layout, enough to move the numbers?
- How much of the reported swap time is the GE finishing versus the display waiting.

## What Studio should reject

- **Silent defaults.** `psp-bench.sh` refuses to guess configuration; Studio must not silently pick a driver, clock or texture format and then report a number without naming it.
- **`exit` on a `resetonexit=1` console.** raylib-psp's scripts reset deliberately at the start of a run. Studio should end sessions with `close` and reset only as an explicit action, because the user's consoles carry state (see [`transport-audit.md`](../transport-audit.md)).

## Open questions

- Does the `SPLIT` figure come from `sceDisplayWaitVblankStart` alone, or is the GE sync included?
- Are the `--wrap` counters cheap enough to leave enabled in a production profile build?
- Does `pspgu` expose per-draw state changes that could feed Studio's GE analyzer, or only counts?

## License and attribution

License reviewed: **not yet**. raylib is zlib-licensed; PSP additions in this checkout are under the same repository licence. No code was copied into this project, and none may be before the license gate in [ADR-0016](../decisions/0016-distribution-and-licensing-gate.md).
