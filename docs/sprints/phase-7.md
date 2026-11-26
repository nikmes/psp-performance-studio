# Phase 7 — Platforms and extensions

> **Status:** Planned · **Indicative sprints:** 23–26 · **Phase definition:** [Phases](../phases.md)

Broaden without forking the engine.

## Sprint sequence

Sprints are planned after the Phase 6 review. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 23 | Stable C ABI or documented service boundary | Planned |
| 24 | Linux Qt 6 front end | Planned |
| 25 | Plugin/extension API and Remote Screen under USB QoS | Planned |
| 26 | macOS front end, installer, release process and Phase 7 gate | Planned |

## Phase gate

A second front end consumes the core without duplicating measurement code, the ABI/versioning policy is tested, Remote Screen cannot starve control or telemetry, and release artifacts are reproducible.

## Links

- [Sprint process](README.md)
- [Phase 6](phase-6.md)
- [Architecture](../architecture.md)
- [USB QoS](../decisions/0005-usb-link-qos.md)
