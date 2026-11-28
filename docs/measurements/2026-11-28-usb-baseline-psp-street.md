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
| Privileges | User-mode module loaded by PSPLink; `THREAD_ATTR_USER`, no kernel PRX, no kernel imports. Only `PSPLINK` and `USBHostFS` were loaded |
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

### Block sizes beyond 64 KiB

Measured after the matrix, with a corrected probe and a clean console:

| Block | Read MiB/s | Write MiB/s | State |
|---|---|---|---|
| 128 KiB | 30.55 | 11.59 | works |
| 256 KiB | 25.72 | 11.56 | works |
| 512 KiB | 31.39 | 11.70 | works |
| 1 MiB | — | — | allocation fails, `SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED` |

**Correction to an earlier finding.** This file first recorded 128 KiB and larger reads as fatal to the link. That was wrong: the failures were observed while the console was recovering from a failed 1 MiB attempt and from `resetonexit=1` shell restarts. Re-run on a clean console, 128–512 KiB reads work repeatably. The 1 MiB result is an allocation limit: the probe's buffer comes from the calling partition, which has ~700 KiB free, so 1 MiB never reaches the transport.

A 512 KiB read at 31.4 MiB/s is the fastest point observed; block size past 128 KiB buys little because the transfer is already latency-amortised.

### Control plane under load

A 15 s duration-bound 64 KiB read was left running while `pspsh -p 10000 -e "echo ping"` was issued from the host. The number is the host process round trip, which is ~5 ms even when the console is idle, so the delta is the signal, not the absolute value.

| Condition | Samples | Result |
|---|---|---|
| Idle | 5 | 5, 5, 5, 5, 5 ms |
| Bulk read saturating the link | 6 | 14, 13, 7, 9, 6, 7 ms |

The load itself held 25.92 MiB/s for 14 measured seconds (6330 blocks, 380 MB moved), p50 2381 µs, p99 2859 µs, zero errors. Two concurrent `pspsh` sessions against one bridge **do** work: a control command issued while another shell was streaming did not disturb the stream, and the stream did not block the control command for longer than ~14 ms.

This is control-plane responsiveness, not link round-trip time: it includes process startup, USB enumeration of a second shell and the bridge's own scheduling.

The control run used a later probe build (`d2d6906a`), which adds an EOF wrap for duration-bound reads and a warm-up fallback. Neither changes the timed matrix points, which all used a byte total and a warm-up shorter than the run. That binary was an uncommitted intermediate and is not preserved; only its hash is recorded. Re-running the control measurement with a committed build is a follow-up, not a gap in the matrix.

### Session drift

The same 64 KiB read point measured **30.2 MiB/s** in one session (5 runs, 29.6–30.4, 2.7 % spread) and **26.97 MiB/s** in this one (25.8–27.8, 7.5 %). Within a session it is stable; between sessions it moves by ~10 %.

## Interpretation

- **The link is latency-bound.** 1 KiB costs 181 µs and yields 5.2 MiB/s; 64 KiB costs 2317 µs and yields 27 MiB/s; 512 KiB yields 31.4 MiB/s. Throughput is roughly `block / (fixed + block/bandwidth)`, and the curve flattens after 128 KiB, so batching past that buys little.
- **Read is about 2.5× write** at 64 KiB. A telemetry design that assumes symmetrical bandwidth is wrong.
- **Integrity checking is not free.** With per-byte verification enabled, the same 4 MiB read measured 12.4 MiB/s instead of 30.7 — verification cost more than the transfer. Any checksum in the hot path must be budgeted, and end-to-end integrity should be sampled or done outside the timed region.
- **The 5 % publishability rule is too strict for session drift.** It holds within a session (most points 1–3 %) but not across sessions (~10 %). A baseline needs a control point re-measured each session.

### What this does not support

- Any claim about USB 2.0 raw bandwidth. This is the PSPLink/USBHostFS stack, deliberately.
- Any claim about the Media Engine, GE or memory bandwidth. Only the host link was measured.
- A 1 MiB block size. Reads cannot carry it and writes cannot allocate it on this console.

## Raw artifacts

Everything lives outside the repository, at `/home/psp/evidence/usbmark/2026-11-28/`:

| Artifact | Path |
|---|---|
| One `key=value` result per point (138 files) | `results/` |
| Aggregate matrix, 80 points | `results/matrix.csv` |
| Shell and control-run logs | `usb-point-pspsh.log`, `ctrl-pspsh.log` |
| The exact probe binary measured | `usbmark-2382c15a.prx` |
| Hashes and counts | `manifest.txt` |

Raw logs are not committed: `*.log` is gitignored. The numbers above come from the result files, not from memory.

### Reproducibility of the probe

The measured binary rebuilds bit for bit from the repository: commit `9e185d4` produces sha256 `2382c15a…`, and commit `752a9ee` produces `90e8ada6…`. The binary used for the matrix is both preserved and reproducible.

## Provenance

**Measured.** Every figure came from the device clock through the probe. Nothing here is estimated or synthetic. The session-drift figure is derived from two measurement sessions and is labelled as such.
