# 2026-11-28 — USB baseline, PSP-1000

> **Status:** Measured · **Sprint:** 1 · **Phase:** 0
> **Related:** [`transport-audit.md`](../transport-audit.md), [`../sprints/sprint-01-usb-baseline.md`](../sprints/sprint-01-usb-baseline.md), [`2026-11-28-usb-baseline-psp-street.md`](2026-11-28-usb-baseline-psp-street.md)

> **Pre-lane note:** this run predates the device-lane policy. The `host0:` roots in the
> environment table are historical; the current path for this project is lane B
> (`/home/psp/psp-lanes/street`, port 10000, toolchain `pspdev-street`). PSP-1000 runs
> were on lane A, which is now shared with raylib-psp and usable only inside its lock.

## Environment

| Field | Value |
|---|---|
| Device | PSP-1000 |
| Motherboard revision | Not established; label check pending |
| Firmware / CFW | 6.60 `0x06060010`, ARK-4 (reported) |
| Clocks | 222 MHz CPU / 111 MHz bus |
| Storage | `host0:` over USBHostFS |
| Host | Linux 6.x, `usbhostfs_pc` from PSPDEV `bae0ac40` |
| PSPLink revision | v3.2.1 (psplinkusb `bae0ac40`) |
| Bridge | USB PID `054c:01c9`, base port 11000, root `/home/psp/galaga-host/b` |
| Probe | `usbmark.prx`, sha256 `2382c15a4796c2c42524c225bc1bc5ca53f71103c5564167337eb1e3c5227ff2` |
| Repository commit | `ef8acbe` plus the probe in the working tree; the probe hash is the reproducible identity |
| Module memory context | 768 KiB free, 512 KiB largest block (measured with `memprobe`; `psplink meminfo` shows 330 240/297 728 for a different context) |
| Privileges | User-mode module loaded by PSPLink; no kernel PRX |
| Method | `scripts/usb-point.sh`: 4 MiB per point, 5 repeats, 1 s warm-up excluded, verification disabled |
| Provenance | **Measured** |

## Method

Identical to the Street baseline: 4 MiB per point over `host0:`, per-block timing on the device clock, warm-up excluded, block buffer from partition 2, median of five run medians.

One precondition mattered: a game had been left running, holding partition 2 down to 258 KiB and making module load fail with `0x80020190`. `pspsh -e reset` freed it to ~24 MiB and the console then measured normally. Each point was preceded by a readiness check because PSPLink can swallow a command while its shell settles.

## Results

Throughput, median of five runs, 4 MiB per run:

| Block | Read MiB/s | Read spread | Read p50 | Read p95 | Write MiB/s | Write spread | Write p50 | Write p95 |
|---|---|---|---|---|---|---|---|---|
| 1 KiB | 3.62 | 4.5 % | 264 µs | 293 µs | 3.32 | 1.8 % | 259 µs | 281 µs |
| 4 KiB | 10.46 | 1.0 % | 371 µs | 397 µs | 6.39 | 20.4 % | 482 µs | 531 µs |
| 16 KiB | 19.68 | 0.5 % | 781 µs | 851 µs | 6.93 | 1.0 % | 1765 µs | 2127 µs |
| 64 KiB | 22.99 | 5.9 % | 2704 µs | 2951 µs | 8.80 | 1.1 % | 5030 µs | 5405 µs |

Errors, short reads and sequence gaps: **zero at every point**.

### Block sizes beyond 64 KiB

| Block | Read MiB/s | Write MiB/s | State |
|---|---|---|---|
| 128 KiB | 25.56 | — | works |
| 256 KiB | 24.36 | — | works |
| 512 KiB | 25.84 | 10.59 | works |
| 1 MiB | — | — | allocation fails |

Read throughput does not improve past 64 KiB on this console (23.0 at 64 KiB, 24–26 at 128–512 KiB), which is consistent with its lower CPU clock making per-call overhead dominate for longer.

### Comparison with the Street

| Point | Street (333/166 MHz) | PSP-1000 (222/111 MHz) | Difference |
|---|---|---|---|
| Read 64 KiB | 26.97 MiB/s | 22.99 MiB/s | −15 % |
| Read 16 KiB | 23.75 | 19.68 | −17 % |
| Read 1 KiB | 5.19 | 3.62 | −30 % |
| Write 64 KiB | 10.57 | 8.80 | −17 % |

The gap grows as the block shrinks, which is consistent with per-call cost being partly CPU work on the console. The PSP-1000 at 222 MHz is the slower console for every point, so it sets the design floor.

## Interpretation

- The PSP-1000 is a viable compatibility target, not a crippled one: 23 MiB/s read at 64 KiB is far more than telemetry needs.
- Its module memory context allows 512 KiB in one allocation, the same as the Street, and a 640 KiB request fails. The probe is 179 KB, so it loads, but a 512 KiB telemetry ring would leave nothing for the agent. See the Street file's "Allocation ceiling" section for the ladder.
- Points with 20 % spread (write 4 KiB) are marked noisy in the aggregate; they did not change any conclusion and are not used to set a limit.

### What this does not support

- Comparison against the Street's 30.2 MiB/s session. The two consoles were measured in different sessions; the 15 % gap here is between matching sessions, but session drift is ~10 %, so the CPU-clock attribution is inferential, not proven.
- Any claim about 333 MHz on this console. It ran at 222/111 throughout; overclocking is not part of this baseline.

## Raw artifacts

Outside the repository, at `/home/psp/evidence/usbmark/2026-11-28/`:

| Artifact | Path |
|---|---|
| One result per point | `results/p1000-*` |
| Aggregate matrix | `results/matrix.csv` |
| The exact probe binary | `usbmark-2382c15a.prx` |

The `Ctrl+C`-era attempts that failed with `0x80020190` left no result files; their evidence is the module list and the shell log, quoted in [`../transport-audit.md`](../transport-audit.md) §3.

## Provenance

**Measured.** The clock attribution in §Comparison is **Derived** and labelled as inference.
