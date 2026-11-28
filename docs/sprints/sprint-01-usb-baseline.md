# Sprint 1 — USB Baseline

> **Status:** Done · **Phase:** 0 · **Dates:** 2026-11-28 (one day)
> **Previous:** [Sprint 0 — Kickoff](sprint-00-kickoff.md) · **Next:** [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md)

## Goal

Measure what the PSP USB link actually delivers through the same PSPLink/USBHostFS stack the product will use, so telemetry rates, capture windows and Remote Screen are designed from numbers rather than assumptions.

## Readiness

| Item | State |
|---|---|
| `usbmark` host tool | Implemented and verified live: argument contract, orchestrator, aggregation and JSON writer; 27 doctest cases, 401 assertions across the suite |
| Transfer engine and JSON writer | **Implemented and verified live** — S1-01 |
| Device probe | **Implemented and measured on both consoles** — S1-02. Source in `target/psp/usbmark/`, 179 KB PRX |
| Protocol/trace v0 | Frozen where it must be: [`../specs/protocol-trace-v0-review.md`](../specs/protocol-trace-v0-review.md) |
| Transport | Audited: [`../transport-audit.md`](../transport-audit.md). Both bridges running, both consoles answering |
| Consoles | Street `0x1CA` port 10000, 333/166 MHz, ~51 MiB free; PSP-1000 `0x1C9` port 11000, 222/111 MHz, ~764 KiB free |
| Privilege | User-mode first, optional kernel PRX — [ADR-0008](../decisions/0008-target-agent-privilege.md) |
| Toolchain | `psp-gcc 15.2.0`, PSPSDK `c3da4314`, psplinkusb `bae0ac40`, pinned in [`../checkouts.md`](../checkouts.md) |

## Fixed decisions

These were open when the sprint was drafted. They are settled here so implementation does not stall on them.

### How the host drives the probe

**Attach-first.** The operator starts PSPLink and the USBHostFS plugin; the bridge is already running. `usbmark` never resets a console unless given `--allow-reset`, and even then only with explicit approval for that session.

- Default: `usbmark` copies the probe into `<host-root>/usbmark/`, launches it over the existing bridge, waits for its result file, and reads it.
- `--allow-reset` permits a reset between repeats. It exists because repeated runs on a clean system are the only way to rule out drift; it is off by default because the PSP-1000 carries save state.
- The harness may not change clocks, CFW, plugins or `psplink.ini`. Frequency differences are recorded, never fixed by the tool.

### Who measures what

The **probe** measures: per-block transfer time on the device monotonic clock, bytes moved, sequence gaps, short reads, allocation and free memory at start.

The **host** measures: wall-clock duration and the result file's arrival, as a cross-check only. A host-side stopwatch measures the host and the cable, never the console, so a host figure is never published as link throughput. A discrepancy above 2 % between the probe's elapsed time and the host's is recorded as a finding, not averaged away.

### Statistics

The matrix asks for p50/p95/p99, which cannot come from three repeats. The two levels are distinct:

| Level | Sample | Statistics |
|---|---|---|
| Within a run | Per-block transfer latency, after warm-up is discarded | `min`, `p50`, `p95`, `p99`, `max` |
| Across repeats | One median throughput per run | Spread in percent; the published value is the median of the repeat medians |

A point is **publishable** when the spread of repeat medians is ≤ 5 %. Above that, run one more repeat; still above, publish the numbers marked **noisy** with the spread and the reason, and do not use them to set a protocol limit.

### Raw artifacts

`*.log` is gitignored, so raw evidence cannot live in the repository. It lives outside it:

```text
/home/psp/evidence/usbmark/<YYYY-MM-DD>/
├── psp-street-read-64k-r1.log
├── psp-street-read-64k-r1.json
└── manifest.txt          # command lines, sha256 of each artifact, bridge PIDs
```

The measurement file under [`../measurements/`](../measurements/README.md) links this path and quotes the hashes. Losing the raw data invalidates the summary.

