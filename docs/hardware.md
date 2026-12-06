# Hardware Matrix

> **Status:** Living · **Last updated:** 2026-11-28

This page records the physical devices, how the host reaches them, and the role each one plays in implementation. Every measurement must name its device, CFW, memory profile and port.

## 1. Device lanes (read first)

Two consoles hang off this host, one per lane. A lane is the tuple that must not be
shared: the console's port, the `host0:` root its bridge serves, and the toolchain
whose `psp/lib` a session installs into. **Either lane may be used, but only inside a
held lock.** Lane B is the default; lane A is shared with raylib-psp.

| | lane B — **this project** | lane A — raylib-psp |
|---|---|---|
| Console | PSP Street (E1000), 64 MB | PSP-1000, 32 MB |
| Port | **10000** | 11000 |
| `host0:` root | `/home/psp/psp-lanes/street` | `/home/psp/psp-lanes/p1000` |
| Toolchain | `PSPDEV=/home/psp/toolchains/pspdev-street` | `PSPDEV=/home/psp/pspdev` |
| Used from here? | **Default** | **Under lock only** |

Lane A is shared with `/home/psp/raylib-psp`. Two clients on one console corrupt both
sides' timings, and two sessions on one toolchain silently link each other's library —
which is what the lock and the separate `pspdev-street` prevent.

```bash
export PSP_LANE_OWNER=studio-1
/home/psp/raylib-psp/tools/psp-lane.sh --lane b status     # free | LOCKED by <owner>
/home/psp/raylib-psp/tools/psp-lane.sh --lane b lock --purpose "<task>"
# ... work ...
/home/psp/raylib-psp/tools/psp-lane.sh --lane b unlock
```

Check, lock, work, unlock — and release on every exit path. A device session also
needs the user's approval (`AGENTS.md` 14). `scripts/env-lane-b.sh` sets
`PSPDEV`, `PSP_STUDIO_PORT` and `PSP_STUDIO_ROOT` for this lane.

**Historical note.** Measurements taken before the lane policy used the roots
`/home/psp/galaga-host/a` and `/home/psp/galaga-host/b`, and the PSP-1000 was
measured over port 11000. Those files record what was actually run and are not
rewritten; the paths are history, not current configuration. From the lane policy
onward, this project measures lane B only.

## 2. Confirmed devices

| Role | Device | USB PID | PSPLink port | Firmware | CFW | RAM | CPU / bus | Free user RAM | Notes |
|---|---|---|---|---|---|---|---|---|---|
| **Lane B (ours)** | PSP Street (user: 1002) | `054c:01ca` | 10000 | 6.60 `0x06060010` | ARK-5 | 64 MB | 333 / 166 MHz | part. 1 (PSPLink modules) ~750 KiB free; part. 2 ~55 MiB free when idle | `ARKCompatLayer`, `PSPLINK`, `USBHostFS` loaded; external power 4.150 V; `psplink.ini` `pid=0x1CA`, `resetonexit=0` (changed 2026-11-28) |
| **Lane A (reference)** | PSP-1000 | `054c:01c9` | 11000 | 6.60 `0x06060010` | ARK-4 (reported) | 32 MB | 222 / 111 MHz | part. 1 (PSPLink modules) ~330 KiB free; part. 2 ~24 MiB free when idle | Owned by raylib-psp; not used from this project |
| **Vita / Phase 9** | PS Vita, model `0x00010000`, firmware 3.70 | `054c:1337` | 192.168.0.109 (DHCP) | 1337 FTP, 1338 command | VitaCompanion 1.11 | TBD | 2026-12-06 | `PSPS00001` agent | UDCD UVC; userland agent writes `ux0:/data/pspstudio` |

Measured with `pspsh` on 2026-11-28:

