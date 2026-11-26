# UI and Experience Direction

> **Status:** Proposed · **Last updated:** 2026-11-24

This document carries the navigation, visual identity and interaction direction from the original memo into the maintained documentation. It is not a finished design system. The UI is a consumer of the core and must not measure anything itself.

## 1. Role of the UI

- Render snapshots and analysis provided by the core.
- Never decode protocol frames, compute statistics or assign provenance.
- Make recording, replay and capture state unmistakable.
- Keep one shared time cursor across every view.
- Make uncertainty visible instead of hiding it.

## 2. Navigation

| Destination | Functionality |
|---|---|
| Overview | Live system health, connection, recording state, headline metrics |
| CPU | Allegrex utilization, threads, function hotpaths |
| Graphics Engine | Draw calls, GE lists, synchronization, frame timing |
| VFPU | Vector and matrix workloads |
| Media Engine | Coprocessor workloads and communication |
| Memory | Main RAM pools, GE eDRAM, ME eDRAM, allocations, fragmentation |
| Cache | Instruction/data cache metrics where a validated method exists |
| USBHostFS | Bandwidth, latency and transfer queues |
| Processes & Modules | Loaded PRX modules and threads |
| Frame Debugger | GE command and rendering inspection |
| Flight Recorder | Continuous recording, triggers, replay transport |
| Benchmarks | Scenario runs, environment, statistics, baselines |
| Remote Screen | RemoteJoy integration |
| PSPLink Console | Remote commands and debugging |
| System Information | Hardware, firmware, clock and device identity |

Navigation is organized by hardware subsystem, not by implementation module. A destination may be disabled with an explanation when its data source is unavailable.

**V1 boundary:** the production Windows UI does not include Remote Screen, the plugin/extension surface or Linux/macOS front ends. Those are Phase 7; the destinations remain in the navigation design for that later scope.

## 3. Layout

```text
┌──────────────────────────────────────────────────────────────┐
│ PSP PERFORMANCE STUDIO        device · link · clock · REC     │  status bar
├──────────────┬───────────────────────────────────────────────┤
│ Overview     │                                               │
│ CPU          │              active view                      │
│ Graphics     │                                               │
│ VFPU         │   graphs, tables, timelines, capture controls  │
│ Memory       │                                               │
│ USB          │                                               │
│ Recorder     │                                               │
│ Benchmarks   │                                               │
│ ...          │                                               │
├──────────────┴───────────────────────────────────────────────┤
│ shared time cursor · window · zoom · play/pause · follow live │  transport
└──────────────────────────────────────────────────────────────┘
```

- The status bar always shows connection, device, clock and recording state.
- The transport bar owns the shared time cursor; selecting a moment highlights it in every view.
- The navigation rail never hides a destination silently; unavailable destinations show why.

## 4. Interface states

| State | Meaning | Required treatment |
|---|---|---|
| Connecting | Handshake or reconnect in progress | Progress and retry, no stale data presented as live |
| Live | Streaming, not recording | Clear "live" indicator |
| Recording | Writing a trace | Elapsed time, buffer/drop counters, stop control |
| Replaying | Reading a trace | Source file, time range, return-to-live control |
| Disconnected | Link lost | Preserve last data as stale, state the time of loss |
| Stale | Data older than its expected rate | Mark the view; do not animate it as if current |
| Unavailable | No valid measurement for this metric | Explain, never render zero |

## 5. Instrument widgets

The widget set is implemented as reusable Direct2D widgets.

| Widget | Use | Rules |
|---|---|---|
| LED meter | Utilization, load, queue depth | Show value, unit and provenance; segments must not imply precision the data lacks |
| Dot-matrix readout | Numeric headline values | Monospace, fixed-width, shows estimated/synthetic markers |
| Oscilloscope graph | Time series | Min/max decimation per pixel; shared cursor; gaps drawn as gaps |
| Memory map | RAM and eDRAM regions | Distinguish main RAM pools, reserved/volatile regions, GE eDRAM and ME eDRAM; hover reveals owner |
| Timeline | CPU/GE/USB events | One clock; zoomable; correlation markers |
| Table | Hotpaths, modules, allocations | Sortable, keyboard-navigable, export with provenance |

## 6. Visual identity

Adopt the retro instrumentation aesthetic without directly copying TMOG. The proposed instrument panel uses a dark background, cyan digital headers, colored segmented LED meters and a recording status bar.

- Dark instrument-panel background; cyan digital headers; segmented meters and oscilloscope traces.
- The theme applies to digital readouts, graph traces, grid lines and segmented meters.
- Palette: cyan `#00DDFF`, phosphor `#39FF65`, amber `#FFB000`, white `#EEEEEE`, purple `#CF62FF`, red `#FF4949`.
- Monospace typography for numeric readouts; a legible UI face for labels.
- Minimal motion. Animation must never imply data freshness that does not exist.
- Color is never the only signal: pair it with text, shape or position.
- The palette is a starting point; contrast and accessibility take precedence over exact hues.

### Original instrument panel mock-up

```text
PSP PERFORMANCE STUDIO
ALLEGREX SYSTEM MONITOR                         333 MHz

 CPU     GE      VFPU    ME      RAM     VRAM    USB
 67%     81%     34%     12%     46%     71%     23%

 FRAME TIME          RENDER FPS          USB TX
 8.34 ms             119.9               2.41 MiB/s

 PSP-3000 connected                 REC 00:12:48.02
```

*All displayed measurements are synthetic, not measured hardware results.* The figures are illustrative only; they are not expected device readings and must never be reproduced as measured data.

The earlier interactive preview showed a 333.00 MHz clock and a synthetic CPU load of 67.5%. That preview is historical design material, not a measurement source.

## 7. Provenance and state rendering

| Provenance | Rendering rule |
|---|---|
| Measured | Normal readout |
| Derived | Normal readout, with the formula available on demand |
| Estimated | Visible marker plus an explanation of the method |
| Synthetic | Persistent synthetic badge, including in exports and screenshots |
| Unavailable | Explicit unavailable state with the reason |
| Stale | Last value plus age; no live animation |

The UI must never upgrade provenance. If the core says estimated, the UI says estimated.

## 8. Accessibility

- Keyboard-first operation for every primary task.
- Visible focus order that follows the navigation and the shared cursor.
- Windows UI Automation providers for the main views and widgets, or standard controls where they fit.
- High-DPI support at 100–200% without clipped readouts.
- Contrast checked for all palette combinations used for text and status.
- No meaning carried by color alone.
- Reduced-motion setting.

Accessibility is an exit criterion for Phase 6, not a later polish pass.

## 9. Performance constraints

- The UI consumes snapshots at display cadence; it never processes every sample.
- Graphs decimate with min/max per pixel and preserve gaps.
- No measurement, symbolization or file parsing on the UI thread.
- A slow view must not stall recording or the USB reader.
- Replay controls must remain responsive while a large trace is indexed.

## 10. Open UI questions

- Which views can use standard Win32 controls, and which require custom Direct2D widgets?
- Is docking or multi-window needed, or is a single-window workspace sufficient?
- What is the minimum window size and minimum readable meter density?
- Which labels need localization, and does the monospace readout constrain it?
- How should multiple connected devices be represented?
- What is the exact trace-navigation model: scrub, bookmarks, or both?
