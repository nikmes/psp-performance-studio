# 2026-12-04 — Benchmark harness and the native adapter

> **Status:** Measured · **Sprint:** 14 · **Phase:** 5
> **Related:** [`../sprints/sprint-14-benchmark-harness.md`](../sprints/sprint-14-benchmark-harness.md), [`../sprints/sprint-15-library-adapters.md`](../sprints/sprint-15-library-adapters.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Adapter | native (sceGu/sceGum), offscreen, `display=off` |
| Builds | `bench-native-plain.prx` 162 226 B, `bench-native-instr.prx` 162 618 B |
| Runs | four benchmarks × three plain runs, plus one counted run each, reset between runs |
| Provenance | **Measured** |

## Frame time

| Benchmark | Run 1 p50 | Run 2 p50 | Run 3 p50 | p99 range |
|---|---|---|---|---|
| B01 clear | 33 µs | 34 µs | 33 µs | 35–37 µs |
| B05 64 sprites | 121 µs | 121 µs | 121 µs | 124–160 µs |
| B10 100 triangles | 100 µs | 100 µs | 100 µs | 103–139 µs |
| B27 100k transforms | 36 024 µs | 36 024 µs | 36 025 µs | 36 114–36 118 µs |

- Clear is the floor at **33 µs**: submission with no draw work beyond the clear itself.
- 64 sprites cost **121 µs**, 100 triangles **100 µs** — sprite work is heavier per
  frame here because each sprite is two separate draws (128 draws versus 100).
- B27 is **36 ms per frame**: 100 000 iterations of four dot products. That is
  roughly four times the 4×4 matmul cost measured in Sprint 13, as expected.
- B27's spread is under 0.01 %; the GU benchmarks show p99 outliers of 40–60 %,
  the same pattern seen in Phases 3–4.

## Counts, and a finding about clear

One counted run per benchmark, counters reset after setup:

| Benchmark | Draws per frame | Vertices per frame | Teximages per frame | Window total draws |
|---|---|---|---|---|
| B01 | **1** | **2** | 0 | 200 |
| B05 | 128 | 384 | 0 | 25 600 |
| B10 | 100 | 300 | 0 | 20 000 |
| B27 | 0 | 0 | 0 | 0 |

**`sceGuClear` is implemented as a two-vertex draw in this GU library.**
Disassembling `libpspgu.a` shows `sceGuClear.o` references `sceGuDrawArray`, and
the counter reports exactly one draw and two vertices per clear. A "clear
benchmark" is therefore not draw-free, and the scene's expectation was corrected
from 0/0 to 1/2 rather than the counter being "fixed" to match a wrong idea.

The setup texture was leaking into frame 0 (`teximages=1`); the adapter now
discards counters after setup, and every recorded frame shows 0.

The counted run's own timings (32 / 130 / 107 / 36 022 µs) are about **+7 %** on
B05 and B10 against the plain build — the price of two wrapped calls per draw.
They are not the benchmark numbers; the plain runs above are.

## The raylib adapter is absent, with a reason

`bench.sh --adapter raylib` writes:

```
bench=B05
adapter=absent
reason=raylib requires a display; deferred to Sprint 15
```

raylib-psp's PSP platform ends a frame with `eglSwapBuffers`; it cannot render
offscreen. Comparing it with an offscreen native run would compare a frame that
waits for a screen with one that does not. Sprint 15 owns the display-mode
contract (same mode for both, swap excluded from the window) before any ratio is
quoted.

## Harness result sample

```
bench=B10
adapter=native
run=2
p50_us=100 p99_us=103 total_draws=20000 slowest_index=156 slowest_us=163
model=PSP Street (E1000), 64 MB
cfw=ARK-5
toolchain=psp-gcc (GCC) 15.2.0
library=pspsdk
git_commit=c6b9d83
date=2026-12-04T…
```

## Artifacts

`/home/psp/evidence/benchmarks/2026-12-04/<bench>-native/run-{1,2,3}/` with
`<bench>-native-frames.txt`, `device.txt` and `result.txt`.

## Provenance

**Measured** on lane B. The clear finding is derived from both the counter and
the library's object file; the raylib absence is a capability fact, not a
measurement failure.
