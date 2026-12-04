# Phase 7 — Platforms and extensions

> **Status:** Next · **Indicative sprints:** 24–27 · **Phase definition:** [Phases](../phases.md)

Broaden without forking the engine.

## Sprint sequence

Sprints are planned after the Phase 6 review. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 24 | Win32 + Direct2D shell with DirectWrite, DirectComposition and UI Automation, consuming the Phase 6 model | Planned |
| 25 | Stable C ABI and Linux/macOS production front ends | Planned |
| 26 | Plugin/extension API and Remote Screen under USB QoS | Planned |
| 27 | Installer, release process and Phase 7 gate | Planned |

## Phase gate

A second front end consumes the core without duplicating measurement code, the ABI/versioning policy is tested, Remote Screen cannot starve control or telemetry, and release artifacts are reproducible.

## Links

- [Sprint process](README.md)
- [Phase 6](phase-6.md)
- [Architecture](../architecture.md)
- [USB QoS](../decisions/0005-usb-link-qos.md)