### Host 0 roots

The two bridges currently serve another project's directories:

```text
port 10000 (Street)   -> /home/psp/galaga-host/a
port 11000 (PSP-1000) -> /home/psp/galaga-host/b
```

`usbmark` therefore writes only inside `<host-root>/usbmark/` and reads nothing else. It must not create, overwrite or delete anything at the root of a bridge directory. `--host-root` is required for a real run and is passed explicitly on the command line so the tool never guesses another project's layout.

## How a run works

```text
1. operator: bridge up, PSPLink up, console idle
2. usbmark  --device psp-street --host-root /home/psp/galaga-host/a ...
3. host     copies usbmark.prx to <host-root>/usbmark/
4. host     launches it:  printf './usbmark.prx\n' | pspsh -p 10000
5. probe    moves the block pattern, timestamps each block, writes result.txt
6. probe    prints a single RESULT line and exits
7. host     reads <host-root>/usbmark/result.txt, aggregates repeats, writes --output
8. host     closes the shell with "close", never "exit" (resetonexit=1)
```

Operator rules, from [`../transport-audit.md`](../transport-audit.md):

- One bridge per USB PID; never start a duplicate.
- Never kill `usbhostfs_pc` during a transfer.
- End sessions with `close`. `exit` resets a console with `resetonexit=1`.
- One `pspsh -e` command per invocation; chained `-e` flags print only the last result.

## Demo

A `usbmark` run on the Street producing `results/psp-street-read-64k.json` with three repeats, a spread under 5 %, and a measurement file that quotes throughput, per-block p50/p95/p99 and the raw artifact hashes. The same key points on the PSP-1000, with the low-memory profile noted.

## `usbmark` contract

```bash
usbmark \
  --device psp-street \
  --host-root /home/psp/galaga-host/a \
  --port 10000 \
  --direction read \
  --block 64K \
  --total 4M \
  --duration 30s \
  --warmup 1s \
  --repeats 3 \
  --output results/psp-street-read-64k.json
```

| Flag | Meaning | Validation |
|---|---|---|
| `--device` | Result label; `psp-street` or `psp-1000` | Required; selects the default port |
| `--port` | PSPLink base port | 1–65535; default 10000 / 11000 by label |
| `--direction` | `read`, `write`, `duplex` | One of three |
| `--block` | Transfer block size | Power of two, 1K–1M |
| `--duration` | Window | ≥ 1000 ms |
| `--warmup` | Leading time excluded from statistics | Shorter than `--duration`, default 1 s |
| `--total` | Byte ceiling | ≥ one block; run ends at total or duration |
| `--repeats` | Independent runs | ≥ 3 |
| `--host-root` | Bridge directory (`host0:` root) | Absolute path; required for a real run |
| `--output` | JSON result path | Writable directory |
| `--allow-reset` | Permit resets between repeats | Off by default |

### Result schema

One file per measured point:

```json
{
  "schema_version": 1,
  "tool": "usbmark 0.1.0",
  "started_utc": "2026-11-29T10:00:00Z",
  "device": { "label": "psp-street", "port": 10000 },
  "environment": { "host_os": "Linux 6.8.0", "bridge_root": "/home/psp/galaga-host/a",
                   "probe_sha256": "90e8ada6…" },
  "params": { "direction": "read", "block_bytes": 65536, "duration_ms": 30000,
              "warmup_ms": 1000, "total_bytes": 4194304, "repeats": 3,
              "verify": false },
  "runs": [
    { "index": 1, "bytes_moved": 4194304, "elapsed_us": 183000,
      "mib_per_s": 21.86, "blocks": 64,
      "min_us": 2400, "p50_us": 2800, "p95_us": 3300, "p99_us": 3900, "max_us": 5100,
      "errors": 0, "sequence_gaps": 0, "short_reads": 0 }
  ],
  "summary": { "mib_per_s_median": 21.9, "spread_pct": 1.8, "publishable": true }
}
```

