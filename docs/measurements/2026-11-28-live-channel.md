# 2026-11-28 — Live channel through `host0:`

> **Status:** Measured · **Sprint:** 3 · **Phase:** 1
> **Related:** [`../transport-audit.md`](../transport-audit.md), [`../sprints/sprint-03-live-channel.md`](../sprints/sprint-03-live-channel.md), [`2026-11-28-usb-baseline-psp-street.md`](2026-11-28-usb-baseline-psp-street.md)

> **Pre-lane note:** this run predates the device-lane policy. The `host0:` roots in the
> environment table are historical; the current path for this project is lane B
> (`/home/psp/psp-lanes/street`, port 10000, toolchain `pspdev-street`). PSP-1000 runs
> were on lane A, which is now shared with raylib-psp and usable only inside its lock.

## Environment

| Field | Value |
|---|---|
| Device | PSP Street 1002, 333/166 MHz, ARK-5, firmware 6.60 `0x06060010` |
| PSPLink | v3.2.1, port 10000, `resetonexit=0` |
| Probe | `target/psp/channelprobe/`, sha256 `56fd458a…` |
| Host | Linux 6.8, `scripts/channel-probe.sh`, polling every 2 ms |
| Workload | 32 frames × 64 KiB, 10 ms pacing, per strategy |
| Repository commit | the commit that adds this file |
| Provenance | **Measured** |

## Question

A `host0:` file's size is only recorded on close, so the host cannot read a
growing recording in place. Three mechanisms were measured rather than
argued:

| Strategy | Mechanism |
|---|---|
| **a** | One file, closed and reopened per frame (append) |
| **b** | One file per frame (create, write, close) |
| **c** | A ring of eight fixed slot files, overwritten in turn |

## Results

| Strategy | First readable | Opens | Open+close total | Write total | Per open | Write rate |
|---|---|---|---|---|---|---|
| a | 7 ms | 32 | 24 129 µs | 147 307 µs | 754 µs | 13.6 MiB/s |
| b | 7 ms | 32 | 25 820 µs | 148 337 µs | 807 µs | 13.5 MiB/s |
| c | 7 ms | 32 | 27 887 µs | 148 138 µs | 872 µs | 13.5 MiB/s |

No failures in any strategy. First-readable latency is identical because the
first frame is written within ~5 ms of the start marker and the host polls
every 2 ms; the measurement cannot resolve below that.

## Interpretation

- **Open and close cost ~0.8 ms on hostfs**, not the ~17 ms a memory stick
  open costs. That makes per-frame files affordable: 32 opens cost 26 ms
  against 148 ms of writing.
- **Write dominates.** 2 MiB in 148 ms is 13.5 MiB/s, consistent with the
  64 KiB write baseline once per-frame overhead is included.
- **Strategy c costs the most** (27.9 ms of opens) and adds a reuse race the
  host must avoid: opening a slot mid-write yields a torn frame. It buys
  nothing over b.
- **Strategy a is cheapest by 7 %** but makes the file a sequence of appends:
  a crash mid-append leaves a partial trailing frame, and the host must
  validate every frame anyway to find the boundary.

**Adopted: strategy b — one file per frame.** The 7 % open cost is the price
of atomic frames: a file that exists is a complete frame, so the host never
has to reconstruct a boundary or guard against a slot being rewritten while
it reads. The host consumes and deletes each file, which bounds the directory
for a long session.

### PSP-1000, lane A under lock

Rerun post-policy with lane A locked, root `/home/psp/psp-lanes/p1000`, after a
`pspsh -e reset` to clear a module left by an earlier shared session:

| Strategy | First readable | Opens 32 frames | Write 2 MiB |
|---|---|---|---|
| a | 6 ms | 33.4 ms | 169.5 ms |
| b | 6 ms | 32.1 ms | 167.9 ms |
| c | 5 ms | 29.9 ms | 166.3 ms |

On this console the ordering is not the same as the Street's: c is cheapest
here and was the most expensive there, so the per-open cost differences are
inside run-to-run noise. The decision is therefore unchanged and rests where it
always did — b's atomic frames, not its ranking on opens. First-readable is at
the polling floor on both consoles.

### What this does not support

- Any claim below 2 ms of latency: the polling interval is the floor.
- Behaviour over a session longer than 32 frames; directory growth with
  consumption was reasoned, not measured.
- Sub-2 ms latency; the host polls every 2 ms.
- Whether the open cost changes after thousands of files; the directory was
  consumed, not measured over a long session.

## Raw artifacts

`/home/psp/evidence/live-channel/2026-11-28/`:

| Artifact | File |
|---|---|
| CSV from the run | `channel.csv` |
| Probe binary | `channelprobe-56fd458a.prx` |
| Shell log | `channel.log` |

## Provenance

**Measured** on the console and host. The adoption argument is **Derived**
from the four measured columns and is stated as such.
