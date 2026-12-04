# ADR-0020: UI order — model and reference front end before the Win32 shell

> **Status:** Accepted · **Date:** 2026-12-04 · **Amends:** [ADR-0003](0003-windows-first-native-ui.md)

## Context

ADR-0003 makes native Win32 + Direct2D + DirectWrite the production UI and puts
Linux and macOS front ends in Phase 7. Phase 6's planned first sprint was a
Win32 shell.

This machine is Linux with no display server and no Qt installed. A Win32
application cannot be built, launched or verified here. Writing Phase 6 as six
Win32 sprints would produce six documents that cannot be executed or reviewed,
and a phase gate that nobody can run — the opposite of every phase so far, where
each claim was measured on hardware.

The core is C++20 and headless. Most of a UI is not a window: it is a
presentation model, provenance rules, state machines, and widget geometry. All
of that is testable without a toolkit, and it is the part the windows will
consume unchanged.

## Decision

1. **The presentation model is part of the core**, toolkit-free, under
   `core/ui/Presentation`. It owns: snapshots, provenance and staleness states,
   formatting, and the geometry of instrument widgets.
2. **A parity harness comes before any window.** It compares what a view would
   show against the CLI output for the same file, so "the UI computes nothing"
   becomes a test rather than a review promise.
3. **The Phase 6 reference front end is Qt 6**, run with the **offscreen
   platform** for automated snapshots, and with a headless compositor when a
   human wants to look at it. Qt is already the documented Linux stack
   ([ADR-0006](0006-dual-target-and-toolchains.md)).
4. **The Win32 + Direct2D shell moves to Phase 7**, to be built when a Windows
   environment exists to build, run and snapshot it.
5. **Windows remains the v1 production target.** ADR-0003's intent is unchanged;
   only the order changes, because a shell that cannot be exercised cannot be
   declared done.
6. The Phase 6 gate is met by the model, the parity harness, deterministic
   widget rendering and the Qt reference front end. Win32-specific gate items
   (DirectWrite text, UI Automation, DirectComposition) move with the shell to
   Phase 7.

## Why not the alternatives

| Alternative | Why rejected |
|---|---|
| Write Win32 sprints that cannot be run here | Six unexecutable documents and a gate nobody can verify |
| Cross-compile Win32 with MinGW and "test" from Linux | Windows UI Automation, Direct2D composition and DPI behaviour cannot be verified under Wine to the standard the other phases hold |
| Build the UI in Dear ImGui | Documented as a prototyping tool; production UI is native |
| Wait for a Windows machine before any UI work | The model, provenance and widgets — the expensive, error-prone half — need no window |

## Consequences

- Phase 6 is six sprints: model and parity, widgets, shell with Overview/CPU,
  GE/timeline, memory/USB/recorder, benchmarks/console/accessibility/gate.
- Qt 6 is a prerequisite from Sprint 20 onward. Until it is installed, those
  sprints are **Blocked**, not "in progress".
- Widget rendering is verified as SVG and text before any toolkit is involved;
  the same geometry later draws through Qt and, eventually, Direct2D.
- The production shell lands in Phase 7 with its own gate items, and the UI
  model is already proven by then.

## Evidence

- `which qmake6` and `pkg-config --modversion Qt6Widgets`: nothing; `DISPLAY` and
  `WAYLAND_DISPLAY`: unset; `weston` present.
- Every measurement since Phase 1 came from a real console; a UI gate without a
  runnable environment would break that record.

## Links

- [ADR-0003 Windows-first native UI](0003-windows-first-native-ui.md)
- [UI direction](../ui.md)
- [Phase 6](../sprints/phase-6.md)
