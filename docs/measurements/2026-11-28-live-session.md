# 2026-11-28 — Live session over host0:

> **Status:** Measured · **Sprint:** 3 · **Phase:** 1
> **Related:** [`2026-11-28-live-channel.md`](2026-11-28-live-channel.md), [`../sprints/sprint-03-live-channel.md`](../sprints/sprint-03-live-channel.md), [`../transport-audit.md`](../transport-audit.md)

> **Pre-lane note:** this run predates the device-lane policy. The `host0:` roots in the
> environment table are historical; the current path for this project is lane B
> (`/home/psp/psp-lanes/street`, port 10000, toolchain `pspdev-street`). PSP-1000 runs
> were on lane A, which is now shared with raylib-psp and usable only inside its lock.

## Environment

| Field | Value |
|---|---|
| Device | PSP Street 1002, 333/166 MHz, ARK-5, 6.60 |
| Agent | `target/psp/telemetry/` v2, sha256 `3be57ad2…` |
| Channel | one file per frame under `host0:/telemetry/out/` (S3-01 decision) |
| Control | `host0:/telemetry/control.txt`, polled at 10 Hz |
| Host | `scripts/live-capture.sh`, port 10000 |
| Repository commit | the commit that adds this file |
| Provenance | **Measured** |

## Method

The host wrote a `CONFIG`-equivalent control file, launched the agent, let it
stream for 10 s, then wrote `command=stop` and timed how long the agent took
to obey. Frames were concatenated in sequence and imported into a trace.

## Results

| Metric | Value |
|---|---|
| Duration | 10.10 s (10 s requested) |
| Ticks | 607 at 60 Hz (600 expected plus scheduling) |
| Frames written | 28 (identity, `ACK`, two `STREAM_INFO`, telemetry batches) |
| Records imported | 620 (618 samples + 2 `STREAM_INFO`) |
| Streams | 2 |
| Drops | 0 |
| Device write time | 34 923 µs over 10 s = **0.35 % of wall** |
| Stop latency | **105 ms** from writing `command=stop` to the agent exiting |
| Import and verify | `capture --frames`, `replay`, `verify` all clean |

A first run at 15 s with the stop written at the same instant as expiry
reported 3 ms of stop latency. That was an artefact: the session ended on its
own duration, not on the command. Separating run time from session timeout
produced the 105 ms figure, which matches the 100 ms poll interval.

## A finding that changes S3-04

The sprint assumed the agent could react to "the reader stalling". On this
channel it cannot, and the reason is structural: the agent writes frames to
`host0:` and returns, so a host that stops reading applies **no backpressure**
to the device. The agent's ring only overflows if its own write path stalls,
not because the host is slow.

So "survive a stalled reader" is not a device-side property on a file channel.
What is bounded is disk, and what can be reported is a slow write path. Real
backpressure requires credits or a blocking send — which is why credit-based
flow control belongs to Sprint 4, not this one.

## Lane A — PSP-1000 under lock

Taken after the lane policy: lane A locked by `studio-1`, port 11000, root
`/home/psp/psp-lanes/p1000`. One `pspsh -e reset` was required first, because a
module from an earlier shared session was resident and the console would not
perform module-side I/O until it was cleared.

| | Normal | Injected 1.2 s per frame |
|---|---|---|
| Ticks at 60 Hz | 608 | 606 |
| Frames | 28 | 17 |
| Samples in the trace | 619 | 502 |
| Dropped, reported | 0 | 115 |
| `DROP_REPORT` records | 0 | 2 |
| Records imported | 621 | 506 |
| Device write time | 60 125 µs = **0.60 %** | 69 098 µs |
| Stop latency | **74 ms** | 10 442 ms |

Reconciliation: 606 counter + ~10 memory = 616 expected; 502 present + 115
reported = 617. The 32 MB profile behaves exactly like the 64 MB one.

### Earlier PSP-1000 run, before the lane policy

The first PSP-1000 numbers (8 s, 487 ticks, 0.60 %, stop 90 ms) were taken
while lane A was shared with another client. They are kept below as history
rather than deleted, because the difference between a shared and a locked run
is the point of the lock.

| Metric | PSP-1000 | Street (10 s) |
|---|---|---|
| Ticks at 60 Hz | 487 | 607 |
| Frames | 24 | 28 |
| Records imported | 498 (496 samples) | 620 |
| Drops | 0 | 0 |
| Device write time | 47 724 µs = **0.60 % of wall** | 0.35 % |
| Stop latency | **90 ms** | 105 ms |

Same harness, port 11000, 8 s:

A later clean rerun gave 0.41 % and 40 ms on this console; both are within
run-to-run noise and are recorded in the rerun section above.

The second console behaves the same; its write share is roughly double, which
is consistent with half the CPU clock.

### A wedged hostfs, and how it was cleared

