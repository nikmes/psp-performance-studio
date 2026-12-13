# Sprint 3 — Handover

> **Status:** Historical · **Last updated:** 2026-11-28
> **For:** the next agent picking this up cold
> **Sprint:** [3 — Live channel and handshake](sprint-03-live-channel.md) · **Phase:** 1
>
> The environment notes and traps below still apply. For the current state and what is next, use
> [`docs/status.md`](../status.md); this file's "what is left" reflects Sprint 3.

Read this file end to end before touching anything. It contains the rules, the
environment, the traps that cost us time, and exactly what is left.

## 1. What this project is

PSP Performance Studio measures a PlayStation Portable from a PC: a small agent
on the console streams measurements over USB, the PC records them into a trace
and replays them. Windows-first UI eventually; today everything is a CLI plus
device probes.

Phase 0 is closed with a passed gate. Phase 1 (transport and telemetry) is in
progress, four of seven Sprint 3 tasks done.

## 2. Rules that are not negotiable

1. **Ask the user before any PSPLink use** — `pspsh` in any form, starting or
   restarting `usbhostfs_pc`, launching a module, writing to `ms0:`. State the
   console, the port, and the exact command before asking. Working agreement 14
   in `AGENTS.md`.
2. **Never present a number you did not measure.** Every figure goes in
   `docs/measurements/` with its environment, method, provenance and raw
   artifacts. If something is estimated or synthetic, it says so in the same
   sentence.
3. **Correct the record when you were wrong.** Two claims in this repo were
   retracted in writing (see §8). That is the expected behaviour, not an
   embarrassment.
4. **Do not re-enable hosted CI.** It is disabled until the user resolves
   GitHub billing. `scripts/ci-local.sh` is the gate; run it before every push.
5. **Do not reflash, reconfigure or overclock either console.** The consoles
   carry the user's work.
6. **Either lane may be used, but only inside a held lock.** Lane B is the
   default; lane A is shared with raylib-psp. See §4: check → lock → work →
   unlock, and a lock held by someone else means stop.

## 3. Where the work stands