- both PSPs report **PSPLink v3.2.1** and **PSP firmware 6.60** (`pspver` → `6.6.0 (0x06060010)`);
- the Street reports **333 MHz CPU / 166 MHz bus**, external power and a ~64 MB memory profile;
- the PSP-1000 reports **222 MHz CPU / 111 MHz bus**, external power, a 24 MB user partition and a 512 KiB maximum free block;
- `usbstat` reports the link activated, cable connected and connection established on both consoles;
- the Vita enumerates as `PS-Vita` with serial `UDCD UVC` (VitaCompanion path).

Free memory depends on which partition is meant: PSPLink loads modules into **partition 1** (3 MiB), while the application owns **partition 2** (55 MiB on the Street, 24 MiB on the PSP-1000). A number quoted without its partition is meaningless here; see [`transport-audit.md`](transport-audit.md) §3.

On 2026-11-28 the Street's `psplink.ini` was changed from `resetonexit=1` to `0`, so a module that exits no longer resets the PSPLink shell between measurement points. The original file is kept in the lane root at `/home/psp/psp-lanes/street/usbmark/psplink-street.orig.ini` (a copy also exists under the pre-lane root). The PSP-1000 already had `resetonexit=0`.

The Street's `power` output reports `Battery Temp: -2147483644 deg C` — the sensor is absent on this model (the PSP-1000 reports `26 deg C`). Battery temperature is therefore not a measurable metric on the primary console.

Exact model naming (Street `1002`, PSP-1000 revision) and the exact ARK version still need a label or system-settings check; the RAM profile, firmware and CFW family are confirmed. Transport details and the PSPLink command gotchas are in [`transport-audit.md`](transport-audit.md).

## 3. Bridges and ports

PSPLink uses the USB product ID from each console's `ms0:/PSP/GAME/PSPLINK/psplink.ini`. One bridge per ID, on a distinct base port:

```text
0x1CA -> base port 10000 -> /home/psp/psp-lanes/street   # lane B, ours
0x1C9 -> base port 11000 -> /home/psp/psp-lanes/p1000    # lane A, raylib-psp
```

The bridge is started by the lane tool, which passes the root as an argument:

```bash
PSP_LANE_OWNER=studio-1 /home/psp/raylib-psp/tools/psp-lane.sh --lane b up
pspsh -p 10000 -e "pspver"
PSP_LANE_OWNER=studio-1 /home/psp/raylib-psp/tools/psp-lane.sh --lane b down
```

Rules:

- **Never start `usbhostfs_pc` from a working directory.** Its cwd silently becomes `host0:`; use the lane tool.
- Keep the two base-port ranges disjoint, and never work a lane without its lock.
- Never kill `usbhostfs_pc` mid-transfer; close `pspsh` first.
- A stale lock is not a lock: if the recorded holder pid is dead the lane is free.
- Do not use live `confset pid`; it has truncated `psplink.ini` in testing. Edit or copy the file and relaunch PSPLink.
- `pspsh -p` selects the base port, not the USB PID.

## 4. Role assignment

### Lane B — PSP Street / ARK-5 / 64 MB / port 10000

The default console. Use for:

- the v1 reference baseline;
- protocol and trace v0;
- USB throughput and latency baseline;
- telemetry-rate and recorder-budget validation;
- CPU/GE analysis and graphics-lab comparisons;
- 333/166 MHz measurements.

### Lane A — PSP-1000 / ARK-4 / 32 MB / port 11000

Shared with the raylib-psp project; usable when its lock is free. Use for the 32 MB
memory profile, low-memory agent behaviour and a second constellation of numbers. Its
earlier use by this project (before the lane policy) produced the historical PSP-1000
files in `docs/measurements/`.

### Vita — Phase 9 only

Use for the Phase 9 transport/privilege spike:

- VitaCompanion and USB transport;
- build/deploy path;
- target-agent privilege model;
- no v1 metric or benchmark commitment.

## 5. Implementation use

