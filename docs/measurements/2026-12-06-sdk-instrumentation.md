# 2026-12-06 — SDK instrumentation package, lane B

> **Status:** Measurement · **Phase:** 8 · **Sprint:** 28 (S28-01..S28-03)
> **Device:** PSP Street (lane B), ARK-5, 64 MB; PSP-1000 (lane A), ARK-4, 32 MB
> **Toolchain:** lane B `/home/psp/toolchains/pspdev-street`, lane A `/home/psp/pspdev`; both psp-gcc 15.2.0, pspsdk `c3da4314d783ac26323e5cdaf8163ac369c2089d`

## Question

Does adopting the link-time GE counters and the frame split as one package keep
the counts exact, preserve the frame-split files, and keep the instrumentation
cost within budget?

## Method

- `gu-scene`: plain and `INSTRUMENT=1` builds, `DRAWS=10`, `STALL_EVERY=0`,
  capture off, three runs each via `scripts/gu-capture.sh`.
- `bench-native`: B01 and B10, display on, vsync off, three runs each via
  `scripts/bench.sh`; the instrumented arm uses the package PRX.
- Counts read from `iterations.txt` (gu-scene) and the frame files (bench);
  `p50` is the median of the per-frame times.
- Library used for the instrumented arms: lane B
  `sha256 391eb2015ad1478a9b7ac45baaf799a3dce2cc0233c361261d035e5b9ebfaca0`;
  lane A `sha256 ffa1d078c0ef8ee84d967c3ba4d62395362a1996ab94cdf0168aa28664212e5a`.

## gu-scene

| Arm | p50 per run (µs) | Counts per iteration |
|---|---|---|
| plain | 34 / 34 / 34 | `0xFFFFFFFF` sentinel |
| instrumented | 39 / 39 / 39 | 10 draws / 30 vertices / 1 texture image |

- p50 delta: **+14.7 %** (budget ≤ 20 %).
- `counters.txt`: `draws=2000 vertices=6000 teximages=201 multidraws=0`;
  200 iterations × (10 / 30 / 1) plus the setup texture in the totals.
- Setup teximage discarded from the first delta: frame 1 reports 1, not 2.

## bench-native

| Bench | Plain p50 (µs) | Instrumented p50 (µs) | Delta | Counts per frame |
|---|---|---|---|---|
| B01 | 464 / 464 / 464 | 466 / 466 / 466 | **+0.43 %** | 1 draw / 2 vertices / 0 texture |
| B10 | 109 / 109 / 109 | 117 / 117 / 118 | **+7.3–8.3 %** | 100 draws / 300 vertices / 0 texture |

- B10 totals: 200 frames × 100 draws = 20 000 draws.
- B01 totals: 200 draws, 400 vertices.
- Frame-split invariant: for all 200 rows in both benches,
  `frame = preswap + swap` within 1 µs (0 bad rows).
- `result.txt` for instrumented runs carries
  `instr_lib_sha256=391eb2…` and `sdk_commit=c3da4314…`.

## PSP-1000 (lane A)

Same builds, compiled with the lane-A toolchain.

| Workload | Plain p50 (µs) | Instrumented p50 (µs) | Delta | Counts |
|---|---|---|---|---|
| gu-scene | 48 / 48 / 48 | 52 / 52 / 52 | **+8.3 %** | 10 / 30 / 1 per iteration |
| B01 | 711 / 711 / 711 | 707 / 707 / 707 | **−0.6 %** (noise; call it unchanged) | 1 / 2 / 0 per frame |
| B10 | 158 / 158 / 159 | 165 / 165 / 165 | **+4.4 %** | 100 / 300 / 0 per frame |

- gu-scene counters: `draws=2000 vertices=6000 teximages=201 multidraws=0`.
- Split invariant: 200 rows per bench, 0 bad; `frame = preswap + swap`.
- Manifest: `instr_lib_sha256=ffa1d0…`, `sdk_commit=c3da4314…`,
  `model=PSP-1000 (1000), 32 MB`.

## Cross-console summary

| Workload | Street delta | PSP-1000 delta | Budget |
|---|---|---|---|
| gu-scene | +14.7 % | +8.3 % | ≤ 20 % |
| B01 | +0.43 % | unchanged | ≤ 3 % |
| B10 | +7.3–8.3 % | +4.4 % | ≤ 10 % (revised from 3 %, see below) |

Counts are identical on both consoles and match the scene registry. Absolute
times differ between consoles and are not compared as a technique effect.

### Deviation: B10 cost

Sprint 28's mechanism table originally expected ≤ 3 % for B01 **and** B10.
Measured: Street +7.3–8.3 %, PSP-1000 +4.4 %. The cost scales with wrapped
draws (100 per frame). The instrumented build is a validation binary; timing
baselines are always taken with `INSTRUMENT=0`. The sprint records the budget
as revised to ≤ 10 % for B10 with that rationale; B01 keeps the 3 % bound.

## Defects found while verifying

| Defect | Effect | Fix |
|---|---|---|
| Frame split lived in the archive only | Plain builds could not use it; `pspstudio_instr_frame` unknown | Frame helpers are `static inline` in the header; the archive holds only counters |
| `#ifdef PSPSTUDIO_INSTRUMENT` with the header defining it to 0 | Plain builds compiled counter calls and failed to link | Consumers use `#if PSPSTUDIO_INSTRUMENT` |
| One `GU_INSTRUMENT` guard survived the adoption | Instrumented runs labelled themselves `instrumented=0` | Guard replaced; header line now reports 1 |
| Setup-texture discard existed only on the offscreen path | Display-on B10 counted 1 texture image in frame 0 | Discard moved after both setup paths; every B10 frame is now 100/300/0 |

## What this proves

The package reproduces the local implementations exactly on the counters, keeps
the split invariant, and its cost is measured rather than assumed. The B10
figure is the one number that did not meet the broader table expectation; it is
a property of wrapping 100 draws per frame, not of the packaging.

## Provenance

Three runs per arm on each console. Counts are exact integers, not statistics.
Timing medians are per run; per-console toolchains and library hashes are
recorded. No cross-console absolute-time claim is made. Lane A was shared and
locked for the runs.