| Task | State | Evidence |
|---|---|---|
| S3-01 Live channel chosen by measurement | **Done** | [`../measurements/2026-11-28-live-channel.md`](../measurements/2026-11-28-live-channel.md) |
| S3-02 Session handshake and capability bits | **Done** | Protocol §14; `core/src/protocol/handshake.cpp` |
| S3-03 Live telemetry through the channel | **Done** | [`../measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md) |
| S3-04 Bound pending work, report gaps | **Done** | Same file, "Threaded agent" |
| S3-05 Recorder writes while capturing | **Done** | `capture --watch`; partial survives `kill -9` |
| S3-06 Live baseline, both lanes | **Done** | Same measurement file |
| S3-07 Groom Sprint 4 | **Done** | [`sprint-04`](sprint-04-rolling-recorder.md) |

Tests: 63 cases, 1 006 assertions. Remote: private, `nikmes/psp-performance-studio`.

## 4. Environment

| Item | Value |
|---|---|
| Repository | `/home/psp/psp-performance-studio` |
| PSPDEV | `/home/psp/pspdev` (also `/home/psp/toolchains/pspdev`), `psp-gcc 15.2.0` |
| VitaSDK | `/home/psp/toolchains/vitasdk`, `arm-vita-eabi-gcc 15.2.0` |
| Shell setup | `source scripts/env-psp.sh` **or** `scripts/env-vita.sh` — never both |
| Lane B (ours) | PSP Street `054c:01ca`, port **10000**, root `/home/psp/psp-lanes/street`, toolchain `/home/psp/toolchains/pspdev-street`, ARK-5, 333/166 MHz |
| Lane A (shared) | PSP-1000 `054c:01c9`, port 11000, root `/home/psp/psp-lanes/p1000`, `/home/psp/pspdev`. Usable only while its lock is free and held by you |
| Lane tool | `/home/psp/raylib-psp/tools/psp-lane.sh` — `status`, `lock --purpose`, `unlock`, `up`, `down`, `run`, `env` |
| Bridges | one `usbhostfs_pc` per product ID, started by the lane tool, which passes the root as an argument. Never start one from a working directory |
| Evidence | `/home/psp/evidence/{usbmark,telemetry-spike,live-channel}/2026-11-28/` |
| Docs site | `scripts/serve-docs.sh`, answers on `0.0.0.0:9001` |

Both consoles have `resetonexit=0`, so a module exit does not restart the
shell. The Street's original `psplink.ini` is preserved in the lane root at
`/home/psp/psp-lanes/street/usbmark/psplink-street.orig.ini`.

`scripts/env-lane-b.sh` sets `PSPDEV`, `PSP_STUDIO_PORT` and
`PSP_STUDIO_ROOT` for this lane, so scripts can be called as
`--port "$PSP_STUDIO_PORT" --root "$PSP_STUDIO_ROOT"`.

## 5. Commands you will need

```bash
cd /home/psp/psp-performance-studio
source scripts/env-lane-b.sh               # lane B toolchain, port, root
./scripts/ci-local.sh                      # the gate: build, tests, strict docs, toolchain check
cmake --preset host-debug && cmake --build --preset host-debug
./build/host-debug/tests/pspstudio_tests   # 63 cases
./build/host-debug/tools/cli/psp-studio-cli capture --simulator --output /tmp/sim.psptrace --duration 10s
./build/host-debug/tools/cli/psp-studio-cli replay /tmp/sim.psptrace --summary
./build/host-debug/tools/trace-analyzer/trace-analyzer verify /tmp/sim.psptrace
```

Device tools build with their own Makefile, one SDK per shell:

```bash
cd target/psp/telemetry && make        # also usbmark/, memprobe/, channelprobe/
```

Host harnesses (all take `--port` and `--root`):

| Script | Purpose |
|---|---|
| `scripts/usb-point.sh` | one `usbmark` point: link throughput and latency |
| `scripts/channel-probe.sh` | compares the three `host0:` delivery strategies |
| `scripts/live-capture.sh` | runs the agent, watches frames arrive, stops it, measures stop latency |

## 6. Before every device session

```bash
export PSP_LANE_OWNER=studio-1
/home/psp/raylib-psp/tools/psp-lane.sh --lane b status   # free | LOCKED by <owner>
/home/psp/raylib-psp/tools/psp-lane.sh --lane b lock --purpose "<task>"
ps -eo pid,args | grep -E "pspsh|usbhostfs_pc" | grep -v grep
```

If the lane reports another owner, stop and report it — do not kill the holder,
do not switch ports. Unlock on every exit path, including failure.

**A second tool holding the same bridge wedges module-side file I/O** while
`ls host0:` from the shell keeps working. If a module loads (a UID appears) and
then does nothing, that is the signature. Recover with
`pspsh -p "$PSP_STUDIO_PORT" -e reset`, then retry — do not retry blindly.

Once stuck modules accumulate, the PSP-1000 cannot load anything else:
`0x80020190` on every launch. Reset clears them.

## 7. Code map

| Path | What lives there |
|---|---|
| `core/include/pspstudio/protocol/frame.hpp` | 36-byte envelope, class limits, resync |
| `core/include/pspstudio/protocol/payload.hpp` | `STREAM_INFO`, `TELEMETRY` (14-byte sample header, fixed or variable), `DROP_REPORT` |
| `core/include/pspstudio/protocol/handshake.hpp` | `HELLO`, `HELLO_ACK`, `CAPS`, `CONFIG`, `ACK`, `ERROR`, capability bits |
| `core/include/pspstudio/trace/trace.hpp` | writer/reader, chunk index, `summarize()` |
| `core/include/pspstudio/sim/simulator.hpp` | deterministic synthetic capture |
| `tools/cli/main.cpp` | `capture --simulator`, `capture --frames`, `replay` |
| `tools/usbmark/` | link harness: options, result parsing, POSIX runner, SHA-256 |
| `target/psp/telemetry/main.c` | agent v3: sampler thread, writer thread, ring, drop reports |
| `target/psp/{usbmark,memprobe,channelprobe}/` | probes |
| `docs/specs/protocol.md`, `trace-format.md` | **Frozen v0/1.1**; source of truth for bytes |
| `docs/transport-audit.md` | how the consoles are reached, and every quirk |

The wire format the agent writes must match `payload.hpp` and `frame.hpp` byte
for byte; when they disagree, the host decoder is right and the agent is wrong.

## 8. Traps that already cost a session

| Trap | Symptom | Rule |
|---|---|---|
| Claiming a hardware ceiling from a recovering console | "128 KiB reads are fatal" — they are not | Measure on a clean console, twice |
| `host0:` file size lands on close | host cannot read a growing file | One file per frame (S3-01 decision) |
| No backpressure from the host to the device | a "stalled reader" is invisible to the agent | Bounded ring + `DROP_REPORT`; credits are Sprint 4 |
| `sceKernelStartThread` passes a pointer to the copied arg block | thread reads a garbage pointer, writes nothing | Use a global, or dereference correctly |
| Draining a 256-slot ring into a 64-entry batch buffer | corrupted trace, phantom stream, absurd duration | Flush before overrun |
| `PSP_HEAP_SIZE_KB(n)` | module no longer fits the 298 KiB block | Never declare a heap the agent does not use |
| Mixed clock domains | trace claiming 3.4 hours for a 10 s run | Absolute monotonic device time everywhere |
| `short_ios` counting EOF | 97 "short reads" in a file-bounded run | Count only partial transfers |
| Single-threaded sampler | slow write thins data silently, `dropped=0` | Sampler and writer must be separate threads |
| One run as evidence | 64 KiB read measured 26.1 and 30.7 MiB/s | Median of ≥3, spread ≤5 % to publish |
| Agent restarts its frame counter at 1 | a restarted session's files reuse consumed names and are silently skipped | Session-scoped directory per nonce (Sprint 4) |
| A dead bridge looks like a slow agent | a ten-minute soak waited the whole duration for an agent that never launched | Preflight the console and fail in seconds; `--lane <x> up` if it is down |

## 9. Next: Sprint 4

S3-05 is done: `core/trace/live_import.{hpp,cpp}` watches a directory, appends
each complete frame as records, deletes it after commit, and flushes every
500 ms so a `.partial` is readable mid-run. `capture --watch <dir> --output
<trace> [--duration 30s]` drives it. Verified: 6 records readable mid-run, and
12 records recoverable after `kill -9`. Tests: `tests/live_import_test.cpp`.

Sprint 4 is written: [`sprint-04-rolling-recorder.md`](sprint-04-rolling-recorder.md).
It carries the four decisions that shape it — flow control, crash-flush scope,
session identity, retention window — and seven tasks. Its first task is an ADR:

- **Credits and priority classes** — the protocol reserves them; decide whether
  the measured 60 Hz load needs them at all, and if so, what the grant unit is.
- **Crash flush** — the device safety buffer and what survives a reset; the
  agent's ring is the candidate.
- **Rolling host buffer** and threshold triggers, against ADR-0013's retention
  defaults.
- **Reconnection** — what a session does when the link drops, and what the
  trace records about the boundary.
- A measurement plan for each, and the lane locks they will need.

Also fix on the way: `capture --watch` has no signal handler, so a SIGINT
leaves the trace partial (correct) but prints nothing about it. Consider a
note on exit.

## 10. Documentation rules

- A sprint task is Done only when its acceptance is met and the evidence is
  written down; update the task row and the DoD checkbox together.
- New measurement → `docs/measurements/YYYY-MM-DD-<subject>.md` with the
  environment table, method, results, interpretation, raw artifacts and
  provenance. Raw logs stay outside the repo (`*.log` is gitignored).
- Specs: additive changes are a minor version and edit the freeze record;
  anything that changes a frozen field's meaning needs an ADR.
- Add new pages to `mkdocs.yml` and `docs/memory-map.md` in the same commit,
  then run `mkdocs build --strict`.
- Keep `docs/status.md` current; it is the one-screen answer to "where are we".

## 11. Known limitations to carry forward

- Device CPU overhead is unmeasured; user mode exposes no accounting, only the
  0.23–0.45 % write share.
- Credits, priority classes, reconnection and crash flush are Sprint 4.
- zstd is not implemented; readers refuse a chunk claiming it.
- Stop latency under a slow medium is the backlog drain (10.4 s measured), not
  the control poll.
- The PSP-1000 needs a reset after failed module loads before it will load
  anything again. It is lane A, so only touch it under the lock.

## 12. Links

- [Sprint 3 plan](sprint-03-live-channel.md)
- [Status](../status.md)
- [Protocol](../specs/protocol.md) · [Trace format](../specs/trace-format.md)
- [Transport audit](../transport-audit.md)
- [Measurements](../measurements/README.md)
- [Memory map](../memory-map.md)
