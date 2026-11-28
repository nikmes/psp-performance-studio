# 2026-11-28 — Recorder host throughput

> **Status:** Measured · **Sprint:** 2 · **Phase:** 0
> **Related:** [`../specs/trace-format.md`](../specs/trace-format.md), [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md), [`../sprints/sprint-02-protocol-trace-v0.md`](../sprints/sprint-02-protocol-trace-v0.md)

## Environment

| Field | Value |
|---|---|
| Host | Linux 6.8, x86_64, `host-debug` preset (no optimisation) |
| Tool | `psp-studio-cli capture --simulator`, `core/trace` writer, CRC-32C per chunk |
| Input | 60 s at 1 kHz = 60 001 records, 24 bytes payload each |
| Repository commit | the commit that adds this file |
| Provenance | **Measured** (host side only) |

## Method

One capture of the deterministic simulator at 1 kHz for 60 s, timed with `/usr/bin/time`. The writer computed a CRC-32C over every chunk, wrote the index and footer, and renamed the partial file. The result was reopened and summarised to confirm the records were readable.

## Results

| Metric | Value |
|---|---|
| Records written | 60 001 |
| Wall time | 0.26 s |
| Rate | ~231 000 records/s |
| File size | 2 280 835 bytes (2.2 MiB) |
| Bytes per record | 38 (30-byte header + 24-byte payload, plus chunk overhead) |
| Peak RSS | 9 428 KiB |
| Chunks | 9 (256 KiB target) |
| Replay | reopened, 60 001 records, duration 59 998 000 µs |

## Interpretation

- The host recorder is three orders of magnitude above the device's measured capacity (27 MiB/s at 64 KiB frames, and a 60 Hz telemetry load of a few KiB/s). Recording will not be the bottleneck in Phase 0 or 1.
- 9 428 KiB peak RSS at 2.2 MiB of output is dominated by the test binary and the simulator's record vector, not the writer; the writer holds one chunk (256 KiB) plus the index.

### What this does not support

- Any claim about device-side overhead. ADR-0013 budgets are per-second CPU cost on the PSP; this measures the PC only.
- Compressed output. `codec = none` was used; zstd is not implemented.
- Large traces. 2.2 MiB is far from the 20 GiB retention default; index memory grows linearly and was not stressed.

## Raw artifacts

- Trace: `/tmp/tracetest/big.psptrace` at measurement time; regenerable exactly with `psp-studio-cli capture --simulator --duration 60s --rate 1000 --seed 5`.
- The simulator is deterministic, so the file is reproducible from the seed rather than preserved.

## Provenance

**Measured** on the host. The replay figures are **Derived** from the written file.