The first PSP-1000 attempts loaded the module (a UID was assigned) and then
did nothing at all — no file, no output. `ls host0:` and `cp` from the shell
worked normally at the same moment, so the link was healthy while module-side
file operations were not.

`pspsh -e reset` cleared it, and the same binary then ran correctly. Two
things follow:

- **A hung module is indistinguishable from a slow one from the host's side**
  unless something is written early. The agent's identity frames serve that
  purpose; a probe without them leaves no trace at all.
- **Shell-side success does not prove module-side I/O works.** Establish the
  link with a module that writes, not with `ls`.

## Rerun after a contaminated session

These measurements were first taken while another tool was also holding the
same USB bridges. Symptoms were a PSP-1000 module that loaded and then did no
I/O, and a channel run that aborted after one strategy. Both were rerun with
no competing `pspsh`.

| Metric | Street | PSP-1000 |
|---|---|---|
| Duration | 10.08 s | 10.05 s |
| Ticks (60 Hz) | 606 | 604 |
| Frames | 28 | 28 |
| Records imported | 619 (617 samples) | 617 (615 samples) |
| Drops | 0 | 0 |
| Device write time | 44 556 µs = **0.45 %** | 41 351 µs = **0.41 %** |
| Stop latency | **95 ms** | **40 ms** |
| Import / verify | clean | clean |

The USB baseline was spot-checked in the same clean window: Street 64 KiB read
26.90 MiB/s against 26.97 recorded, PSP-1000 22.46 against 22.99 — both within
the recorded spread, so the earlier baseline stands.

**Lesson:** sharing a bridge with another tool does not merely add noise; on
the PSP-1000 it wedged module-side file I/O while the shell stayed healthy.
Check for competing `pspsh` before believing a device measurement.

## Threaded agent: sampling survives a slow medium

The v2 agent was single-threaded, so a slow write blocked the sampler and the
data was thinned with no report. v3 splits the sampler and writer with a
256-slot ring. Verified on the Street, 10 s each:

| | Normal | Injected 1.2 s per frame |
|---|---|---|
| Ticks at 60 Hz | 604 | **605** |
| Samples in the trace | 615 | 503 |
| Dropped samples reported | 0 | **113** |
| `DROP_REPORT` records | 0 | **2** (one per stream) |
| Records imported | 617 | 507 |
| Streams | 2 | 2 |
| Stop latency | 68 ms | 10 436 ms |

Reconciliation: 604 counter samples + ~10 memory samples = 614 expected;
503 present + 113 reported = 616. The gap is reported once per stream and
neither double-counted nor silently lost.

**Stop latency under a slow medium is the backlog drain, not the poll.** With
1.2 s per frame the writer needed 10.4 s to flush its queued batches before
exiting. That is a real property of the design and is why a long session needs
the recorder to keep up, not just the agent to report honestly.

Repeated on the PSP-1000 with the same binary:

| | Normal | Injected 1.2 s per frame |
|---|---|---|
| Ticks at 60 Hz | 606 | 604 |
| Samples in the trace | 617 | 501 |
| Dropped, reported | 0 | 114 |
| `DROP_REPORT` records | 0 | 2 |
| Stop latency | 101 ms | 10 430 ms |

Reconciliation there: 604 counter + ~10 memory = 614 expected; 501 present +
114 reported = 615. Same behaviour, same honesty about the gap, on the
console with half the CPU clock and a quarter of the free memory.

### The module must fit the largest block

On the PSP-1000 the agent first failed to load with `0x80020190` (no memory).
Two causes, both mine: a `PSP_HEAP_SIZE_KB(32)` declaration the agent does not
need, and two leaked copies from earlier failed loads. Partition 1 offers
298 496 bytes in its largest block; the module plus any declared heap must fit
inside that. Removing the declaration and resetting the session fixed it.

Two defects were found by these runs and fixed before the numbers above:

- `sceKernelStartThread` passes a pointer to the copied argument block, not
  the argument, so the writer thread was reading a garbage `Shared*` and never
  wrote telemetry.
- A single drain takes up to 256 ring slots while the batch buffer holds 64,
  so under a slow medium the writer overran its array. The symptom was a trace
  with a third stream and a nonsensical duration — corruption, not data.

## Interpretation

- The live path works: start, configure, stream, stop, all from the host.
- Control latency is the poll interval plus flush, and it is now a known
  number rather than an assumption.
- Device write cost stays far below the link: 0.35 % of wall at 60 Hz.

### What this does not support

- Behaviour with a slow host or a full disk; neither was induced.
- Sessions longer than 10 s over the live channel.
- The PSP-1000.

## Raw artifacts

`/home/psp/evidence/live-channel/2026-11-28/live/`: `frames.bin`,
`live.psptrace`, the shell log, and the agent binary.

## Provenance

**Measured**. The stop-latency correction is stated with both readings rather
than only the good one.