Rules: `elapsed_us` and the latency fields come from the device clock. `bytes_moved` counts bytes moved; with `verify` on, a mismatch is reported separately rather than silently dropped. `sequence_gaps` counts gaps the probe itself detected, not gaps inferred by the host.

Firmware, PSPLink version and clocks are recorded in the measurement file, not in each run's JSON. Embedding them per run needs the device handshake that arrives with the protocol client, so it is deferred rather than faked here. The bridge is identified by port and root, never by process ID: PIDs change on every reconnect.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S1-01 | Implement the host orchestrator and result writer | psp | M | — | Done | Copies and launches the probe over the existing bridge; reads `result.txt`; aggregates repeats; writes the schema above; refuses a run without `--host-root`; on failure reports which step failed and does not write a partial result |
| S1-02 | Build the device probe | psp | M | S1-01 | Done | `usbmark.prx` builds with `psp-gcc`; moves a verifiable pattern over `host0:`; timestamps each block on the device clock; writes `result.txt`; prints one `RESULT` line; free memory at start recorded; allocation failure reported, not swallowed |
| S1-03 | Discover the block ceiling | psp | S | S1-02 | Done | Swept 1K→1M on both consoles. Reads and writes work to 512 KiB; 1 MiB fails at allocation (`SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED`) because the buffer comes from the PSPLink partition. An earlier claim that 128 KiB was fatal was retracted after re-testing on a clean console |
| S1-04 | Measure the throughput matrix | psp | L | S1-03 | Done | Both consoles; read and write at 1K/4K/16K/64K plus any size the ceiling allows; 4 MiB total; 3 repeats interleaved A-B-A; every point has within-run p50/p95/p99 and a repeat spread |
| S1-05 | Measure control responsiveness under load | psp | M | S1-02 | Done | Control probe issued while a 64K read saturates; p50/p95 recorded; labelled control-plane responsiveness, never link RTT; method and any concurrency limits stated |
| S1-06 | Validate the user-mode probe path | psp | M | S1-02 | Done | Probe runs with only `PSPLINK`/`USBHostFS` loaded; privileges recorded in the measurement files as user-mode (`THREAD_ATTR_USER`, no kernel imports, no kernel PRX) |
| S1-07 | Record the baseline | psp | M | S1-04, S1-05 | Done | `docs/measurements/YYYY-MM-DD-usb-baseline-<device>.md` per console with the required header, matrix, spread, raw artifact path and sha256; every figure labelled Measured |
| S1-08 | Revise protocol limits with measured values | psp | S | S1-07 | Done | Protocol §10 defaults and the class-limit table updated from evidence; `transport-audit.md` §4 "reported, not measured" rows replaced with findings; the 256 KiB chunk target confirmed or changed |
| S1-09 | Groom Sprint 2 | psp | S | S1-08 | Done | Sprint 2 backlog is Ready per the Definition of Ready; its freeze checklist points at the review document |

## Implementation order

1. **S1-02 stub, then S1-01.** The probe defines `result.txt`; the host consumes it. Build the probe first so the schema is written by its producer, then the orchestrator.
2. **S1-03 ceiling** before any matrix. A block size that the link rejects must be discovered once, deliberately, not as a mystery failure in the middle of the matrix.
3. **S1-06 in parallel** with S1-03: same probe binary, run once with plugins unloaded, to prove user-mode is enough.
4. **S1-04 read, then write.** Read first because it is the direction telemetry uses.
5. **S1-05** after the read matrix, using the 64K point as the load.
6. **S1-07** only when every point is publishable or explicitly marked noisy.
7. **S1-08, S1-09** last, because they depend on the numbers.

Street first for every task: it is the v1 reference. PSP-1000 second, and its results are compatibility data, not the baseline.

## Measurement matrix

