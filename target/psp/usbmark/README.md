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

The probe is driven by the host over the existing bridge, one run per point:

```text
usbmark (host)  --reset-->  psp-link  -->  usbmark.prx  --pattern-->  host0:/usbmark.bin
                                                     |
                                                     +-- result JSON on host0:
```

Result fields, each one a number the console produced:

- `device`, `firmware`, `psplink_version`, `port`;
- `direction`, `block_bytes`, `bytes_moved`, `duration_us`;
- `min_us`, `p50_us`, `p95_us`, `max_us` per block;
- `errors`, `sequence_gaps`, `short_reads`;
- `allocation_bytes`, `free_user_mem_at_start`.

## Deliberately not implemented yet

- No transfer loop, no timing, no JSON writer.
- No kernel-mode path. Privilege stays user-mode first per [ADR-0008](../../../docs/decisions/0008-target-agent-privilege.md).

S1-02 implements the probe; S1-03 measures with it. The host CLI already validates and echoes the request that the probe will receive.

## Rules inherited from the transport audit

- One bridge per USB PID, base port 10000 or 11000.
- End the session with `close`, not `exit`.
- Never kill `usbhostfs_pc` during a transfer.
- Two runs are not a result; the CLI refuses fewer than three repeats.

See [`docs/transport-audit.md`](../../../docs/transport-audit.md) and [`docs/sprints/sprint-01-usb-baseline.md`](../../../docs/sprints/sprint-01-usb-baseline.md).
