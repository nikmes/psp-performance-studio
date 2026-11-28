# Transport Audit

> **Status:** Accepted (Phase 0 evidence) · **Last updated:** 2026-11-28
> **Owner:** Sprint 0, task S0-11
> **Related:** [`hardware.md`](hardware.md), [`specs/protocol.md`](specs/protocol.md), [`sprints/sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md), [ADR-0005](decisions/0005-usb-link-qos.md), [ADR-0012](decisions/0012-transport-reliability.md)

What the host↔device link actually is on this workstation, observed directly rather than assumed. Every figure below is either an observation with a command or is explicitly marked as unverified.

## 1. Topology

```text
pspsh ──┐                         ┌── PSP Street 054c:01ca  base port 10000
        ├── usbhostfs_pc ─────────┤
        │                         └── (host0: = the bridge's working directory)
        │
        ├── usbhostfs_pc ─────────┐
        │                         └── PSP-1000   054c:01c9  base port 11000
        └── (Vita UDCD is a separate path, Phase 9)
```

Bridge PIDs change whenever a bridge is restarted (they were 61303/61307, later 237831/61307 after a reconnect). Identify a bridge by its USB PID and base port, never by process ID.

Both bridges are `usbhostfs_pc` from PSPDEV (`psplinkusb` `bae0ac40`), each pinned to one USB product ID and one base-port range. `pspsh -p <base-port>` selects the console; it does **not** select a USB PID, and passing a PID there fails.

Each bridge's working directory is that console's `host0:` root. The roots currently in use belong to **another project**:

| Bridge | base port | `host0:` root | Contents found |
|---|---|---|---|
| Street | 10000 | `/home/psp/galaga-host/a` | `galaga/`, `shot-a.raw`, `test1m.bin`, `test1m-back.bin` |
| PSP-1000 | 11000 | `/home/psp/galaga-host/b` | `galaga/`, `deployed-b.prx`, `raylib-psp/`, `textures/`, `shot-b.raw` |

Consequence: any new tool on this host writes only inside its own subdirectory of a root, e.g. `<host-root>/usbmark/`, and never at the root itself. The 1 MiB files present are prior art from earlier testing, not this project's measurements.

## 2. Observed state (2026-11-28)

| Check | Street (`-p 10000`) | PSP-1000 (`-p 11000`) |
|---|---|---|
| `ver` | `PSPLink v3.2.1` | `PSPLink v3.2.1` |
| `pspver` | `6.6.0 (0x06060010)` | `6.6.0 (0x06060010)` |
| `usbstat` | activated, cable connected, connection established | same |
| `power` | external power, 100 %, 4.150 V, **333 / 166 MHz** | external power, 100 %, 4.130 V, **222 / 111 MHz** |
| `psplink.ini` | `pid=0x1CA`, `resetonexit=1`, `pluser=0` | `pid=0x1C9` (per `hardware.md`) |

`lsusb` shows all three Sony devices simultaneously on bus 001, so the two-PSP arrangement is genuinely concurrent, not sequential.

### Quirks worth recording

- The Street reports `Battery Temp: -2147483644 deg C`, i.e. `INT_MIN + 4`. The sensor is not present on this model. Battery temperature must never be published as a metric from this console; the PSP-1000 reports a plausible `26 deg C`.
- `pspsh` chained `-e` flags (`-e "ver" -e "usbstat" -e "power" -e "config"`) produced only the **last** command's output. Run one command per invocation when the output matters.
- `resetonexit=1` in `psplink.ini` means the shell's `exit` resets the console. During measurement work, end sessions with `close` (leave the console running) and never with `exit`.
- The `psplink.ini` `pid` value is the USB product ID, so a bridge and a console only meet when both agree. Do not use live `confset pid`; it truncated the file in earlier testing. Edit the file, then relaunch PSPLink.

## 3. Measured with the probe (2026-11-28)

`usbmark` moved 4 MiB per point on both consoles. Throughput figures are in the measurement files; what belongs here is the transport **behaviour**, because it constrains the protocol.

### 64 KiB is a hard read ceiling, and exceeding it is fatal

| Single `sceIoRead` size | Result |
|---|---|
| 64 KiB | works, repeatable |
| 128 KiB | kills the link; the console re-enumerates as a new USB device |
| 256 KiB | same |
| 1 MiB | same |

This is not a short read or an error code the agent can handle: the PSPLink/USBHostFS path drops out and the bridge must be restarted on the host. The 64 KiB figure in [`specs/protocol.md`](specs/protocol.md) was labelled "reported"; it is now measured, and it is a hard boundary rather than a performance hint.

Consequences:

- The telemetry class limit of 64 KiB per frame is the maximum a single transfer can carry, with no headroom for a header.
- Any bulk transfer must be chunked by the target agent at 64 KiB or less, regardless of what a higher layer asks for.
- A probe or agent that trusts a caller's block size will take the link down. The block size must be clamped by the transport, not by the caller.

### The link is latency-bound, not bandwidth-bound

One 64 KiB read takes ~2.0–2.2 ms and delivers ~30 MiB/s. One 1 KiB read takes ~186 µs and delivers ~5 MiB/s. The cost is dominated by a fixed per-call component, so throughput scales with block size until the 64 KiB ceiling.

Consequence for the protocol: batching samples into as few frames as the 30 Hz snapshot rate allows is worth far more than compression. A per-sample frame rate would spend the link on overhead.

### Writes are slower than reads and fall off faster

Write throughput is roughly a third of read at 64 KiB on the Street. Writes also complete only when the file is closed, so a write benchmark must close before timing ends.

### Memory: the probe does not run in the partition the docs claimed

`meminfo` shows two relevant partitions:

| Partition | Size | Free, Street | Free, PSP-1000 | Use |
|---|---|---|---|---|
| 1 | 3 MiB | ~750 KiB | ~330 KiB | PSPLink modules live here |
| 2 | 55 MiB / 24 MiB | ~55 MiB | ~24 MiB | Application memory |

`hardware.md` quoted "~51 MiB free" for the Street, which is partition 2 when idle. A PSPLink-loaded module actually runs in **partition 1**, where only a few hundred kilobytes are free. The block buffer must therefore be allocated from partition 2 (`PSP_MEMORY_PARTITION_USER`); allocating from the calling partition caps block size at a few hundred kilobytes for reasons unrelated to USB.

A game left running on the PSP-1000 held partition 2 down to 258 KiB and made module load fail with `0x80020190`. Reset PSPLink before measuring, and check `meminfo` before believing any allocation failure.

### The shell resets when a module exits, if `resetonexit=1`

On the Street, `ms0:/PSP/GAME/PSPLINK/psplink.ini` had `resetonexit=1`. Every module exit therefore reset the PSPLink shell, and a command sent during that window was swallowed silently. That produced a bimodal throughput cluster (~26 vs ~30 MiB/s at 64 KiB) that looked like USB variance but was really a console recovering from a shell restart.

The Street's `psplink.ini` was changed to `resetonexit=0` on 2026-11-28, with the original saved to the host. The PSP-1000 already had `0`. After the change the 64 KiB read is stable at ~30 MiB/s with a 2.7 % spread.

## 4. What the protocol may assume

These are supported by observation and are safe to build on:

- The link is an ordered byte stream with disconnect and reset, not a datagram service.
- The host drives; the device produces. A device that blocks waiting for the host will freeze the application, which is why the protocol forbids device-side blocking.
- Several devices can be attached to one host at once, each through its own bridge and port.
- The link survives for hours (the bridges above have been up since before this audit).

## 5. What is unverified

| Item | Why it matters | When it is answered |
|---|---|---|
| ~~Maximum transfer size in one call~~ | **Measured.** Read: 64 KiB is the ceiling and larger reads are fatal. Write: 512 KiB works, 1 MiB fails to allocate (`0x800200D9`) with 55 MiB free | Closed |
| ~~Sustained throughput~~ | **Measured** on both consoles, read and write, 1–64 KiB blocks, 5 repeats. Zero errors across 80 points | Closed |
| ~~Latency distribution (idle link)~~ | **Measured.** p50 181–2317 µs read by block size; p95 within 20 % of p50 | Closed |
| Whether a transfer is blocking, interruptible and time-bounded | Decides whether the target agent needs its own transfer thread; every call blocked for its full duration in our runs, but no cancellation path was tested | Sprint 1, S1-02 follow-up |
| Buffer ownership and cache rules for DMA | Decides where `sceKernelDcacheWritebackRange` must be called | Phase 1 |
| Latency **under load**, and stall behaviour | Heartbeat timeout and resync thresholds | Sprint 1, S1-05 |
| Whether two `pspsh` sessions can share one bridge concurrently | Decides how control responsiveness is measured | Sprint 1, S1-05 |

The three closed rows were closed by measurement, not by argument. The protocol was written so that none of them changes the frame layout; the 64 KiB find does change one limit, and [`specs/protocol.md`](specs/protocol.md) now carries it as a hard constraint rather than a hint.

## 6. Operating discipline

- One bridge per USB PID, disjoint base-port ranges, one `host0:` root per bridge.
- Never start a second bridge for a PID that already has one.
- Never kill `usbhostfs_pc` during a transfer; close the shell first.
- Copy to the memory stick in small batches and verify, rather than one large copy; interrupted USB copies corrupt the stick's file system.
- Treat the low-memory console's free memory as a budget decision, not an obstacle: 128–256 KiB ring profile there, 512 KiB default on the Street.

## 7. Consequence for Sprint 1

[`sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md) must measure, per console: block-size sweep, direction split, sustained throughput, and latency. The unverified rows above are its acceptance targets, and its numbers replace the "reported" figures in this document rather than being copied from them.
