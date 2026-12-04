# 2026-12-04 — VFPU, Media Engine and the cache verdict

> **Status:** Measured (two negative results recorded) · **Sprint:** 13 · **Phase:** 4
> **Related:** [`../sprints/sprint-13-vfpu-me-cache.md`](../sprints/sprint-13-vfpu-me-cache.md), [ADR-0015](../decisions/0015-vfpu-canonical-benchmark.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Modules | `target/psp/vfpu-bench/` (156 410 B), `target/psp/mecheck/` (152 850 B), `target/psp/cacheprobe/` (kernel, 3 098 B) |
| Provenance | **Measured** |

## VFPU: 2.92× and bit-exact

The benchmark thread is created with `PSP_THREAD_ATTR_VFPU`; inputs are integers
0–7 as floats; B is transposed before the timed loop. A single dot product is
compared bit-for-bit before the loops, and the full 16-element matmul after
setup; both passed, so the timings below measure the kernels, not a broken
assembly path.

| Run | Scalar µs | VFPU µs | Ratio | Scalar cycles/matmul | VFPU cycles/matmul |
|---|---|---|---|---|---|
| 1 | 370 643 | 126 841 | 2.92 | 1 234.2 | 422.4 |
| 2 | 370 696 | 126 811 | 2.92 | 1 234.4 | 422.3 |
| 3 | 370 644 | 126 810 | 2.92 | 1 234.2 | 422.3 |

- **2.92× on 100 000 matmuls, three runs, spread under 0.02 %.**
- Derived FLOP/s: 30.2 M scalar, 88.3 M VFPU (112 flops per matmul).
- Cycles are **derived** from the documented 333 MHz clock, not measured.
- Transpose is excluded and stated; a library that transposes per call would
  report a lower ratio.

The kernel uses `vdot.q` per output element rather than `vmmul.q`: 16 dots
instead of one matrix instruction. The ratio therefore understates what a
hand-tuned 4×4 block would reach, and overstates nothing.

## Media Engine: the codec subsystem does not start here

```
api_audit=no_sceMe_entry
sceMpegInit=-2147352262
custom_me=not_supported
```

`-2147352262` is **`0x8002013A`, `SCE_KERNEL_ERROR_LIBRARY_NOT_YET_LINKED`**
(`pspkerror.h`). The MPEG library's dependency is not linked in this bare
module, so the codec path did not initialise. That is the answer this
environment gives; it is not evidence that the ME is absent, only that this
entry point is not usable without its dependency.

Custom ME code remains **not supported**: no `sceMe*` entry point exists, and no
boot attempt was made.

## Cache: the probe hung the console

`cacheprobe` is a kernel module that calls `sceKernelDcacheProbe`,
`sceKernelDcacheInvalidateAll` and `sceKernelIcacheProbe`. The first load
produced **no file and no console output**, and afterwards the console no longer
answered `echo` or `reset` — it required a power cycle.

The staged build that would have named the offending call never ran: the console
was already unresponsive before it could be loaded. So the record is: *the probe
module hung the console; which call did it is unknown.*

- **Verdict: `cache_misses=unavailable`.** The method is rejected as unsafe on
  this firmware, not merely unimplemented.
- The footprint view (hot-set bytes against the documented 16 KB) is unchanged
  and remains the only cache evidence.
- `target/psp/cacheprobe/` must not be loaded again without a recovery plan;
  the hardware document now says so.

## Artifacts

`/home/psp/evidence/vfpu-me-cache/2026-12-04/`: `vfpu/run-{1,2,3}/result.txt`,
`me/run-1/me.txt`. The cache run produced `run.prx` on the device and nothing
else; its evidence is the absence of output and the unresponsive console.

## Provenance

**Measured** on lane B for VFPU and the MPEG error code. The cache verdict is a
**negative result** from an unsafe method, recorded with the recovery it forced.
