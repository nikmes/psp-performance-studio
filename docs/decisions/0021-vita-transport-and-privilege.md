# ADR-0021: Vita transport and privilege model

> **Status:** Accepted · **Date:** 2026-12-06 · **Phase:** 9 · **Sprint:** 33

## Context

Phase 9 needs a way to move telemetry off the Vita and a privilege level for
the target agent. The Vita has no PSPLink: VitaCompanion provides FTP (port
1337) and a command channel (port 1338, `promote`, `launch`, `quit`, `screen`,
`press`, …), and enumerates over USB as `UDCD UVC`.

The device is model `0x00010000`, firmware 3.70, VitaCompanion 1.11. A userland
agent was built, installed with `promote`, launched with `launch`, and wrote
files under `ux0:/data/pspstudio/` that the host read back.

## Decision

1. **Privilege: userland.** The target agent runs as a normal Vita application.
   It may write `ux0:/data/pspstudio/` and use userland APIs. It does not
   require taiHEN, a kernel plugin, or system-wide hooks.
2. **Deploy/control: VitaCompanion command channel (TCP 1338).** A VPK is
   extracted to `ux0:/data/<name>/`, promoted with `promote` and launched with
   `launch`. This removes the manual VitaShell step from the loop.
3. **Telemetry transport: FTP file channel (TCP 1337).** The agent writes frames
   under `ux0:/data/pspstudio/`; the host polls and downloads them. This mirrors
   the PSP file channel and the core's directory-watching `LiveSession`.
4. **TCP data path and USB UDCD** are not selected now. The command channel is
   not a frame transport; UDCD is not mass storage. They are revisited only if
   FTP latency or throughput blocks Sprint 35.
5. **Device type 2** and the identity fields from `HELLO_ACK` are recorded in
   traces and manifests; no cross-target metric comparison.

## Consequences

Easier:

- no kernel development or signing for the first Vita backend;
- one tool (VitaCompanion) covers deploy, launch and file access;
- the same host polling model as the PSP file channel.

Harder:

- no kernel-only metrics (system-wide hooks, raw counters) in Phase 9 v1;
- FTP latency (median 135 ms) bounds live freshness; recorded or batched
  telemetry is the safe default;
- the command channel's stability is a dependency; a failed `promote` or
  `launch` must be a named error.

## Evidence

[`2026-12-06-vita-toolchain.md`](../measurements/2026-12-06-vita-toolchain.md):
build, promote, launch, read-back, identity, and the three-way transport table.
