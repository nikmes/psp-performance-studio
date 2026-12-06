# Sprint 33 — Vita toolchain, deploy and transport/privilege spike

> **Status:** Done · **Phase:** 9 · **Dates:** 2026-12-06
> **Previous:** Phase 8 · **Next:** Sprint 34 — device identity and capability negotiation

## Goal

Prove the Vita path end to end — build, package, install, run, write a file,
read it back from the host — and settle the two decisions every later sprint
depends on: **transport** and **privilege**.

## Readiness

- VitaSDK 15.2.0 at `/home/psp/toolchains/vitasdk`; `vita-elf-create`,
  `vita-make-fself`, `vita-pack-vpk`, `vita-makepkg` present; `SceNet` stubs
  installed.
- `cmake/toolchains/vita.cmake` and the `vita-debug`/`vita-release` presets
  configure the core; `target/vita/` currently contains only its README.
- The Vita is reachable over Wi-Fi: VitaCompanion's anonymous FTP answered on
  `192.168.0.109:1337` on 2026-12-06 and exposed `ux0:`, `ur0:` and `uma0:`.
  The address is DHCP-assigned; re-discover it each session.
- The Vita enumerates over USB as `PS-Vita`, serial `UDCD UVC`
  ([hardware.md](../hardware.md)). No PSPLink equivalent is assumed.
- `scripts/env-vita.sh` refuses to run with `PSPDEV` set; use a clean shell.

## How it will work

| Concern | Decision |
|---|---|
| Agent location | `target/vita/agent/` with its own `CMakeLists.txt`; no core changes; `core/` must not gain a Vita dependency |
| Language | C++20 for the agent so it can later reuse `core/protocol`; the Vita preset already builds the core |
| Packaging | VPK built by the SDK tools; installed through VitaShell or a documented file copy, then launched by the user |
| Data root | `ux0:data/pspstudio/` for agent output; `app0:` is read-only |
| Host access | the FTP path is the known-good baseline; a TCP path is measured as the alternative |
| Transport candidates | (a) FTP file channel via VitaCompanion (agent writes frames, host polls and downloads), (b) a TCP stream from a Vita server/client using `SceNet`, (c) USB UDCD as exposed by VitaCompanion |
| Transport metrics | setup time, 1 MiB throughput each way, small-message round-trip latency over 100 samples, and 20 consecutive runs without a lost file |
| Privilege | userland app versus taiHEN kernel plugin; the capabilities each can expose are listed before choosing |
| Identity | model, firmware, VitaCompanion version, IP/MAC, SDK commit; recorded in `docs/hardware.md` |
| Failure mode | a missing agent, wrong IP or closed port must produce a named error, never an empty success |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S33-01 | Hello agent, VPK and deploy | vita | M | Phase 8 | **Done** | `target/vita/agent` builds with the Vita preset, packs a VPK, runs on hardware, writes `ux0:data/pspstudio/hello.txt`; the host reads the exact content back over FTP |
| S33-02 | Transport comparison | vita | M | S33-01 | **Done** | all three candidates attempted or explicitly marked unavailable with a reason; the table carries setup, throughput, latency and the 20-run loss count; one candidate is chosen for telemetry and one for deploy |
| S33-03 | Privilege model and ADR | vita | S | S33-01 | **Done** | ADR-0021 (written in this sprint) records the chosen privilege level, what it can and cannot measure, and the security boundary |
| S33-04 | Identity and environment record | vita | S | S33-01 | **Done** | model, firmware, VitaCompanion version, IP/MAC, SDK commit and the exact deploy command recorded in `docs/hardware.md` and the sprint results |

## Out of scope

- Telemetry frames, protocol handshake or trace recording; Sprint 34+ owns them.
- Kernel hooks or system-wide profiling; the privilege decision may defer them.
- Benchmark adapters, GXM rendering and performance claims.
- Any change under `core/` for Vita.
- Packaging for distribution; this is a development deploy.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| DHCP moves the Vita | A run targets the wrong host | Discover the address each session and record it with the result | Known |
| ASCII mode corrupts a binary file over FTP | False CRC failures | Always transfer in binary; compare SHA-256 both sides | Known |
| VPK install needs a user action on the device | The spike stalls | Document the exact VitaShell steps; keep the hello agent small | Accepted |
| VitaCompanion's USB path is not a storage device | The USB candidate yields nothing | Record it as unavailable with the observed interface, do not force it | Planned |
| `PSPDEV` inherited in the shell | `env-vita.sh` refuses or the wrong compiler is used | Clean shell; verify `arm-vita-eabi-gcc` and the SDK path before building | Known |

## Verification

- Build: `source scripts/env-vita.sh` in a clean shell, configure the Vita
  preset, build the agent, pack the VPK.
- Device: install, launch, write the file; read it back and compare bytes.
- Transport: run the three-candidate table; repeat the chosen candidate's
  throughput and round-trip arms three times.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- `target/vita/agent/` source and `CMakeLists.txt`.
- VPK hash and the recorded deploy command.
- Transport table and raw probe output.
- ADR-0021 and the hardware identity block.

## Definition of Done

- [ ] Agent builds and runs on the Vita; file round-trip verified byte-for-byte.
- [ ] Transport chosen with numbers, or marked unavailable with evidence.
- [ ] Privilege model in an ADR, with capabilities listed.
- [ ] Identity recorded in `hardware.md`.
- [ ] `git status` clean; `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