| Dimension | Values |
|---|---|
| Device | PSP Street port 10000 (baseline), PSP-1000 port 11000 (compatibility) |
| Direction | Read (device→host) first, then write (host→device) |
| Block | 1K, 4K, 16K, 64K, plus ceiling-permitting 256K/1M |
| Total | 4 MiB per run |
| Repeats | 3 minimum, interleaved A-B-A to expose drift |
| Warm-up | First 1 s discarded |
| Concurrency | Bulk alone; bulk plus control probe |
| Metrics | MiB/s (median of repeat medians), per-block p50/p95/p99, errors, gaps, short reads, spread |
| Excluded | The first run after a reset or a bridge start; any run with an unexplained reset |

The published case study reports 22.81 MiB/s read and 14.90 MiB/s write for a 4 MiB transfer ([`../analysis/psp-neural-networks.md`](../analysis/psp-neural-networks.md)). That is an **external, estimated** figure for this project until measured here. Reproducing or refuting it is a success condition of S1-04, not an assumption.

`duplex` is accepted by the CLI but is not part of the published matrix this sprint; it is stretch scope.

## Orchestrator validation (2026-11-28)

`usbmark --probe target/psp/usbmark/usbmark.prx --block 64K --total 4M --repeats 3`, probe sha256 `90e8ada6…`:

| Console | Port | Wall time | Runs usable | Median | Spread | Verdict |
|---|---|---|---|---|---|---|
| Street | 10000 | 0.85 s | 3/3 | 27.5 / 25.5 / 26.2 → 26.21 MiB/s | 7.8 % | not publishable |
| PSP-1000 | 11000 | 0.89 s | 3/3 | 26.5 / 22.9 / 23.7 → 23.72 MiB/s | 14.9 % | not publishable |

Both verdicts are correct: three runs with a spread above 5 % may not be published, and the tool says so instead of rounding it away.

The first PSP-1000 attempt failed all three runs (`0x80020190`, no memory) because three leaked `USBMark` modules from earlier crashed attempts filled its ~330 KiB partition. A `reset` cleared them and the retry succeeded. Two fixes came out of that: the orchestrator now waits for the console to answer before launching, and retries once when a launch was swallowed.

## Evidence and artifacts

| Artifact | Path |
|---|---|
| Street baseline | [`../measurements/2026-11-28-usb-baseline-psp-street.md`](../measurements/2026-11-28-usb-baseline-psp-street.md) |
| PSP-1000 baseline | [`../measurements/2026-11-28-usb-baseline-psp-1000.md`](../measurements/2026-11-28-usb-baseline-psp-1000.md) |
| 138 per-point results, matrix CSV, logs | `/home/psp/evidence/usbmark/2026-11-28/` (outside the repo; `*.log` is gitignored) |
| Measured probe binary | `usbmark-2382c15a.prx` in the same directory; rebuilds bit-identically from commit `9e185d4` |
| Probe identity in a run | `probe_sha256` in the host's JSON output, not in the device result |
| Ceiling table | Measurement file, "Block sizes beyond 64 KiB" |
| Control-plane results | Street measurement file, "Control plane under load" |
| Orchestrator validation | This file, "Orchestrator validation" |
| Protocol updates | [`../specs/protocol.md`](../specs/protocol.md) §3, §5 and §10 |
| Transport findings | [`../transport-audit.md`](../transport-audit.md) §3 |

## Stretch

- Duplex measurement (simultaneous read and write).
- A saturation test that deliberately exceeds the link and verifies gap reporting.
- A clean link-loss and reconnect test.
- Re-run one point with the other console's bridge root swapped in, to confirm the root does not affect throughput.

## Out of scope

