# `usbmark` device probe

> **Status:** Skeleton · **Sprint:** 1 · **Owner:** S1-02

The on-console half of `usbmark`. It runs as a user-mode homebrew through PSPLink and exercises the same PSPLink/USBHostFS path the product will use. Nothing here benchmarks raw USB: a raw-USB number would not describe the transport that carries telemetry.

## Responsibilities

| Responsibility | Detail |
|---|---|
| Move a known pattern | Read and write a deterministic byte pattern so corruption is detectable, not just slow |
| Timestamp on the device | Use the device monotonic clock (`sceKernelGetSystemTimeWide`), never the host clock |
| Respect the block size | Take the block size from the host request; do not assume 64 KiB |
| Report sequence gaps | Count and report missing or reordered blocks instead of averaging them away |
| Stay small | The PSP-1000 has ~764 KiB free after PSPLink; no 512 KiB allocation may be assumed |
| Exit cleanly | Close the shell; never `exit` on a console with `resetonexit=1` |

## Planned interface

Attach-first: the host never resets a console unless `--allow-reset` was passed with approval. The host copies the probe into `<host-root>/usbmark/`, launches it over the existing bridge, and reads what it wrote.

```text
usbmark (host)                          pspsh -p <port>                usbmark.prx
     |                                       |                              |
     +-- copy to <host-root>/usbmark/ ------> |                              |
     +-- printf './usbmark.prx\n' | pspsh --> | ---------------------------> |
                                                                             |
          <host-root>/usbmark/result.json <---------------------------------- +
          RESULT line on stdout <-------------------------------------------- +
```

The probe must never write outside `<host-root>/usbmark/`: the bridge roots on this host belong to another project.

### Result fields, all produced on the device

Per run: `index`, `bytes_moved`, `elapsed_us`, `blocks`, `min_us`, `p50_us`, `p95_us`, `p99_us`, `max_us`, `errors`, `sequence_gaps`, `short_reads`.

At start: `free_user_mem_at_start`, `allocation_bytes`, `firmware`, `psplink_version`, `cpu_mhz`, `bus_mhz`.

- Timings come from `sceKernelGetSystemTimeWide`; the host clock is never used for a published figure.
- `bytes_moved` counts bytes whose pattern verified.
- `sequence_gaps` counts gaps the probe detected, not gaps the host inferred.
- A single `RESULT` line on stdout lets the operator confirm the run without opening the JSON.

## Deliberately not implemented yet

- No transfer loop, no timing, no JSON writer: this file is the contract, S1-02 is the implementation.
- No kernel-mode path. Privilege stays user-mode first per [ADR-0008](../../../docs/decisions/0008-target-agent-privilege.md).
- No block-size discovery; the sweep lives in S1-03 and drives the same probe.

S1-02 implements the probe; S1-03 measures with it. The host CLI already validates and echoes the request that the probe will receive.

## Rules inherited from the transport audit

- One bridge per USB PID, base port 10000 or 11000.
- End the session with `close`, not `exit`.
- Never kill `usbhostfs_pc` during a transfer.
- Two runs are not a result; the CLI refuses fewer than three repeats.

See [`docs/transport-audit.md`](../../../docs/transport-audit.md) and [`docs/sprints/sprint-01-usb-baseline.md`](../../../docs/sprints/sprint-01-usb-baseline.md).
