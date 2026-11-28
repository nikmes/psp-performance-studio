# 2026-11-28 — Ten-minute soak

> **Status:** Measured · **Sprint:** 4 · **Phase:** 1
> **Related:** [`../sprints/sprint-04-rolling-recorder.md`](../sprints/sprint-04-rolling-recorder.md), [`2026-11-28-sessions-and-quarantine.md`](2026-11-28-sessions-and-quarantine.md), [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, root `/home/psp/psp-lanes/street`, `pspdev-street` |
| Agent | `target/psp/telemetry/` v4, sha256 `4b230032…` |
| Capture | `psp-studio-cli capture --watch`, retention `20M`, flush every 500 ms |
| Duration | 10 min at 60 Hz |
| Lock | lane checked free, locked by `studio-1`, released by the harness trap |
| Provenance | **Measured** |

## Result

| Metric | Value |
|---|---|
| Agent ticks | 36 002 |
| Frames written | 1 201 |
| Records imported | 36 606 |
| Samples | 36 603 |
| Drops reported | 0 |
| Quarantined files | 0 |
| Sessions | 1, one marker |
| Recorded duration | 599 992 684 µs (10 min ± 7 ms) |
| Device time in writes | 3 562 613 µs = **0.59 % of wall** |
| Trace size | 1 313 820 bytes (1.25 MiB) |
| Chunks | 908 |
| Peak host RSS | 4 316 KiB |
| Replay content hash (twice) | `c9c825f853548f00` — identical |
| Index rebuild | 908 chunks agree with the stored index |

### Reconciliation

Expected samples = 36 002 counter ticks + 601 memory samples (one per second,
including tick 0) = **36 603**. Present samples = **36 603**, drops 0,
quarantined 0. The count closes exactly; there is no unexplained loss.

Records = 36 603 samples + 2 `STREAM_INFO` + 1 session marker = 36 606.

## Interpretation

- **Phase 1's "no unexplained sample loss" holds for ten minutes** at the
  agreed rate on the platform this project targets.
- **Storage cost is 131 382 bytes/min**, about 128 KiB/min or 184 MiB/day at
  60 Hz with one scalar stream. ADR-0013's 20 GiB default is therefore weeks of
  continuous capture; the in-session retention window is what bounds a soak.
- **Chunks are small: 908 chunks for 1.25 MiB, ~1.4 KiB each.** The writer's
  64 KiB target never binds because the importer flushes every 500 ms for
  mid-run visibility. That is fine for reading, but a compressed trace would
  gain little from 1.4 KiB chunks. Recorded as an open question: separate the
  visibility flush interval from the chunk target, or make both configurable.

### What this does not support

- A compressed trace; zstd is not implemented.
- Sustained rates other than 60 Hz, or more than two streams.
- Lane A; this run is lane B only.
- Host overhead beyond RSS: CPU time of the capture process was not sampled.

## Raw artifacts

`/home/psp/evidence/soak/2026-11-28/`: `soak-b.psptrace` (sha256 in
`manifest.txt`), the agent binary, and the harness logs.

## Provenance

**Measured.** The daily-storage estimate is **Derived** from the measured
bytes/min and is labelled as such.
