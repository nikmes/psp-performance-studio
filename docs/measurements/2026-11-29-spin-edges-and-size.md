# 2026-11-29 — Call-chain edges, code size and I-cache footprint

> **Status:** Measured · **Sprint:** 8 · **Phase:** 2
> **Related:** [`../sprints/sprint-08-aggregation-and-gate.md`](../sprints/sprint-08-aggregation-and-gate.md), [`2026-11-29-instrumented-hotpaths.md`](2026-11-29-instrumented-hotpaths.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Workload | `target/psp/spin/`, thread `spin-main`, priority `0x18` |
| Builds | `spin-instr.prx` 155 290 B, `spin-plain.prx` 153 778 B (`-DSPIN_PLAIN`) |
| Run | `scripts/spin-counts.sh`, 5 s per run, 3 runs per build, `modinfo @Spin` captured |
| Provenance | **Measured** |

Each round now calls `hot_loop` once, `light_loop` four times, and one
`outer_loop → mid_loop → inner_loop` chain.

## Edge counts

| Run | `hot` | `light` | `outer` | `mid` | `inner` | `outer>mid` | `mid>inner` |
|---|---|---|---|---|---|---|---|
| 1 | 7 120 | 28 480 | 7 120 | 7 120 | 7 120 | 7 120 | 7 120 |
| 2 | 7 120 | 28 480 | 7 120 | 7 120 | 7 120 | 7 120 | 7 120 |
| 3 | 7 120 | 28 480 | 7 120 | 7 120 | 7 120 | 7 120 | 7 120 |

All three chain functions equal `rounds`; `light_loop` equals `4 × rounds`; each
edge equals the number of times its callee was entered, which is `rounds` by
construction. Zero malformed lines.

## Ranking

```
counts: 7 functions, 0 malformed lines
1  hot_loop  calls=7120  ticks_us=4316432  us_per_call=606.24
2  light_loop  calls=28480  ticks_us=620241  us_per_call=21.78
3  outer_loop  calls=7120  ticks_us=31553  us_per_call=4.43
4  mid_loop  calls=7120  ticks_us=22821  us_per_call=3.21
5  inner_loop  calls=7120  ticks_us=13965  us_per_call=1.96
6  mid_loop>inner_loop  calls=7120  ticks_us=0  us_per_call=0.00
7  outer_loop>mid_loop  calls=7120  ticks_us=0  us_per_call=0.00
```

`hot_loop` stays rank 1. The chain is nested, so `outer_loop` includes
`mid_loop`, which includes `inner_loop`; the per-level deltas are 1.22 µs and
1.25 µs. Edge rows carry zero ticks by design — the callee's time is already on
the callee's row, and counting it again would double it.

## Overhead

| Build | Run 1 | Run 2 | Run 3 | Median rounds | ms per round |
|---|---|---|---|---|---|
| Plain | 7 218 | 7 218 | 7 218 | **7 218** | 0.6927 |
| Instrumented | 7 120 | 7 120 | 7 120 | **7 120** | 0.7022 |

**Cost: +1.38 %**, up from +0.85 % in Sprint 7 because the chain adds three
timed calls and two edge increments per round. Zero spread between runs.

## Code size

| Source | Bytes | Note |
|---|---|---|
| ELF `.text` section | 115 168 | first executable PROGBITS |
| ELF executable `PT_LOAD` FileSiz | 122 000 | what the loader maps as text |
| `modinfo @Spin` TextSize | 122 896 | measured on the console |
| `modinfo @Spin` Segment 0 | 150 844 | text plus read-only data |

- **Segment versus console: 122 000 vs 122 896 = +0.73 %**, inside the 2 %
  tolerance. The 896-byte remainder is consistent with the ABIFLAGS section and
  alignment padding, and is reported rather than absorbed.
- **`.text` versus TextSize: 115 168 vs 122 896 = +6.7 %**, and this is
  structural, not noise: TextSize covers the whole executable segment —
  `.init`, `.fini`, `.sceStub.text`, library stubs, `.rodata`, `.eh_frame` — of
  which `.text` is the largest part. Comparing `.text` with TextSize directly
  would be the wrong comparison.
- Load base from `modinfo`: `0x08804000`, matching the expected user range.

## I-cache footprint

Documented instruction cache: 16 KB (16 384 B), from
[`../project-overview.md`](../project-overview.md) — a documented figure, not a
measured one.

| Measure | Bytes | Share of 16 KB |
|---|---|---|
| Hot set: `hot_loop`, `light_loop`, `outer_loop`, `mid_loop`, `inner_loop` (52 + 44 + 44 + 16 + 16) | 172 | 1.05 % |
| Module executable segment (`TextSize`) | 122 896 | **750 %** |

**Verdict: the hot set fits trivially; the module does not fit and cannot.** Its
122 896 bytes of executable content are 7.5× the cache, so instruction misses
while running through call paths outside the hot set are possible. The hot set
being 172 bytes is the reason the measured loop repeats at a stable cost; it is
not evidence that the whole application is cache-resident.

## Symbolization with a real base

```
resolve spin-plain.elf --base 0x08804000 0x08804380 0x088043b3 0x08820390
text_size=115168 text_segment=122000
0x8804380 hot_loop
0x88043b3 hot_loop
0x8820390 unknown
```

`0x08804000` is the load base `modinfo @Spin` reported; `0x380` is `hot_loop`'s
offset in the ELF; `0x1c390` falls in a gap after a sized symbol and lands in
`unknown`, which is the bucket being explicit, not a failure.

## Artifacts

`/home/psp/evidence/spin/2026-11-29-c/`: `plain-{1,2,3}/` and
`instr-{1,2,3}/` each with `result.txt`, `uid.txt`, `modinfo.txt`, and
`counters.txt` on the instrumented runs.

## Provenance

**Measured** on lane B. Counts are exact by construction and compared with
`rounds`; overhead is three runs per build with identical values; both size
numbers were read from the console and the ELF in the same run. The 16 KB cache
figure is **documented**, and the verdict says so.
