# Phase 7 — Platforms and extensions

> **Status:** In progress — Sprint 25 blocked on a Windows environment · **Indicative sprints:** 24–27 · **Phase definition:** [Phases](../phases.md)

Broaden without forking the engine.

## Sprint sequence

Sprints are planned after the Phase 6 review. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 24 | [Live transport in the reference UI](sprint-24-live-transport-ui.md) | **Done** |
| 25 | Win32 + Direct2D shell with DirectWrite, DirectComposition and UI Automation, consuming the Phase 6 model | **Blocked — needs Windows** |
| 26 | Stable C ABI and Linux/macOS production front ends | Planned |
| 27 | Plugin/extension API, Remote Screen, installer, release and Phase 7 gate | Planned |

## Phase gate

A second front end consumes the core without duplicating measurement code, the ABI/versioning policy is tested, Remote Screen cannot starve control or telemetry, and release artifacts are reproducible.

## Links

- [Sprint process](README.md)
- [Phase 6](phase-6.md)
- [Architecture](../architecture.md)
- [USB QoS](../decisions/0005-usb-link-qos.md)
