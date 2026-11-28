# Transport Audit

> **Status:** Accepted (Phase 0 evidence) · **Last updated:** 2026-11-28
> **Owner:** Sprint 0, task S0-11
> **Related:** [`hardware.md`](hardware.md), [`specs/protocol.md`](specs/protocol.md), [`sprints/sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md), [ADR-0005](decisions/0005-usb-link-qos.md), [ADR-0012](decisions/0012-transport-reliability.md)

What the host↔device link actually is on this workstation, observed directly rather than assumed. Every figure below is either an observation with a command or is explicitly marked as unverified.

## 1. Topology

```text
pspsh ──┐                         ┌── PSP Street 054c:01ca  base port 10000
        ├── usbhostfs_pc 61303 ───┤
        │                         └── (host0: = the bridge's working directory)
        │
        ├── usbhostfs_pc 61307 ───┐
        │                         └── PSP-1000   054c:01c9  base port 11000
        └── (Vita UDCD is a separate path, Phase 9)
```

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

## 3. What the protocol may assume

These are supported by observation and are safe to build on:

- The link is an ordered byte stream with disconnect and reset, not a datagram service.
- The host drives; the device produces. A device that blocks waiting for the host will freeze the application, which is why the protocol forbids device-side blocking.
- Several devices can be attached to one host at once, each through its own bridge and port.
- The link survives for hours (the bridges above have been up since before this audit).

## 4. What is unverified

| Item | Why it matters | When it is answered |
|---|---|---|
| Maximum packet or transfer size the hostfs driver accepts in one call | Frame-size ceiling for both classes; currently 64 KiB read / 1 MiB write are **reported, not measured** | Sprint 1, S1-03 ceiling sweep |
| Whether a transfer is blocking, interruptible and time-bounded | Determines whether the target agent needs its own transfer thread | Sprint 1 |
| Buffer ownership and cache rules for DMA | Decides where `sceKernelDcacheWritebackRange` must be called | Sprint 1 |
| Sustained throughput and burst loss behaviour | Numeric input for the credit scheme; without it, credit-based flow control is speculative | Sprint 1 |
| Latency distribution, including stall behaviour under load | Heartbeat timeout and resync thresholds | Sprint 1 |
| Whether two `pspsh` sessions can share one bridge concurrently | Decides how control responsiveness is measured | Sprint 1, S1-05 |

The protocol is deliberately written so that none of these five change the frame layout. That is why framing can be implemented before Sprint 1 reports.

## 5. Operating discipline

- One bridge per USB PID, disjoint base-port ranges, one `host0:` root per bridge.
- Never start a second bridge for a PID that already has one.
- Never kill `usbhostfs_pc` during a transfer; close the shell first.
- Copy to the memory stick in small batches and verify, rather than one large copy; interrupted USB copies corrupt the stick's file system.
- Treat the low-memory console's free memory as a budget decision, not an obstacle: 128–256 KiB ring profile there, 512 KiB default on the Street.

## 6. Consequence for Sprint 1

[`sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md) must measure, per console: block-size sweep, direction split, sustained throughput, and latency. The unverified rows above are its acceptance targets, and its numbers replace the "reported" figures in this document rather than being copied from them.
