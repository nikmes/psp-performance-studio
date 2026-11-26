# ADR-0003: Windows-first native UI with a portable core

> **Status:** Proposed · **Date:** 2026-11-24 · **Supersedes:** none

## Context

The memo compares Dear ImGui with Win32 + Direct2D and prefers the native stack for the production Windows application. It frames the choice as an internal engineering tool versus a polished, permanent development environment for the PSP community. It also targets Linux (Qt 6) and macOS (Swift/AppKit) "eventually".

Three native front ends are three implementations of the same screens. The comparison table also omits Qt, which is already the proposed Linux toolkit, and it treats "native Windows controls" as a benefit even though a Direct2D widget layer replaces those controls and their accessibility support.

The project has no code yet. The immediate need is a decision that keeps focus without closing the door.

## Original qualitative comparison

The memo compared the two options feature by feature. These are qualitative judgments, not measured results; they are retained so the original reasoning is not lost.

| Feature | Dear ImGui | Win32 + Direct2D |
|---|---|---|
| Development speed | Excellent | Moderate |
| Professional desktop appearance | Good with customization | Excellent |
| Custom LED instruments | Excellent | Excellent |
| Vector graphics | Supported through primitives | Native |
| Typography | Good | Excellent with DirectWrite |
| Accessibility | Limited by default | Strong potential |
| Native Windows controls | No | Yes |
| Docking | Built-in | Custom |
| Real-time timelines | Excellent | Excellent |
| High-DPI rendering | Supported | Native support |
| Cross-platform portability | Excellent | Windows only |
| Long-term product suitability | High | Very high |

The comparison omits Qt, which is already the proposed Linux toolkit; see the alternatives below. "Accessibility: strong potential" is not the same as delivered accessibility, and a custom Direct2D widget layer must implement its own UI Automation support.

## Decision

- The first production front end is **Windows-native**: Win32, Direct2D 1.1, DirectWrite and DirectComposition.
- The core is portable C++20 from the first commit.
- Linux Qt 6 and macOS Swift/AppKit front ends are deferred until the Windows front end has proven the core API.
- Non-C++ front ends consume a versioned C ABI or a documented service boundary, not C++ internals.
- Dear ImGui remains for internal diagnostics, experiments and rapid prototyping; it is not the production UI.
- The decision is revisited after Phase 6, using measured cost and user feedback rather than preference.

## Consequences

Easier:

- one production UI to finish, with native text, composition and platform integration;
- a stronger instrument-panel identity than a toolkit default;
- clear focus for the first release.

Harder:

- accessibility is built, not inherited: UI Automation providers, focus order, keyboard operation and screen-reader semantics are project work;
- Linux/macOS users wait longer;
- the core API must be stable before a second front end starts, or the second front end will expose its gaps;
- the "native controls" benefit only materializes if standard controls are actually used; a fully custom Direct2D UI must reproduce their accessibility behaviour.

Enforcement:

- The Windows UI contains no measurement code (see [ADR-0001](0001-core-gui-separation.md)).
- UI Automation and keyboard coverage are exit criteria for Phase 6, not follow-ups.
- No second front end starts before the Phase 6 review.

## Alternatives considered

- **Qt 6 on all platforms.** One UI codebase, fastest multi-platform path, but a less native Windows result and a heavy dependency. Revisit if multi-platform demand outranks Windows polish.
- **Dear ImGui in production.** Fast to build, but weak accessibility, non-native controls and a tool-like appearance; better kept for diagnostics.
- **Web UI in a native shell.** Cross-platform rendering, but adds a browser runtime, IPC and a different performance model for real-time graphs.
- **Three native UIs from day one.** Rejected as three times the UI cost before the core is proven.

## Links

- [`../architecture.md`](../architecture.md)
- [`../vision.md`](../vision.md)
- [`../open-questions.md`](../open-questions.md)
