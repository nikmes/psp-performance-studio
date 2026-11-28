# Hardware Matrix

> **Status:** Living · **Last updated:** 2026-11-28

This page records the physical devices, how the host reaches them, and the role each one plays in implementation. Every measurement must name its device, CFW, memory profile and port.

## 1. Confirmed devices

| Role | Device | USB PID | PSPLink port | Firmware | CFW | RAM | CPU / bus | Free user RAM | Notes |
|---|---|---|---|---|---|---|---|---|---|
| **Primary** | PSP Street (user: 1002) | `054c:01ca` | 10000 | 6.60 `0x06060010` | ARK-5 | 64 MB | 333 / 166 MHz | part. 1 (PSPLink modules) ~750 KiB free; part. 2 ~55 MiB free when idle | `ARKCompatLayer`, `PSPLINK`, `USBHostFS` loaded; external power 4.150 V; `psplink.ini` `pid=0x1CA`, `resetonexit=0` (changed 2026-11-28) |
| **Compatibility** | PSP-1000 | `054c:01c9` | 11000 | 6.60 `0x06060010` | ARK-4 (reported) | 32 MB | 222 / 111 MHz | part. 1 (PSPLink modules) ~330 KiB free; part. 2 ~24 MiB free when idle | 24 MB user partition; `PSPLINK` and `USBHostFS` loaded; external power 4.130 V; low-memory profile |
| **Vita / Phase 9** | PS Vita | `054c:1337` | n/a | TBD | VitaCompanion + tools | TBD | TBD | TBD | UDCD UVC; not a v1 target |

Measured with `pspsh` on 2026-11-28:

- both PSPs report **PSPLink v3.2.1** and **PSP firmware 6.60** (`pspver` → `6.6.0 (0x06060010)`);
- the Street reports **333 MHz CPU / 166 MHz bus**, external power and a ~64 MB memory profile;
- the PSP-1000 reports **222 MHz CPU / 111 MHz bus**, external power, a 24 MB user partition and a 512 KiB maximum free block;
- `usbstat` reports the link activated, cable connected and connection established on both consoles;
- the Vita enumerates as `PS-Vita` with serial `UDCD UVC` (VitaCompanion path).

Free memory depends on which partition is meant: PSPLink loads modules into **partition 1** (3 MiB), while the application owns **partition 2** (55 MiB on the Street, 24 MiB on the PSP-1000). A number quoted without its partition is meaningless here; see [`transport-audit.md`](transport-audit.md) §3.

On 2026-11-28 the Street's `psplink.ini` was changed from `resetonexit=1` to `0`, so a module that exits no longer resets the PSPLink shell between measurement points. The original file is kept at `host0:/usbmark/psplink-street.orig.ini` (i.e. `/home/psp/galaga-host/a/usbmark/psplink-street.orig.ini`). The PSP-1000 already had `resetonexit=0`.

The Street's `power` output reports `Battery Temp: -2147483644 deg C` — the sensor is absent on this model (the PSP-1000 reports `26 deg C`). Battery temperature is therefore not a measurable metric on the primary console.

Exact model naming (Street `1002`, PSP-1000 revision) and the exact ARK version still need a label or system-settings check; the RAM profile, firmware and CFW family are confirmed. Transport details and the PSPLink command gotchas are in [`transport-audit.md`](transport-audit.md).

## 2. Two consoles on one host

PSPLink uses the USB product ID from each console's `ms0:/PSP/GAME/PSPLINK/psplink.ini`. One bridge per ID, on a distinct base port:

```text
0x1CA -> base port 10000   # PSP Street / ARK-5
0x1C9 -> base port 11000   # PSP-1000 / ARK-4
```

Both bridges are currently running:

```bash
pspsh -p 10000 -e "pspver"   # Street
pspsh -p 11000 -e "pspver"   # PSP-1000
```

If a bridge is missing:

```bash
(cd <host0-root-street> && usbhostfs_pc -p 0x1CA -b 10000)
(cd <host0-root-psp1000> && usbhostfs_pc -p 0x1C9 -b 11000)
pspsh -p 10000
pspsh -p 11000
```

Rules:

