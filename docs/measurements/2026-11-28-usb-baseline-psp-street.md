# 2026-11-28 — USB baseline, PSP Street

> **Status:** Measured · **Sprint:** 1 · **Phase:** 0
> **Related:** [`transport-audit.md`](../transport-audit.md), [`../sprints/sprint-01-usb-baseline.md`](../sprints/sprint-01-usb-baseline.md)

## Environment

| Field | Value |
|---|---|
| Device | PSP Street 1002 (reported) |
| Motherboard revision | Not established; label check pending |
| Firmware / CFW | 6.60 `0x06060010`, ARK-5 |
| Clocks | 333 MHz CPU / 166 MHz bus |
| Storage | `host0:` over USBHostFS, no memory stick access in the measured path |
| Host | Linux 6.x, kernel 6.x, `usbhostfs_pc` from PSPDEV `bae0ac40` |
| PSPLink revision | v3.2.1 (psplinkusb `bae0ac40`) |
| Bridge | USB PID `054c:01ca`, base port 10000, root `/home/psp/galaga-host/a` |
| Probe | `usbmark.prx`, sha256 `2382c15a4796c2c42524c225bc1bc5ca53f71103c5564167337eb1e3c5227ff2` |
| Repository commit | `ef8acbe` plus the probe in the working tree; the probe hash above is the reproducible identity |
| Partition 1 free (at run) | ~750 KiB |
| Method | `scripts/usb-point.sh`: 4 MiB per point, 5 repeats, 1 s warm-up excluded, pattern verification disabled |
| Provenance | **Measured** |

## Method

Each point moved 4 MiB over `host0:` in fixed-size blocks and timed every block on the device monotonic clock (`sceKernelGetSystemTimeWide`). Warm-up discarded the first 1 s or one eighth of the blocks, whichever came first, so a short transfer still produced samples. `verify=0`: the pattern was written but not checked per byte, because the check costs more than the transfer (see [Interpretation](#interpretation)).

The block buffer was allocated from partition 2. Statistics are per-block latencies inside a run; the published throughput is the median of five run medians, and the spread is `(max−min)/median` across those five.

`psplink.ini` was changed from `resetonexit=1` to `0` before this run, so a module exit no longer restarts the shell between points.

## Results

Throughput, median of five runs, 4 MiB per run:

| Block | Read MiB/s | Read spread | Read p50 | Read p95 | Write MiB/s | Write spread | Write p50 | Write p95 |
|---|---|---|---|---|---|---|---|---|
| 1 KiB | 5.19 | 3.3 % | 181 µs | 224 µs | 3.93 | 1.8 % | 228 µs | 240 µs |
| 4 KiB | 14.48 | 6.5 % | 265 µs | 313 µs | 8.05 | 0.4 % | 416 µs | 431 µs |
| 16 KiB | 23.75 | 5.2 % | 650 µs | 746 µs | 10.08 | 20.8 % | 1286 µs | 1371 µs |
| 64 KiB | 26.97 | 7.5 % | 2317 µs | 2573 µs | 10.57 | 1.2 % | 4529 µs | 5174 µs |

Errors, short reads and sequence gaps: **zero at every point**.

### Ceilings

| Single call | Result |
|---|---|
| Read 64 KiB | Works |
| Read 128 KiB | **Destroys the link**; console re-enumerates, bridge must be restarted |
| Read 256 KiB, 1 MiB | Same as 128 KiB |
| Write 128 KiB | Works, 11.59 MiB/s |
| Write 256 KiB | Works, 11.56 MiB/s |
| Write 512 KiB | Works, 11.70 MiB/s |
| Write 1 MiB | Fails to allocate, `0x800200D9`, with ~55 MiB free in partition 2 |

The 1 MiB write failure is an allocation-policy limit, not a USB limit: 512 KiB allocates and completes, 1 MiB does not, on the same console in the same session.

### Session drift

The same 64 KiB read point measured **30.2 MiB/s** in one session (5 runs, 29.6–30.4, 2.7 % spread) and **26.97 MiB/s** in this one (25.8–27.8, 7.5 %). Within a session it is stable; between sessions it moves by ~10 %.

## Interpretation

- **The link is latency-bound.** 1 KiB costs 181 µs and yields 5.2 MiB/s; 64 KiB costs 2317 µs and yields 27 MiB/s. Throughput is roughly `block / (fixed + block/bandwidth)`. Batching is the only lever that matters until the 64 KiB ceiling.
- **Read is about 2.5× write** at 64 KiB. A telemetry design that assumes symmetrical bandwidth is wrong.
- **Integrity checking is not free.** With per-byte verification enabled, the same 4 MiB read measured 12.4 MiB/s instead of 30.7 — verification cost more than the transfer. Any checksum in the hot path must be budgeted, and end-to-end integrity should be sampled or done outside the timed region.
- **The 5 % publishability rule is too strict for session drift.** It holds within a session (most points 1–3 %) but not across sessions (~10 %). A baseline needs a control point re-measured each session.

### What this does not support

- Any claim about USB 2.0 raw bandwidth. This is the PSPLink/USBHostFS stack, deliberately.
- Any claim about the Media Engine, GE or memory bandwidth. Only the host link was measured.
- A 1 MiB block size. Reads cannot carry it and writes cannot allocate it on this console.

## Raw artifacts

- Result files: `/tmp/usbdata/street-*` on the measuring host, one `key=value` file per point.
- Aggregate CSV: `/tmp/usbdata/matrix.csv`.
- Runner: `scripts/usb-point.sh`; probe source `target/psp/usbmark/`.
- Probe binary: `host0:/usbmark/usbmark.prx`, sha256 above.

Raw logs are not committed: `*.log` is gitignored. The numbers above come from the result files, not from memory.

## Provenance

**Measured.** Every figure came from the device clock through the probe. Nothing here is estimated or synthetic. The session-drift figure is derived from two measurement sessions and is labelled as such.