| Stage | Lane B (Street) | Lane A | Vita |
|---|---|---|---|
| Sprint 0 | Record identity, clocks, memory, ports; run hello world | Historical | Record model/firmware/VitaCompanion; no v1 work |
| Sprint 1 | USB baseline matrix | Historical; repeat under lock if a 32 MB comparison is needed | Not used |
| Phase 1 | Recorder and telemetry | Not used | Not used |
| Phase 2 | CPU profiler, sampling | Not used | Not used |
| Phase 3 | GE/timeline | Not used | Not used |
| Phase 4 | Memory/VFPU/ME | Not used | Not used |
| Phase 5 | Graphics-lab baselines | Not used | Not used |
| Phase 9 | Regression only | Not used | Transport/privilege spike |

## 6. Measurement rules

- Every result names device, CFW, firmware, RAM profile, clock, USB port and build hash.
- Never compare PSP Street and PSP-1000 numbers without saying they are different devices.
- Do not generalize ARK-5 behavior to ARK-4 or vice versa.
- On the PSP-1000, check free memory before allocating the ring; fall back to 128–256 KiB and report the actual size.
- Record external power and clock on both; do not assume 333 MHz.
- The ARK-5 `power` temperature reading was invalid (`-2147483644`); do not use it as a thermal measurement.
- **Never load `target/psp/cacheprobe`**: on 2026-12-04 it left the console
  unresponsive to `reset` and required a power cycle. The cache-miss method is
  rejected as unsafe; see [`measurements/2026-12-04-vfpu-me-cache.md`](measurements/2026-12-04-vfpu-me-cache.md).

## 7. Open items

- Exact PSP Street model/revision (`1002` reported) and PSP-1000 revision; confirm from the label or system information.
- Exact ARK-5 and ARK-4 versions; the module list confirms CFW family but not the release string.
- Vita model, firmware and VitaCompanion version; Phase 9.
- Whether the PSP-1000 free-memory headroom changes after unloading non-essential plugins.
- Whether 333 MHz is stable on the PSP-1000 under sustained measurement.

## 8. Current decision

**Leave both consoles as they are (2026-11-28).** No ARK-5 upgrade is planned for the PSP-1000.

- The PSP Street remains the ARK-5 primary baseline.
- The PSP-1000 remains the ARK-4 low-memory compatibility target.
- ARK-5 is currently a pre-release; upgrading the only ARK-4 device would remove compatibility coverage.
- Revisit only if:
  - ARK-4 compatibility is no longer needed;
  - ARK-5 leaves pre-release and matching CFW becomes a benchmark requirement;
  - a tested recovery path (DC10, Pandora or Baryon Sweeper) is ready.

The devices are not to be reflashed, reset or reconfigured as part of normal measurement work.

## 9. Kernel-visible facts (measured on lane B)

- `sceKernelSetAlarm`, `sceSTimerSetHandler` and VBlank
  `sceKernelRegisterSubIntrHandler` handlers all run in **thread context** on
  ARK-5: `SR` reads `IE=1, EXL=0` and EPC is frozen at a kernel address. No
  interrupt-time user PC is obtainable through PSPSDK.
- `sceSTimerAlloc` returns an owned timer (an opaque id, not a channel index).
  The cycle unit is about **45 MHz**: `cycle=3 000 000` measured 15 Hz, which
  matches the header's `4 194 303 ≈ 0.1 s`.
- `sceKernelReferThreadDebugStatus` returns `EPC` and `SR` of `0x7F800001` and
  `kstack=0` for a running thread; `thctx` prints "Real EPC 0x00000000".
  `0x7F800001` is below the user/kernel boundary — reject it before tagging.
- A PRX loaded with `pspsh -e` runs `main` inside the loader's thread. Long work
  must create its own thread, or the module loads and never runs.

## 10. Links

- [`specs/target-runtime.md`](specs/target-runtime.md) — agent memory budget and low-memory fallback.
- [`specs/protocol.md`](specs/protocol.md) — session defaults and device identity.
- [`decisions/0013-telemetry-and-retention-budgets.md`](decisions/0013-telemetry-and-retention-budgets.md) — default ring buffer.
- [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) — hardware confirmation task.
- [`checkouts.md`](checkouts.md) — toolchain paths.
