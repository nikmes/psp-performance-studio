# 2026-11-29 — Thirty-minute capture

> **Status:** Measured · **Sprint:** 5 · **Phase:** 1
> **Related:** [`2026-11-28-soak-ten-minutes.md`](2026-11-28-soak-ten-minutes.md), [`../sprints/sprint-05-replay-and-gate.md`](../sprints/sprint-05-replay-and-gate.md), [Phase 1 gate criteria](../phases.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, root `/home/psp/psp-lanes/street`, `pspdev-street` |
| Agent | `target/psp/telemetry/` v4, sha256 `4b230032…` |
| Capture | `psp-studio-cli capture --watch`, retention `50M`, flush 500 ms |
| Duration | 30 min at 60 Hz, requested 1 800 s |
| Lock | checked free, locked by `studio-1`, released by the harness trap |
| Provenance | **Measured** |

## Result

| Metric | Value |
|---|---|
| Agent ticks | 108 005 |
| Frames written | 3 589 |
| Records imported | 109 809 |
| Samples | 109 806 |
| Drops / quarantined | 0 / 0 |
| Recorded duration | 1 799 994 687 µs (1 800 s − 5.3 ms) |
| Device time in writes | 8 146 585 µs = **0.45 % of wall** |
| Trace | 3 930 706 bytes (3.75 MiB), 2 592 chunks |
| Peak host RSS | 4 740 KiB |
| Replay hash (twice) | `fde5f132141b7416` — identical |
| Index rebuild | 2 592 chunks agree with the stored index |

### Reconciliation

`scripts/reconcile.py --ticks 108005 --rate 60`:

```
memory samples   1801
expected samples 109806
present samples  109806
unexplained      0
result: reconciled
```

The gate's "30-minute capture with zero unexplained loss" is therefore met, by
arithmetic rather than by inspection.

### A damaged chunk summarises around the gap

One payload byte was flipped in the trace's first chunk:

| | Healthy | One damaged chunk |
|---|---|---|
| Records | 109 809 | 109 803 |
| `damaged_chunks` | 0 | **1** |
| Summary produced | yes | **yes** |

Previously a single damaged chunk ended the replay with "bad chunk checksum".
Now it is reported as a gap and the rest of the recording is summarised, which
is what a long capture needs after a disk fault.

## Interpretation

- Thirty minutes do not change the picture from ten: same rate, same drop
  behaviour, same reconciliation. Clock wrap and retention did not appear.
- Storage is consistent across runs: 131 023 bytes/min here against
  131 382 bytes/min for ten minutes — 129 KiB/min, about 181 MiB/day.
- Chunks remain ~1.5 KiB because of the 500 ms visibility flush; the 64 KiB
  target still never binds. Unchanged from the ten-minute finding.

### What this does not support

- Lane A, or any rate other than 60 Hz.
- A compressed trace.
- Host CPU cost; only RSS was sampled.
- Recovery of data inside the damaged chunk; it was skipped, not reconstructed.

## Raw artifacts

`/home/psp/evidence/soak/2026-11-29/`: `soak30-b.psptrace` (sha256 in
`manifest.txt`), the damaged copy used above, and the harness logs.

## Provenance

**Measured.** The daily-storage estimate is **Derived** from bytes/min.
