# ADR-0001: The measurement core must not depend on any GUI

> **Status:** Accepted · **Date:** 2026-11-24 · **Supersedes:** none

## Context

The original memo proposes a platform-independent C++ core consumed by native front ends, command-line tools and CI. It also proposes a production Windows UI built on Win32 and Direct2D, with Dear ImGui retained for prototyping. Those two goals are only compatible if the measurement engine has no UI dependency.

PSP performance work is also inherently automatable: captures must run unattended, benchmarks must gate CI, and traces must be analysable long after the device is disconnected. A core that requires a window server cannot do any of that.

## Decision

The PSP Studio Core is a standalone C++20 library. It contains all measurement, protocol, time, quality, recording, replay, symbol and benchmark logic. It must not include or link against:

- a window system or UI toolkit;
- Direct2D, DirectWrite, DirectComposition, Win32 user32/gdi32;
- Qt, AppKit, or Dear ImGui;
- a front end's configuration or persistence format.

Front ends consume the core through its API. The CLI and CI use the same API.

## Consequences

Easier:

- headless capture, replay and benchmarking;
- CI without a display;
- multiple front ends sharing one engine;
- testing the engine with synthetic and recorded sources.

Harder:

- UI conveniences cannot leak into measurement code;
- every front-end feature needs an API, not a shortcut;
- build files must enforce the dependency direction.

Enforcement:

- The core target has no platform UI dependencies in its build definition.
- A layering check fails if a core source includes a platform UI header.
- Code review rejects measurement logic in `platform/`.
- `tools/cli` and CI exercise the core without a GUI on every change.

## Alternatives considered

- **ImGui-first monolith.** Fastest to a demo, but couples measurement to a render loop and makes unattended CI and native UI evolution harder.
- **Measurement inside each front end.** Duplicates semantics and guarantees divergence between the Windows UI and CLI.
- **Separate engines per platform.** Rejected: three implementations of the same metric cannot stay comparable.

## Links

- [`../architecture.md`](../architecture.md)
- [`../phases.md`](../phases.md) — Phase 0 builds the headless skeleton first.
- [`0003-windows-first-native-ui.md`](0003-windows-first-native-ui.md)