- Each `usbhostfs_pc` working directory becomes that console's `host0:` root.
- Keep the two base-port ranges disjoint.
- Never kill `usbhostfs_pc` mid-transfer; close `pspsh` first.
- Do not use live `confset pid`; it has truncated `psplink.ini` in testing. Edit or copy the file and relaunch PSPLink.
- `pspsh -p` selects the base port, not the USB PID.

## 3. Role assignment

### Primary — PSP Street / ARK-5 / 64 MB / port 10000

Use for:

- the v1 reference baseline;
- protocol and trace v0;
- USB throughput and latency baseline;
- telemetry-rate and recorder-budget validation;
- CPU/GE analysis and graphics-lab comparisons;
- 333/166 MHz measurements.

### Compatibility — PSP-1000 / ARK-4 / 32 MB / port 11000

Use for:

- target-agent memory footprint and crash-path validation;
- low-memory profile: 128–256 KiB ring buffer instead of the 512 KiB default;
- 32 MB / 24 MB user-partition behavior;
- 222/111 MHz and 333 MHz comparisons;
- ARK-4 compatibility and regression checks.

Do **not** use it as the performance baseline; its free memory after PSPLink is already low.

### Vita — Phase 9 only

Use for the Phase 9 transport/privilege spike:

- VitaCompanion and USB transport;
- build/deploy path;
- target-agent privilege model;
- no v1 metric or benchmark commitment.

## 4. Implementation use

| Stage | Primary | Compatibility | Vita |
|---|---|---|---|
| Sprint 0 | Record identity, clocks, memory, ports; run hello world | Record identity, low free memory; run hello world | Record model/firmware/VitaCompanion; no v1 work |
| Sprint 1 | USB baseline matrix | Repeat key points; note 32 MB behavior | Not used |
| Phase 1 | Recorder and telemetry | Agent footprint; 128–256 KiB ring | Not used |
| Phase 2 | CPU profiler, sampling | Overhead and low-memory regression | Not used |
| Phase 3 | GE/timeline | Compatibility check | Not used |
| Phase 4 | Memory/VFPU/ME | 32 MB pool and fragmentation | Not used |
| Phase 5 | Graphics-lab baselines | Cross-check, not baseline | Not used |
| Phase 9 | Regression only | Regression only | Transport/privilege spike |

## 5. Measurement rules

- Every result names device, CFW, firmware, RAM profile, clock, USB port and build hash.
- Never compare PSP Street and PSP-1000 numbers without saying they are different devices.
- Do not generalize ARK-5 behavior to ARK-4 or vice versa.
- On the PSP-1000, check free memory before allocating the ring; fall back to 128–256 KiB and report the actual size.
- Record external power and clock on both; do not assume 333 MHz.
- The ARK-5 `power` temperature reading was invalid (`-2147483644`); do not use it as a thermal measurement.

## 6. Open items

- Exact PSP Street model/revision (`1002` reported) and PSP-1000 revision; confirm from the label or system information.
- Exact ARK-5 and ARK-4 versions; the module list confirms CFW family but not the release string.
- Vita model, firmware and VitaCompanion version; Phase 9.
- Whether the PSP-1000 free-memory headroom changes after unloading non-essential plugins.
- Whether 333 MHz is stable on the PSP-1000 under sustained measurement.

## 7. Current decision

**Leave both consoles as they are (2026-11-28).** No ARK-5 upgrade is planned for the PSP-1000.

- The PSP Street remains the ARK-5 primary baseline.
- The PSP-1000 remains the ARK-4 low-memory compatibility target.
- ARK-5 is currently a pre-release; upgrading the only ARK-4 device would remove compatibility coverage.
- Revisit only if:
  - ARK-4 compatibility is no longer needed;
  - ARK-5 leaves pre-release and matching CFW becomes a benchmark requirement;
  - a tested recovery path (DC10, Pandora or Baryon Sweeper) is ready.

The devices are not to be reflashed, reset or reconfigured as part of normal measurement work.

## 8. Links

- [`specs/target-runtime.md`](specs/target-runtime.md) — agent memory budget and low-memory fallback.
- [`specs/protocol.md`](specs/protocol.md) — session defaults and device identity.
- [`decisions/0013-telemetry-and-retention-budgets.md`](decisions/0013-telemetry-and-retention-budgets.md) — default ring buffer.
- [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) — hardware confirmation task.
- [`checkouts.md`](checkouts.md) — toolchain paths.
