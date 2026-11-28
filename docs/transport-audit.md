# Transport Audit

> **Status:** Accepted (Phase 0 evidence) · **Last updated:** 2026-11-28
> **Owner:** Sprint 0, task S0-11
> **Related:** [`hardware.md`](hardware.md), [`specs/protocol.md`](specs/protocol.md), [`sprints/sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md), [ADR-0005](decisions/0005-usb-link-qos.md), [ADR-0012](decisions/0012-transport-reliability.md)

What the host↔device link actually is on this workstation, observed directly rather than assumed. Every figure below is either an observation with a command or is explicitly marked as unverified.

## 1. Topology and lanes

```text
pspsh ──┐                         ┌── PSP Street 054c:01ca  port 10000  lane B (ours)
        ├── usbhostfs_pc ─────────┤
        │                         └── host0: = /home/psp/psp-lanes/street
        │
        ├── usbhostfs_pc ─────────┐
        │                         └── PSP-1000   054c:01c9  port 11000  lane A (raylib-psp)
        └── (Vita UDCD is a separate path, Phase 9)
```

Either lane may be driven, but only inside its lock: lane B is the default and lane A
is shared with `/home/psp/raylib-psp`. Two clients on one console corrupt both
projects' timings. The lane tool is `/home/psp/raylib-psp/tools/psp-lane.sh`, and
every session is check → lock → work → unlock, with the user's approval first.

| Lane | Port | `host0:` root | Toolchain | Used here |
|---|---|---|---|---|
| B | 10000 | `/home/psp/psp-lanes/street` | `/home/psp/toolchains/pspdev-street` | **default** |
| A | 11000 | `/home/psp/psp-lanes/p1000` | `/home/psp/pspdev` | under lock |

Bridge PIDs change whenever a bridge restarts. Identify a bridge by its USB PID
and base port, never by process ID.

Both bridges are `usbhostfs_pc` from PSPDEV (`psplinkusb` `bae0ac40`), each
pinned to one USB product ID and one base-port range. `pspsh -p <base-port>`
selects the console; it does **not** select a USB PID, and passing a PID there
fails.

**Never start `usbhostfs_pc` from a working directory.** Its cwd silently
becomes `host0:`; the lane tool passes the root as an argument
(`--lane b up` / `down`). The lane roots are ours, so this project writes
`usbmark/`, `telemetry/` and `channel/` beneath them; that is expected, unlike
the pre-lane roots which belonged to another project.

**Historical note.** Before the lane policy this project used
`/home/psp/galaga-host/{a,b}` as roots and measured the PSP-1000 over port
11000. The measurement files record what was run at the time and are not
rewritten; those paths are history.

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

### Block-size ceiling: 512 KiB verified, 1 MiB blocked by allocation

| Single `sceIoRead` | Street | PSP-1000 |
|---|---|---|
| 1, 4, 16, 64 KiB | works | works |
| 128 KiB | works, 30.5 MiB/s | works, 25.6 MiB/s |
| 256 KiB | works, 25.7 MiB/s | works, 24.4 MiB/s |
| 512 KiB | works, 31.4 MiB/s | works, 25.8 MiB/s |
| 1 MiB | not testable: allocation fails | not testable: allocation fails |

A 1 MiB block cannot be allocated by the probe at all: `sceKernelAllocPartitionMemory` returns `0x800200D9`, which the console names `SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED`. The limit is memory, not USB.

**Retraction.** An earlier version of this document stated that 64 KiB was a hard read ceiling and that 128 KiB was fatal. Both statements were wrong. The failures were observed while the console was recovering from a failed 1 MiB attempt and a `resetonexit=1` shell restart; the same 128–512 KiB reads succeed repeatably once the console is clean (verified on both consoles). The lesson is methodological: a transport limit must not be concluded from failures observed while the link is re-establishing.

What remains true: a caller-supplied block size larger than the available memory block fails, and the probe's buffer is allocated from the **calling partition**, which for a PSPLink module is partition 1 (~700 KiB free on the Street, ~330 KiB on the PSP-1000). That, not the USB stack, is why 512 KiB works and 1 MiB does not.

### The link is latency-bound, not bandwidth-bound

One 64 KiB read takes ~2.0–2.2 ms and delivers ~30 MiB/s. One 1 KiB read takes ~186 µs and delivers ~5 MiB/s. The cost is dominated by a fixed per-call component, so throughput scales with block size until the 64 KiB ceiling.

Consequence for the protocol: batching samples into as few frames as the 30 Hz snapshot rate allows is worth far more than compression. A per-sample frame rate would spend the link on overhead.

### Writes are slower than reads and fall off faster

Write throughput is roughly a third of read at 64 KiB on the Street. Writes also complete only when the file is closed, so a write benchmark must close before timing ends.

### Memory: the probe does not run in the partition the docs claimed

Measured with `target/psp/memprobe`, on both consoles:

| Question | Street | PSP-1000 |
|---|---|---|
| Free memory seen by the module | 786 432 | 786 432 |
| Largest contiguous block | 524 288 (512 KiB) | 524 288 (512 KiB) |
| 512 KiB allocation | succeeds | succeeds |
| 640 KiB allocation | fails, `0x800200D9` | fails, `0x800200D9` |

The ceiling is the largest contiguous block, not total free. `psplink meminfo` reports different figures for the PSP-1000 (330 240 free, 297 728 largest), because it describes a different partition context than the one a PSPLink-loaded module allocates from; `meminfo` alone is not a guide to an agent's budget. An earlier version of this document explained the limit as "partition 1" and then as "partition 2"; both were guesses, and this ladder is the measurement that replaced them.

Consequence: a PSPLink-loaded agent has one 512 KiB block to share between its code and its buffers. The ring budget in ADR-0013 (512 KiB default) cannot fit on this load path with any code at all.

A game left running on the PSP-1000 held partition 2 down to 258 KiB and made module load fail with `0x80020190`. Reset PSPLink before measuring, and check `meminfo` before believing any allocation failure.

### Module-side file I/O can hang while the shell still works

On the PSP-1000, a freshly loaded module reached `main` and then never wrote a
byte, with no error and no output, while `ls host0:` and `cp` from the shell
succeeded at the same moment. `pspsh -e reset` cleared it and the same binary
ran correctly.

Consequence: verifying the link with `ls` proves nothing about whether a
module can do I/O. Use a module that writes a marker at start, and treat
"loaded but silent" as a wedged hostfs rather than a slow agent.

A known trigger is a second tool holding the same bridge: a session shared
with another `pspsh` produced exactly this state. Check for competing
processes before believing a device measurement, and reset the PSPLink session
rather than retrying blindly.

### A failed module load can leave a module resident

On the PSP-1000, three attempts that failed with `0x80020190` (`SCE_KERNEL_ERROR_NO_MEMORY`) still left three `USBMark` module UIDs in the module list, and they consumed enough of the 330 KiB partition that every later load failed the same way. One `pspsh -e reset` cleared them.

Consequence for the target agent: a failed start is not necessarily a clean failure on the console. The host must be able to detect the leaked state (`modlist`) and clear it, and a retry policy that only re-issues the launch will loop until the partition is swept.

### Getting bytes off the console: one file per frame

A `host0:` file's size is recorded only on close, so a growing recording
cannot be read in place. Three mechanisms were measured on the Street
([`measurements/2026-11-28-live-channel.md`](measurements/2026-11-28-live-channel.md)):

| Strategy | First readable | Open+close, 32 frames | Write, 2 MiB |
|---|---|---|---|
| One file, reopened per frame | 7 ms | 24.1 ms | 147.3 ms |
| **One file per frame (adopted)** | 7 ms | 25.8 ms | 148.3 ms |
| Ring of eight slots | 7 ms | 27.9 ms | 148.1 ms |

An `open` on hostfs costs ~0.8 ms, not the ~17 ms a memory stick open costs,
which is why a file per frame is affordable. It was adopted over the cheaper
append strategy because a file that exists is then a complete frame: the host
never reconstructs a boundary or guards against a slot being rewritten while
it reads. The host consumes and deletes each file, bounding the directory.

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
| ~~Latency under load~~ | **Measured.** A control ping took 6–14 ms while a 64 KiB read saturated the link, against 5 ms idle; the stream itself held its throughput | Closed |
| ~~Two `pspsh` sessions on one bridge~~ | **Measured.** They coexist: a control command during a streaming read neither broke the stream nor blocked for more than ~14 ms | Closed |

The three closed rows were closed by measurement, not by argument. The protocol was written so that none of them changes the frame layout; the 64 KiB find does change one limit, and [`specs/protocol.md`](specs/protocol.md) now carries it as a hard constraint rather than a hint.

## 6. Operating discipline

- **Ask before touching a console.** No `pspsh`, no bridge start or restart, no module launch, no `ms0:` write without the user approving that use of PSPLink. Say which console, which port and what will run first.
- One bridge per USB PID, disjoint base-port ranges, one `host0:` root per bridge.
- Never start a second bridge for a PID that already has one.
- Never kill `usbhostfs_pc` during a transfer; close the shell first.
- Copy to the memory stick in small batches and verify, rather than one large copy; interrupted USB copies corrupt the stick's file system.
- Treat the low-memory console's free memory as a budget decision, not an obstacle: 128–256 KiB ring profile there, 512 KiB default on the Street.

## 7. Consequence for Sprint 1

[`sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md) must measure, per console: block-size sweep, direction split, sustained throughput, and latency. The unverified rows above are its acceptance targets, and its numbers replace the "reported" figures in this document rather than being copied from them.
