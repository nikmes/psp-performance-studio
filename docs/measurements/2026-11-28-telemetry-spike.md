# 2026-11-28 — Telemetry spike

> **Status:** Measured · **Sprint:** 2 · **Phase:** 0
> **Related:** [`../specs/protocol.md`](../specs/protocol.md), [`../sprints/sprint-02-protocol-trace-v0.md`](../sprints/sprint-02-protocol-trace-v0.md), [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md), [`2026-11-28-usb-baseline-psp-street.md`](2026-11-28-usb-baseline-psp-street.md)

> **Pre-lane note:** this run predates the device-lane policy. The `host0:` roots in the
> environment table are historical; the current path for this project is lane B
> (`/home/psp/psp-lanes/street`, port 10000, toolchain `pspdev-street`). PSP-1000 runs
> were on lane A, which is now shared with raylib-psp and usable only inside its lock.

## Environment

| Field | Value |
|---|---|
| Device | PSP Street 1002, 333/166 MHz, ARK-5, firmware 6.60 `0x06060010` |
| PSPLink | v3.2.1, port 10000, `resetonexit=0` |
| Agent | `target/psp/telemetry/`, user-mode PRX, sha256 `6c77d324…` |
| Memory context | 768 KiB free, 512 KiB largest block (measured, see the USB baseline) |
| Ring | static 64 slots × 32 bytes = 2 KiB, no heap allocation |
| Host | Linux 6.8, `psp-studio-cli capture --frames` |
| Repository commit | the commit that adds this file |
| Provenance | **Measured** |

## Method

The agent emits real PSP1 frames to `host0:/telemetry/frames.bin`: a
`STREAM_INFO` frame per stream, `TELEMETRY` frames carrying 60 samples each
(one frame per second per stream), and `DROP_REPORT` frames when the ring
overflows. The host decodes the frame file and writes a PSPTRACE, which
`replay` and `verify` then read.

Two streams:

| Stream | Metric | Provenance | Payload |
|---|---|---|---|
| 1 | `spike.counter` | Synthetic | u32 tick counter |
| 2 | `mem.main_free` | Measured | u32 free bytes, sampled at 1 Hz |

Run A is steady state. Run B stalls the flusher deliberately, so the ring
overflows and the drop path is exercised.

## Results

### Run A — steady state, 30 s at 60 Hz

| Metric | Value |
|---|---|
| Ticks | 1 801 |
| Samples emitted | 1 801 counter + 31 memory |
| Telemetry frames | 62 |
| Records imported | 1 834 (1 832 samples + 2 stream_info) |
| Recorded duration | 29 998 821 µs (30 s ± 4 µs) |
| Drops | 0 |
| Time spent in `sceIoWrite` | 67 739 µs |
| Write share of wall time | **0.23 %** |
| Average write per frame | 1 129 µs |

Schedule adherence is within 0.01 % over 30 s: 1 801 ticks in 30 s at 60 Hz is
exactly the planned count, so the sampler never fell behind.

### Run B — induced drop, 20 s at 60 Hz

| Metric | Value |
|---|---|
| Ticks | 1 201 |
| Samples dropped by the ring | 176 |
| Telemetry frames | 34 |
| Records imported | 1 049 (1 046 samples + 2 stream_info + 1 drop) |
| `DROP_REPORT` records | 1 |
| Arithmetic check | 1 222 expected − 176 dropped = 1 046 samples present |
| Recorded duration | 19 999 226 µs |

The drop path is consistent end to end: the agent's own count, the frames
written, the host's import and the trace agree on 176 missing samples, and the
gap is represented once rather than double-counted from `seq`.

## Interpretation

- **The wire format works on hardware.** Frames encoded on the console decode
  on the host with both checksums intact across 64 frames and ~23 KB.
- **Device-side I/O overhead is 0.23 % of wall time** at 60 Hz with 1 s
  batches. The cost is per frame, not per sample, which is the argument for
  batching that the USB baseline predicted.
- **The drop path is proven, not asserted.** A ring overflow produces one
  report with the first missing sequence and a count that reconciles exactly.
- **The spike did not exercise the allocation ceiling.** The ring is a static
  array inside the module, so the 512 KiB block limit did not bind. A
  heap-backed ring large enough to matter would face that limit, and ADR-0013
  now carries the amendment saying so.

### What this does not support

- Any claim about application overhead: the agent ran alongside PSPLink, not
  inside a game, and CPU accounting was not available in user mode. Only
  write time was measured.
- Compression, bulk transfer, or multi-device sessions.
- Behaviour at rates above 60 Hz or batch intervals other than 1 s.

## Raw artifacts

`/home/psp/evidence/telemetry-spike/2026-11-28/`:

| Artifact | File |
|---|---|
| Frames from run A | `frames-steady30.bin` (sha256 `2a17958d…`) |
| Traces | `steady30.psptrace`, `drop.psptrace` |
| Shell logs | `tel-steady2.log`, `tel-drop.log` |
| Agent binary | `telemetry-6c77d324.prx` |

## Provenance

**Measured** on the console and host. The drop arithmetic is **Derived** from
the recorded counts and is stated as such.