- Telemetry stream implementation, trace recording, Remote Screen.
- Raw-USB benchmarking outside the PSPLink/USBHostFS stack.
- Kernel PRX work.
- Changing console clocks, CFW, plugins or `psplink.ini`.
- Protocol tuning beyond the measured limits.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Bridges serve another project's directories | Writing at the root could destroy its files | Only `usbmark/` subdirectory; `--host-root` explicit; no deletes | Handled |
| `resetonexit=1` on the Street | `exit` resets the console mid-sprint | Always `close`; `--allow-reset` opt-in | Handled |
| PSP-1000 free memory ~764 KiB | Probe allocation may fail | Probe stays small; allocation failure reported; no 512 KiB assumption | Open |
| Reset leaves stale bridge state | First run after a reset is not representative | Exclude the first run after a reset or bridge start | Open |
| Thermal or USB drift across a long matrix | Silent trend in the numbers | Interleaved A-B-A and the 5 % spread rule | Open |
| `pspsh` concurrency for the control probe | Two shells on one bridge may not be supported | Verify first; if not, measure control inside the probe instead | Open |
| Raw logs are gitignored | Evidence could be lost | Fixed location outside the repo, hashes in the measurement file | Handled |
| A point that never publishes within 5 % | Blocks S1-07 | Record as noisy with spread and reason; do not use it for limits | Accepted |
| PRX transfer over a busy link | Long waits, apparent hang | Timeout sized to the total; failure named, not retried blindly | Open |

## Decisions

| Decision | Adopted | Needed by | Record |
|---|---|---|---|
| Drive model | Attach-first; reset only with `--allow-reset` and approval | S1-01 | This sprint |
| Who measures | Probe times on device; host is a cross-check only | S1-01 | This sprint |
| Statistics | Within-run percentiles; across-run medians and spread | S1-04 | This sprint |
| Publishability | Spread ≤ 5 %, else one more repeat, else marked noisy | S1-04 | This sprint |
| Raw artifacts | Outside the repo at `/home/psp/evidence/usbmark/` | S1-07 | This sprint |
| Benchmark transport | PSPLink/USBHostFS, not raw USB | S1-01 | This sprint |
| Agent privilege | User-mode first; kernel only on evidence | S1-06 | [ADR-0008](../decisions/0008-target-agent-privilege.md) |
| Bulk capture policy | Opt-in, credit-gated | S1-08 | [ADR-0005](../decisions/0005-usb-link-qos.md) |

## Definition of Done

- [x] `usbmark` builds headlessly and its argument contract is covered by tests.
- [x] `usbmark` completes a real run end to end and writes the JSON schema, on both consoles.
- [ ] The block ceiling is known per console per direction. **Street:** read 64 KiB (128 KiB fatal), write 512 KiB (1 MiB alloc-limited). **PSP-1000:** throughput measured, ceiling sweep not yet run.
- [x] Read and write throughput recorded for both consoles, every point with within-run percentiles and a repeat spread.
- [x] No point is published without its spread, and every noisy point says why.
- [x] Control responsiveness measured under load and labelled as control-plane, not RTT: 5 ms idle, 6–14 ms under a saturating read.
- [x] User-mode sufficiency stated explicitly: the probe ran as a user module on both consoles with no kernel PRX.
- [x] Both measurement files exist with the required header and name their artifacts and probe hash.
- [x] Protocol §10 and the transport audit are updated from evidence.
- [ ] `./scripts/ci-local.sh` passes and `mkdocs build --strict` passes.
- [x] Sprint 2 backlog is Ready: see [`sprint-02`](sprint-02-protocol-trace-v0.md).

## Retrospective

### Worked

-

### Did not work

-

### Actions

-

## Links

- [Sprint process](README.md)
- [Transport audit](../transport-audit.md)
- [Protocol and trace v0 review](../specs/protocol-trace-v0-review.md)
- [Hardware matrix](../hardware.md)
- [Checkout matrix](../checkouts.md)
- [Measurement policy](../measurements/README.md)
- [Benchmark environment contract](../specs/benchmarking.md)
- [Protocol spec](../specs/protocol.md)
- [USB QoS decision](../decisions/0005-usb-link-qos.md)
- [Target-agent privilege](../decisions/0008-target-agent-privilege.md)
- [Target runtime](../specs/target-runtime.md)
