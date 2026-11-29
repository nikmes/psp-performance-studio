# 2026-11-29 — GU counters and symbolization

> **Status:** Measured · **Sprint:** 6 · **Phase:** 2
> **Related:** [`../sprints/sprint-06-profiler-block.md`](../sprints/sprint-06-profiler-block.md), [ADR-0018](../decisions/0018-sampling-requires-kernel.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, `/home/psp/psp-lanes/street`, `pspdev-street` |
| Scene | `target/psp/gu-scene/`: 200 iterations × 10 draws, one texture image per iteration |
| Binaries | plain `158 074` bytes, instrumented `159 186` bytes |
| Instrumentation | link-time `--wrap` for `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuTexImage` |
| Provenance | **Measured** |

## Counters are exact

Instrumented run reports:

```
draws=2000 vertices=6000 teximages=201 multidraws=0
```

200 iterations × 10 draws = 2 000, six vertices each = 6 000, and one texture
image at setup plus one per iteration = 201. The wrappers count what the
application actually issued, without the application's source knowing.

`multidraws=0` because the scene calls `sceGuDrawArray` only. The
`sceGuDrawArrayN` wrapper compiles and links but is **never exercised**, so its
counter is unverified; a scene that calls it is needed before that count can be
trusted. `sceGuSendCommandList` is not in this toolchain's header and is not
wrapped.

## Overhead

Three runs each, reset between runs:

| Run | Plain (µs) | Instrumented (µs) |
|---|---|---|
| 1 | 6 097 | 6 562 |
| 2 | 5 986 | 6 555 |
| 3 | 6 095 | 6 561 |
| Median | **6 095** | **6 561** |
| Spread | 1.8 % | 0.1 % |

**Instrumentation cost: +466 µs on 6 095 µs = 7.6 %**, with a spread small
enough to trust the number. On a draw-heavy loop where each call is a few
microseconds, per-call counting is not free; it is, however, far from the
"changes everything" cost that makes instrumentation useless.

## Symbolization

`core/symbols` parses ELF32 `.symtab`/`.strtab` and resolves an address against
a module base:

- a function with a size resolves only inside its range;
- a zero-sized symbol resolves by nearest-preceding, which is what assembly
  labels need;
- anything else returns **`unknown`** — an explicit bucket, never a guessed
  neighbour.

Three tests: a known function, the unknown bucket at three positions, and
rejection of truncated, foreign and 64-bit files.

### What this does not support

- Frame time or GE semantics; the scene draws, it does not measure the GE.
- DWARF line attribution.
- Other scenes; 7.6 % is this scene's number, and a call-light loop would show
  less relative cost.

## Raw artifacts

`/home/psp/evidence/gu-scene/2026-11-29/`: both binaries; counter and timing
files were read from the lane root.

## Provenance

**Measured.** The percentage is **Derived** from the medians.
