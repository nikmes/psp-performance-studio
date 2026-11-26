# PSP Performance Studio — Native UI and Revised Architecture Inspired by TMOG

> **Status:** Original design memo, retained for rationale. The maintained, structured documentation lives under [`docs/`](docs/README.md); start with the [documentation memory map](docs/memory-map.md). Where this memo and an accepted decision under [`docs/decisions/`](docs/decisions/README.md) disagree, the decision wins.

This reinforces an architectural decision worth considering for **PSP Performance Studio**: rather than committing the entire application to Dear ImGui, we could follow TMOG's separation between the measurement engine and the presentation layer.

It also gives us the opportunity to support Windows, Linux and macOS eventually, without rewriting the profiler itself.

## 1. Revised architecture inspired by TMOG

```mermaid
flowchart TD
    W["Windows: Win32 / Direct2D"] --> API
    L["Linux: Qt 6"] --> API
    M["macOS: Swift / AppKit"] --> API
    API["Platform-independent C++20 API"] --> CORE
    subgraph CORE[PSP Studio Core]
        T[Telemetry]
        C[CPU profiler]
        G[GE analyzer]
        U[USB transport]
        F[Flight recorder]
        B[Benchmarks]
    end
    CORE --> LINK["PSPLink Next / USBHostFS Next"]
    LINK --> PSP[Physical PSP hardware]
```

The shared C++20 core would be usable independently of any GUI, including through command-line tools and automated CI benchmarking.

## 2. Should we reconsider Dear ImGui?

Yes. It depends on whether we want an internal engineering tool or a polished, permanent development environment for the PSP community.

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

Given the scope of our project, I would seriously consider **Win32 + Direct2D + DirectWrite + DirectComposition** for the production Windows application.

We could still use Dear ImGui for internal diagnostic tools, experimental profilers and rapid prototyping.

## 3. PSP Performance Studio navigation

Adapting TMOG's organization to our PSP development requirements:

| Navigation destination | Functionality |
|---|---|
| Overview | Live system health and performance |
| CPU | Allegrex profiling, threads, function hotpaths |
| Graphics Engine | Draw calls, GE lists, synchronization |
| VFPU | Vector and matrix workloads |
| Media Engine | Coprocessor workloads and communication |
| Memory | RAM, VRAM, allocations and fragmentation |
| Cache | Instruction/data cache metrics where available |
| USBHostFS | Bandwidth, latency and transfer queues |
| Processes & Modules | Loaded PRX modules and threads |
| Frame Debugger | GE command and rendering inspection |
| Flight Recorder | Continuous performance recording |
| Benchmarks | Cross-library performance comparisons |
| Remote Screen | RemoteJoy integration |
| PSPLink Console | Remote commands and debugging |
| System Information | Hardware, firmware and clock information |

## 4. Visual identity

Adopt the retro instrumentation aesthetic without directly copying TMOG.

The proposed instrument panel uses a dark background, cyan digital headers, colored segmented LED meters, and a recording status bar.

```text
PSP PERFORMANCE STUDIO
ALLEGREX SYSTEM MONITOR                         333 MHz

 CPU     GE      VFPU    ME      RAM     VRAM    USB
 67%     81%     34%     12%     46%     71%     23%

 FRAME TIME          RENDER FPS          USB TX
 8.34 ms             119.9               2.41 MiB/s

 PSP-3000 connected                 REC 00:12:48.02
```

*All displayed measurements are synthetic, not measured hardware results.*

These would be reusable Direct2D widgets, including LED meters, dot-matrix displays, oscilloscope-style graphs, memory maps and scrolling timelines.

We should only display utilization percentages for hardware components where we have a validated measurement or clearly identified estimate.

## 5. Themes

The instrument theme preview supports the following colors:

| Theme | Color |
|---|---|
| Cyan | `#00DDFF` |
| Phosphor | `#39FF65` |
| Amber | `#FFB000` |
| White | `#EEEEEE` |
| Purple | `#CF62FF` |
| Red | `#FF4949` |

The selected theme applies to digital readouts, graph traces, grid lines and segmented meters against a dark background. The original interactive preview showed a 333.00 MHz clock and a synthetic CPU load of 67.5%.

## 6. Flight Recorder — particularly valuable for PSP development

This is one of TMOG's features that I would definitely adopt.

Our Flight Recorder could continuously capture PSP telemetry into a rolling buffer on the Windows PC.

When a performance problem occurs, we could go back in time and investigate:

- Sudden frame-rate drops.
- GE synchronization stalls.
- Vertex arena exhaustion.
- Cache writeback spikes.
- Memory fragmentation.
- USB transfer contention.
- Texture upload stalls.
- Unexpected thread scheduling.
- Excessive render-state changes.
- Performance regressions after SDK modifications.

We could also automatically preserve a recording when a benchmark crosses a configured frame-time threshold or when the PSP application crashes.

Because the data is streamed to Windows, we would not need to reserve large amounts of PSP memory for historical recordings.

## 7. Proposed source-code organization

```text
psp-performance-studio/
├── core/
│   ├── telemetry/
│   ├── transport/
│   ├── protocol/
│   ├── profiler/
│   ├── ge/
│   ├── vfpu/
│   ├── memory/
│   ├── symbols/
│   ├── recorder/
│   └── benchmarks/
├── platform/
│   ├── windows/
│   │   ├── win32/
│   │   ├── direct2d/
│   │   ├── directwrite/
│   │   ├── composition/
│   │   └── widgets/
│   ├── linux/
│   └── macos/
├── target/
│   ├── pspprofiler/
│   └── psplink-extensions/
├── tools/
│   ├── cli/
│   ├── usbmark/
│   └── trace-analyzer/
├── third_party/
├── tests/
└── docs/
```

## 8. Recommended Windows technology stack

| Component | Technology |
|---|---|
| Core language | C++20/23 |
| Native GUI | Win32 |
| Graphics | Direct2D 1.1 |
| Typography | DirectWrite |
| Composition | DirectComposition |
| Graphics device | Direct3D 11 / DXGI |
| USB | WinUSB / libusb |
| Accessibility | Windows UI Automation |
| Custom widgets | PSP Studio UI |
| Recording | Binary trace format |
| Compression | Zstandard |
| Database | SQLite |
| Symbol processing | ELF / DWARF |
| Build system | CMake |
| Development environment | Visual Studio |
| GUI prototyping | Dear ImGui / ImPlot |

## 9. The complete ecosystem

I would now organize our development initiative into six interconnected projects:

| Project | Responsibility |
|---|---|
| **PSPSDK** | Modernized SDK and hardware access |
| **../raylib-psp** | High-performance graphics and game development |
| **PSPLink Next** | USB communication and remote debugging |
| **PSPProfiler** | On-device performance instrumentation |
| **PSP-GPLab** | Graphics and hardware benchmarks |
| **PSP Performance Studio** | Unified desktop development environment |

**My preference would now be to adopt TMOG's native UI architecture for the production application**, while retaining Dear ImGui for rapid prototyping.

The important architectural principle is that the profiler core must never depend on the GUI. This allows us to start improving USBHostFS, instrumenting PSPSDK and benchmarking the graphics libraries immediately, while independently developing a professional Windows interface.

Ultimately, we could build something the PSP homebrew community has never had: a unified native development environment combining hardware monitoring, CPU profiling, graphics debugging, USB diagnostics, remote execution and reproducible performance benchmarking.
