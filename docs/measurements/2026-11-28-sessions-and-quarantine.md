# 2026-11-28 — Sessions and quarantine

> **Status:** Measured · **Sprint:** 4 · **Phase:** 1
> **Related:** [`../sprints/sprint-04-rolling-recorder.md`](../sprints/sprint-04-rolling-recorder.md), [`2026-11-28-live-session.md`](2026-11-28-live-session.md), [`../transport-audit.md`](../transport-audit.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, root `/home/psp/psp-lanes/street`, toolchain `pspdev-street` |
| Lane A | PSP-1000, port 11000, root `/home/psp/psp-lanes/p1000`, toolchain `/home/psp/pspdev` |
| Agent | `target/psp/telemetry/` v4, sha256 `4b230032…` |
| Host | `psp-studio-cli capture --watch`, importer with session state and quarantine |
| Lock | each lane checked free, locked by `studio-1`, worked, released |
| Provenance | **Measured** |

## Method

**Run A — restart inside one capture.** One `capture --watch` was started
before the first agent run and left running across both. Two agent sessions
were then run back to back with different `hello_nonce` values (1001, 1002),
each 5 s at 60 Hz.

**Run B — a bad file during a capture.** An agent was started for 30 s and its
session reset mid-run; the resulting directory was then handed to a fresh
`capture --watch`. The reset did not tear a file, so a torn file was **induced**
by copying a frame and truncating 5 bytes — labelled here because it was not a
natural fault.

## Results

### Two sessions in one capture

| | Lane B (Street) | Lane A (PSP-1000) |
|---|---|---|
| Session directories | `s000003e9`, `s000003ea` | `s000003e9`, `s000003ea` |
| Agent ticks per session | 301 + 301 | 301 + 301 |
| Records imported | 620 | 620 |
| Samples | 614 | 614 |
| Streams | 2 | 2 |
| **Session markers** | **2** | **2** |
| Quarantined | 0 | 0 |
| Filenames reused | none | none |

Both lanes behave identically. Before the fix, the second session's files
would have reused `f-000001…` against names the importer had already consumed,
and been skipped silently.

### A bad file does not end the capture

| | Lane B | Lane A |
|---|---|---|
| Torn file | 1 115 bytes (a 1 120-byte frame minus 5) | 53 bytes (a copied small frame minus 5) |
| Outcome | renamed `.bad`, marker kind 3 | same |
| Capture result | continued: 128 records, 124 samples | identical |
| `quarantined` count | 1 | 1 |

Markers reported per run: 2 (one session start, one quarantined file), which is
the expected composition for a single session plus one bad file.

## Interpretation

- **Sessions are distinguishable by construction.** A directory per nonce means
  two runs cannot collide even if the agent forgets, restarts, or is replaced.
- **One bad file costs one file.** The capture continued and reported 128
  records; before the change, `poll()` failed and the capture ended.
- **The reset did not tear a frame**, which is itself worth knowing: the agent
  writes and closes each frame quickly, so a mid-run reset usually lands between
  writes. The quarantine path was therefore proven with an induced fault, and
  that is stated rather than implied.

### What this does not support

- A natural torn frame from a reset; only an induced one.
- More than two sessions in one capture.
- Behaviour when the watched directory is deleted mid-capture.

## Raw artifacts

`/home/psp/evidence/sessions/2026-11-28/`: the four traces, the evidence CSVs of
directory contents, and the agent binary.

## Provenance

**Measured** on both lanes under lock. The torn-file induction is **synthetic**
and labelled as such.
