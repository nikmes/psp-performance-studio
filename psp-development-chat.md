# PSP development — conversation export

> Reconstructed conversation in chronological order, covering all substantive turns. This is a Markdown adaptation, not a byte-for-byte transcript: lengthy visual widgets, repeated tables and some prose are condensed; interactive controls are represented as static text or Mermaid. Historical claims and links are preserved as discussion material, not newly verified results. All simulated measurements are illustrative.

## 1. Graphics libraries and performance research

**User:** which 3D/2D libraries are best known for their oerformance and for really pushing the psp from what is on github developed for the psp home rew community?

**Assistant:** For the PSP homebrew ecosystem, there are several genuinely interesting graphics libraries and engines on GitHub. Some are historically well established, while others are particularly interesting because of how they exploit the PSP's Graphics Engine (GE), VFPU, VRAM and Allegrex CPU.

For PSPSDK and raylib4PSP development, do not limit research to graphics libraries. Game engines, emulator renderers and highly optimized ports are also valuable sources. There is no comprehensive standardized benchmark establishing which PSP library is fastest overall.

| Library / engine | Focus | Research priority |
|---|---|---|
| OSLib MODv2 | Hardware-accelerated 2D | Very high |
| M3D | Complete 2D/3D game engine | Very high |
| AMGLib-Plus | Native 3D graphics | Very high |
| openTRI | PSP-native game engine | Very high |
| PSPGL | OpenGL implementation | Very high |
| libGU / libGUM | Low-level hardware access | Essential |
| ya2d | Lightweight 2D rendering | High |
| JGE++ | Hardware-accelerated 2D | High |
| PSP-Forge | Native micro-engine | Experimental |
| intraFont | Text rendering | Specialized |
| LTE Game Engine | Irrlicht-based 3D | Medium |
| Tilengine-PSP | Retro graphics and tilemaps | Medium |

### Library research

**OSLib MODv2:** The community [BunnyMark benchmark](https://github.com/antim0118/bunnyMark-psp) was cited as ranking OSLib MODv2, SDL2, LuaPlayer Euphoria v8, Phoenix Game Engine, LuaPlayerYT, ONElua, GameMaker 8.1, Lua Player Plus and Godot 2.1 in that order. This is not an exhaustive benchmark. Investigate sprite slicing, swizzling, VRAM allocation, blending, submission overhead and texture caching.

**[openTRI](https://github.com/albe/openTri):** Native 2D/3D rendering, VRAM manager, object heap allocator, VFPU memcpy and math, asynchronous buffered Memory Stick reading, decompression, particles and video textures.

**[M3D](https://github.com/mills32/M3D-for-PlayStation-Portable):** Combines modified AMGLib, OSLib, openTRI particles and Bullet 2.82. Investigate models, physics, particles and scene management. Review GPL-2.0 and component licenses before incorporating code.

**[AMGLib-Plus](https://github.com/joneqdaniel/AMGLib-Plus):** Compare hardware transformations, model/material submission, lighting, texture management, vertex memory and render-state changes.

**[PSPGL](https://www.psdevwiki.com/psp/index.php/PspGL):** Native vertex formats, DMA-compatible vertex pointers, internal display-list management, GE command generation, list recycling, synchronization, dirty-state tracking and texture residency. An optimized abstraction can outperform a poorly implemented native renderer.

**[PSP-Forge](https://github.com/Hauntlight/psp-forge):** Documented goals include zero per-frame allocations, indexed 16-bit meshes, frustum culling, VFPU matrices, CLUT4/8 textures, batching, tilemaps, skeletal animation, render-to-texture, collision and scene lifecycle. AI-developed; performance claims need real-hardware validation.

### Projects that push PSP hardware

- [Star Fox 64 PSP](https://github.com/TheMrIron2/sf64-psp): developer-reported VFPU matrix multiplication speedup of 8.8x and scene speedup of 2.4x (112.5 ms to 46.6 ms). Audit raymath as well as rendering.
- DaedalusX64: N64 graphics translation, VFPU, Media Engine, memory management.
- [ioQuake3-PSP](https://github.com/Mayo1970/ioQuake3-PSP), [NZ:P / vril-engine](https://github.com/nzp-team/vril-engine), ADQuake / dQuakePlus: complex scenes, BSP, visibility and lighting.
- [pspla](https://github.com/Jayanky/pspla): VFPU vectors, matrices, quaternions.
- [intraFont](https://github.com/tpimh/intraFont): glyph caching.
- [PSP Survival Guide](https://github.com/TheMrIron2/psp-survival-guide): hardware performance research.
- [Box3D-PSP](https://github.com/Saymond/box3d-psp): VFPU-accelerated 3D physics research.

| raylib subsystem | Reference candidates |
|---|---|
| rlgl | PSPGL, openTRI, libGU |
| rshapes | OSLib, gLib2D, ya2d |
| rtextures | OSLib, openTRI, DaedalusX64 |
| rmodels | AMGLib, M3D, Star Fox 64 |
| raymath | pspla, openTRI VMath |
| rtext | intraFont |
| raudio | DaedalusX64, Media Engine |
| Tilemaps | PSP-Forge, Tilengine |
| Physics | Box2D, Chipmunk, Bullet, Box3D-PSP |
| Memory | openTRI, PSPGL, DaedalusX64 |
| Scenes / particles | Quake / openTRI |

Prioritize VFPU raymath, GE skinning, persistent mesh buffers, GU_SPRITES, compact 16-bit vertices, redundant command elimination, indexed batching, CPU/GE overlap, CLUT textures, VRAM residency, reusable lists, Media Engine, VFPU copying, asynchronous streaming, bounding-box testing and post-processing.

Our double-buffered 512 KiB vertex arenas are a starting point. Investigate three paths: dynamic transient arenas, persistent GPU-readable meshes, and specialized native GE paths for sprites/skinning/primitives.

Benchmark BunnyMark, TriangleMark, DrawCallMark, FillRateMark, TextureMark, TilemapMark, SkinningMark, MatrixMark, ParticleMark, SceneMark, MemoryMark and OverlapMark on physical PSP models at 222/333 MHz. Start source audits with openTRI, PSPGL, OSLib MODv2, DaedalusX64, Star Fox 64 and M3D. The objective is to identify the best techniques and prove them, not combine all libraries indiscriminately.

## 2. PSP Graphics Performance Lab

**User:** nice approach! what about clone localy all those projects building them and create an initial benchmarking swite that runs on all of them and we meassure performance and detect via rendering hotpaths what boosts/adds performance i crease?

**Assistant:** Establish **PSP Graphics Performance Lab (PSP-GPLab)**, a separate research repository. Discover why a library is faster, under which workloads and whether our own implementation can exceed it.

```text
psp-graphics-lab/
  CMakeLists.txt
  third_party/  # pinned upstream libraries, SDK and engines
  adapters/
  benchmarks/{2d,3d,ge,vfpu,memory,synchronization}/
  instrumentation/
  experiments/
  assets/
  patches/
  tools/
  results/
  reports/
  docs/
```

Pin commits; record licenses, compiler flags, dependencies and build status. Preserve upstream implementations and maintain compatibility fixes separately. Benchmark native GU, raylib4PSP, PSPGL, OSLib, openTRI, AMGLib, M3D, ya2d, gLib2D, SDL2 and PSP-Forge through adapters. Use intraFont and pspla in specialized tests, and DaedalusX64, Star Fox and Quake as real-world references.

```bash
./tools/lab clone --all
./tools/lab build --all
./tools/lab verify --all
./tools/lab package --all
./tools/lab report
```

Each backend should compile to its own EBOOT. Provide equivalent-workload and best-native-implementation tests, without preventing native batching.

```c
typedef struct BenchBackend {
    const char *name;
    bool (*init)(const BenchConfig *config);
    void (*shutdown)(void);
    void (*begin_frame)(void);
    void (*end_frame)(void);
    void (*synchronize)(void);
    void (*draw_sprite)(const BenchSprite *sprite);
    void (*draw_mesh)(const BenchMesh *mesh);
    void (*get_stats)(BenchStats *stats);
} BenchBackend;
```

### Initial benchmark suite

| ID | Benchmark | Primary bottleneck |
|---|---|---|
| B01 | Empty frame | Framework overhead |
| B02 | Framebuffer clear | VRAM throughput |
| B03 | Untextured sprites | Vertex submission |
| B04 | Textured sprites | Texture sampling |
| B05 | Batched sprites | Batching efficiency |
| B06 | Rotated sprites | CPU/GE transformations |
| B07 | Alpha-blended sprites | Fill rate |
| B08 | Sprite texture switching | State changes |
| B09 | Tilemaps | Geometry throughput |
| B10 | Text | Glyph processing |
| B11 | Particles | Dynamic geometry |
| B12 | Individual triangles | Draw overhead |
| B13 | Batched triangles | GE throughput |
| B14 | Indexed meshes | Index processing |
| B15 | Triangle strips | Primitive efficiency |
| B16 | Static meshes | Persistent geometry |
| B17 | Dynamic meshes | Vertex copying |
| B18 | Hardware lighting | GE lighting |
| B19 | Skeletal animation | Skinning |
| B20 | Frustum culling | CPU/VFPU |
| B21 | Texture upload | RAM/VRAM bandwidth |
| B22 | Swizzled textures | Texture cache |
| B23 | CLUT4/CLUT8 | Memory efficiency |
| B24 | Display-list reuse | Submission |
| B25 | Display-list size | Command processing |
| B26 | Single/double buffering | Synchronization |
| B27 | Matrix operations | VFPU |
| B28 | Memory copying | CPU/cache |
| B29 | Render-to-texture | GE/VRAM |
| B30 | Mixed scene | Overall performance |

### Instrumentation

Add optional profiling to libGU, libGUM and memory routines; compile out in production (`PSPGU_ENABLE_PROFILING`).

```c
typedef struct PspGuProfileStats {
    uint64_t draw_calls, vertices_submitted, indices_submitted;
    uint64_t ge_commands, redundant_commands;
    uint64_t display_list_bytes, display_list_bytes_max;
    uint64_t texture_switches, matrix_uploads, state_changes;
    uint64_t vertex_bytes_copied, cache_writeback_bytes;
    uint64_t list_wait_count, list_wait_us, ge_sync_wait_us;
    uint64_t vram_used_bytes, arena_exhaustions;
} PspGuProfileStats;
```

Instrument sceGuDrawArray, sceGuDrawArrayN, sceGuGetMemory, sceGuStart, sceGuFinish, sceGuSync, sceGeListSync, sceGeDrawSync, sceGuTexImage, sceGuTexMode, sceGumUpdateMatrix, cache writebacks and internal command emitters. PSPGL may bypass libGU and needs its own instrumentation.

GE analyzer: identify redundant state changes, texture configuration, matrices, excessive primitive submissions, vertex formats, poor batching, cache flushing, jumps/calls, synchronization and command bytes versus embedded geometry. Example synthetic A/B figures: 8400 vs 2100 GE commands, 1000 vs 24 draws, 192 vs 64 KiB copied, 6.8 vs 0.9 ms waits, 22.4 vs 8.6 ms frame time.

Export CPU/GE timeline to [Perfetto](https://ui.perfetto.dev/). Events: FrameBegin, UpdateScene, VFPUTransform, BuildVertices, CopyVertices, CacheWriteback, BuildDisplayList, SubmitDisplayList, WaitForList, GECompletion, SwapBuffers, WaitVBlank, FrameEnd. Completion callbacks are boundaries, not exact internal GE counters.

### Controlled optimization experiments

| Baseline | Alternative |
|---|---|
| Float vertices | 16-bit vertices |
| Six vertices per quad | GU_SPRITES |
| Individual draws | Batching |
| Embedded vertex data | External arenas |
| Single arena | Double/triple arenas |
| Per-frame copies | Persistent meshes |
| Full GE sync | Per-list sync |
| Linear textures | Swizzled |
| RGBA8888 | RGB565 / CLUT8 |
| Scalar math | VFPU |
| Unconditional state | Dirty-state tracking |
| Rebuilt lists | Reusable lists |
| CPU skinning | GE skinning |
| Full cache flush | Range writeback |
| RAM textures | VRAM textures |

Vertex-arena configurations: embedded 256 KiB / 1 MiB list; external single with 64 KiB list; external double 512 KiB arenas with 64 KiB list; triple arenas; persistent geometry; external double with 1 MiB list. Measure command bytes, embedded bytes, allocation pressure, cache operations, completion and waits separately.

Hardware matrix: PSP-1000/2000/3000/Go/Street; 222/333 MHz; RGB565/RGBA8888; 480x272; VSync on/off; pinned toolchain; O2/O3/LTO; 120 warm-up frames; 600 measured frames or fixed duration; at least five repetitions; fixed seed; identical assets; actual clock verification; firmware metadata and visual correctness checks. PPSSPP for functional checks; hardware for performance.

Dashboard: median, P95/P99 frame time, throughput, memory, sync overhead and historical regressions. Static audit tooling catalogs VFPU assembly, GE commands, GU primitives, vertex formats, cache operations, RAM/VRAM, lists, synchronization, swizzling, DMA/ME, allocators and skinning.

```bash
./tools/lab audit --all
./tools/lab audit --category vfpu
./tools/lab audit --category ge
./tools/lab audit --category synchronization
./tools/lab compare raylib4psp pspgl
```

Roadmap: clone/pin; reproducible builds; native GU runner; raylib/PSPGL/OSLib/openTRI adapters; SDK instrumentation; GE decoder; remaining adapters; hardware baselines; hotpaths; isolated experiments; SDK/raylib improvements; continuous regression tests.

Start with five implementations: native GU/GUM, raylib4PSP, PSPGL, OSLib and openTRI. Determine abstraction overhead, command efficiency, CPU time, CPU/GE overlap, optimal formats and which improvements belong in the SDK. Native GU is a reference, not an absolute ceiling.

## 3. Real-time USB instrumentation and profiling

**User:** what about i stramebtation and measuremneta (since we using UsbHostFs and Plink) are send back to Windows Pc dedicate Profile application written propably using ImGUI so we can observe and record performance data)? what about we investigate some USBHostFs performance in bandwith progress done with PSP and Enhance PSPLink maybe for this purpose?

**Assistant:** This would turn PSP-GPLab into a real-time hardware profiling and performance analysis platform, similar in concept to lightweight Nsight, PIX or Tracy. Develop PSPLink Next (remote debugging and transport), PSPProfiler SDK (CPU/GE/VFPU/memory instrumentation), and PSP Performance Studio (Windows analysis and benchmarking). GPLab becomes the first consumer; eventually any PSPSDK application could be profiled.

### USBHostFS research

[Squeezing FLOPS out of a PlayStation Portable](https://skhattak.dev/posts/psp-neural-networks/) was cited as reporting physical-hardware bulk transfers of 4 MiB with 64 KiB blocks: PC to PSP 22.81 MiB/s (175 ms); PSP to PC 14.90 MiB/s (268 ms). These are bulk file-transfer measurements, not continuous profiling results. Measure CPU, memory bandwidth and GE interference.

Existing capabilities discussed: synchronous host0: filesystem, 16 multiplexed asynchronous channels, bulk protocol (up to 1 MiB payload), host TCP sockets, RemoteJoy, GDB and remote execution. Start with existing channels, then extend.

### Hardware counters

Investigate existing PSPSDK functions and statistical PC sampling (gprof, reported 1 kHz):

```c
pspDebugProfilerEnable();
pspDebugProfilerDisable();
pspDebugProfilerClear();
pspDebugProfilerGetRegs(&regs);
```

Validate hardware counter semantics. Collect CPU execution time, function zones, sampled PCs, available instruction/cache counters, VFPU workload events, GE commands and completion, synchronization, threads, allocator metrics and USB. Do not assume modern GPU utilization counters exist.

```mermaid
flowchart TD
    A[raylib4PSP / GPLab / games] --> B[PSPProfiler SDK]
    B --> C[Preallocated event rings]
    C --> D[PSPLink Next / USBHostFS]
    D -->|USB 2.0| E[Windows libusb / WinUSB service]
    E --> F[Decoder / recorder / symbol resolver]
    F --> G[Live profiler / traces / benchmark runner]
    G --> H[PSP Performance Studio]
```

Perform symbolication, statistical analysis, flame graphs, GE decoding, compression, storage, comparisons and orchestration on PC.

### PSPLink Next

Fork [pspdev/psplinkusb](https://github.com/pspdev/psplinkusb); preserve compatibility. Proposed logical channels (not physical endpoints): 0 shell, 1 GDB, 2 stdout, 3 stderr, 4 RemoteJoy, 5 profiling control, 6 CPU trace, 7 GE capture, 8 hardware counters, 9 memory, 10 benchmark results, 11 sampling, 12 asset streaming, 13 reserved bulk telemetry. Validate actual upstream channel assignments before implementation. Prioritize debugging/control over bulk and screen streaming.

Investigate asynchronous libusb, multiple outstanding requests, double/triple buffers, cache-aligned DMA buffers, configurable sizes, reduced copies, binary protocol, priority scheduling, backpressure, sequence numbers, negotiation, reconnect and native Windows support. Benchmark each independently. Earlier discussion noted a Windows 11 transport failure with a working WSL/Linux path; verify Windows compatibility.

### USBMark

| Test | Metric |
|---|---|
| RX / TX | Directional throughput |
| Duplex | Simultaneous transfers |
| Latency | Round-trip time |
| CPU | Transfer overhead |
| GE | Rendering degradation |
| DMA | Alignment and cache overhead |
| Queue | Outstanding requests |
| HostFS / Bulk | Protocol overhead |
| Stress | Stability |
| Contention | Profiling, debugging, file I/O together |

Test sizes 512 B to 1 MiB and larger where supported. Compare blocking and buffered asynchronous streaming during rendering. Goal: maximum useful telemetry with minimum observer effect, not maximum bandwidth alone.

### Binary telemetry

```c
typedef struct PspTraceEvent {
    uint64_t timestamp;
    uint32_t event_id;
    uint16_t thread_id;
    uint8_t type;
    uint8_t flags;
    uint32_t arg0;
    uint32_t arg1;
} PspTraceEvent;
```

24 bytes/event; resolve names from ELF or separate metadata. Bandwidth in MiB/s = events per frame x FPS x bytes per event / 1048576. At 1000 events/frame, 60 FPS, 24 bytes, about 1.37 MiB/s, excluding protocol overhead. The interactive calculator in the original chat offered 100–10000 events/frame, 30/60/120 FPS and 16/24/32-byte records.

```c
#include <pspprofiler.h>
void RenderFrame(void) {
    PSP_PROFILE_FRAME_BEGIN();
    PSP_PROFILE_BEGIN("UpdateScene");
    UpdateScene();
    PSP_PROFILE_END();
    PSP_PROFILE_BEGIN("RenderWorld");
    RenderWorld();
    PSP_PROFILE_END();
    PSP_PROFILE_BEGIN("SwapBuffers");
    SwapBuffers();
    PSP_PROFILE_END();
    PSP_PROFILE_FRAME_END();
}
// Additional proposed APIs:
PSP_PROFILE_COUNTER("DrawCalls", drawCalls);
PSP_PROFILE_COUNTER("Vertices", vertexCount);
PSP_PROFILE_COUNTER("VRAM", vramUsed);
PSP_PROFILE_ALLOC(ptr, size);
PSP_PROFILE_FREE(ptr);
PSP_PROFILE_GE_SUBMIT(listId);
PSP_PROFILE_GE_COMPLETE(listId);
PSP_PROFILE_MARKER("Texture uploaded");
```

Compile out disabled macros. No event allocations, formatting, filesystem or blocking USB on rendering threads. Preallocate per-thread rings where practical, separate interrupt-context buffers, report drops, configure sampling; drain via transport thread and drop/reduce telemetry under backpressure.

### Initial Windows application proposal (later revised)

C++20, Dear ImGui docking, ImPlot, D3D11, libusb/WinUSB, sockets or Asio, CMake, Zstandard, SQLite, ELF/DWARF and psp-addr2line, Perfetto/Chrome Trace/CSV, Catch2. Independent collection and UI refresh frequencies. UI modules: Device Manager, console, live performance, CPU/GE/VFPU/memory/USB profilers, frame inspector, benchmark manager, regression analyzer, RemoteJoy, capture manager, source inspector and disassembly.

The original mockup showed FPS, CPU clock, USB bandwidth, frame-time history, CPU/GE/USB timeline, top CPU hotpaths and dropped-event counters (synthetic data).

### GE debugger and automated benchmarking

Capture draw calls and GE lists; inspect primitive, vertex count, texture, format, storage and lighting. Study PPSSPP decoder/debugger. Offline replay requires memory, textures, matrices and initial GE state, not just list bytes.

Windows workflow: select benchmark/configurations, build pinned toolchain, deploy HostFS, launch PSPLink, collect, save and compare, launch next configuration. Record commits, settings, model, firmware, workload and transport.

| Capture mode | Target overhead (unmeasured) |
|---|---|
| Disabled | 0% |
| Counters | <0.5% |
| Sampling | <1% |
| Instrumented | <3% |
| Deep capture | No strict target |

Compare disabled, local collection and USB streaming. Separate deep captures from authoritative throughput tests.

### Research repositories

- [pspdev/psplinkusb](https://github.com/pspdev/psplinkusb), [tyranid/psplinkusb](https://github.com/tyranid/psplinkusb), [PSPSDK](https://github.com/pspdev/pspsdk)
- [libusb](https://github.com/libusb/libusb), [Tracy](https://github.com/wolfpld/tracy), [Perfetto](https://github.com/google/perfetto)
- [PPSSPP](https://github.com/hrydgard/ppsspp), [RenderDoc](https://github.com/baldurk/renderdoc), [uOFW](https://github.com/uofw/uofw)
- [Dear ImGui](https://github.com/ocornut/imgui), [ImPlot](https://github.com/epezent/implot)

Priorities: P0 audit; P1 USBMark; P2 native transport; P3 binary protocol; P4 instrumentation; P5 desktop MVP; P6 counters; P7 GPLab integration; P8 async USB; P9 sampling/symbols/flame graphs; P10 GE capture; P11 replay; P12 continuous regressions. Prioritize measurement infrastructure ahead of completing all graphics adapters.

## 4. TMOG GUI discussion

**User:** What GUI Library is this using? Maybe we can use that to build our GUI for Windows Profiler ?

[Original screenshot](psp-development-chat-image.png)

**Assistant:** Task Manager OG (TMOG), by Dave Plummer, uses native C++ Win32, Direct2D and DirectComposition on Windows, with a shared C++20 measurement core. Linux uses Qt 6 Widgets, macOS Swift/AppKit. Windows x64/ARM64. LED meters and digital displays appear custom-rendered. [Official website](https://tmog.org/).

| Option | Strengths / tradeoffs |
|---|---|
| Win32 + Direct2D + DirectWrite | Vector rendering, typography, full visual control; more custom UI engineering |
| Dear ImGui + ImPlot + D3D11 | Rapid development, docking, plots, debugging and timelines |
| Qt 6 + QML | Cross-platform polished custom controls; dependencies and licensing considerations |
| Tracy | Reference for timeline, flame graphs and large trace datasets |

Initial preference: ImGui with custom ImDrawList widgets inspired by TMOG. Build reusable PSP Studio UI: LedMeter, DotMatrixDisplay, SegmentedBar, RealtimeGraph, TimelineView, FlameGraph, MemoryMap, GECommandInspector, TextureViewer, RegisterViewer, HexEditor, DisassemblyViewer, FlightRecorder, BenchmarkComparison, RemoteScreen. Retro cyan/green/purple digital gauges, hotpath bars, VRAM utilization, USB throughput and recorder status.

References: [ImGui Test Engine](https://github.com/ocornut/imgui_test_engine), [ImGuiColorTextEdit](https://github.com/BalazsJako/ImGuiColorTextEdit), [imgui_club](https://github.com/ocornut/imgui_club), [Windows classic samples](https://github.com/microsoft/Windows-classic-samples). Review licenses; PPSSPP GPL-2.0; ImGui/ImPlot MIT; Tracy BSD-3 as discussed.

Keep headless core independent from transport, recording, analysis and visualization. Initial stack C++20/23, Win32, D3D11, ImGui Docking, ImPlot, FreeType/font atlas, libusb/WinUSB, PSPLink, native multithreaded C++, SQLite/Zstandard, CMake and Visual Studio.

## 5. User's TMOG architecture research

**User:** Task Manager OG ([TMOG](https://tmog.org/)), built by Dave W. Plummer, uses **native platform UI toolkits paired with a shared C++20 measurement core** rather than web or Electron frameworks. [1](https://tmog.org/), [2](https://x.com/davepl1968/status/2091562472323056070), [3](https://daily.dev/posts/ex-microsoft-dev-builds-a-new-task-manager-for-linux-n0fqzfog6)

**Native UI Toolkits by Platform**

- Windows: Win32 controls with Direct2D and DirectComposition rendering (plus a System Pressure tile and File activity window in v1.1).
- macOS: Swift and AppKit.
- Linux: C++ and Qt 6. [1](https://x.com/davepl1968/status/2091562472323056070), [2](https://tmog.org/release-notes.html), [3](https://www.praveentechworld.com/blog/tmog-dave-plummer-cross-platform-task-manager-guide), [4](https://www.sabaoon.dev/blog/open-task-manager-vs-tmog), [5](https://tmog.org/)

**Views and Navigation Destinations**

- Summary: High-level live readouts for CPU, system, GPU, and thermals.
- Performance: Real-time graphs and meters for CPU cores, memory, graphics, disks, network/Ethernet, and power/frequency.
- Processes: Live process hierarchy tables with app/background grouping, column resizing/hiding, and sort persistence.
- System & App Management: Views for System Info, Startup apps, Users, Services, Installed Apps, Disk Space, Connections, and Benchmarks. [1](https://www.askwoody.com/newsletter/free-edition-tmog-modernizes-the-windows-task-manager/), [2](https://tmog.org/release-notes.html), [3](https://tmog.org/), [4](https://www.sabaoon.dev/blog/open-task-manager-vs-tmog)

**Visual, Accessibility & Pro UI Elements**

- Themes & Tints: Retro terminal-inspired themes (such as Green Phosphor, Amber, White, and Blue), saturation controls, and display tints (including Red and Purple). [1](https://x.com/davepl1968/status/2091562472323056070), [2](https://tmog.org/release-notes.html)
- Compact / Mini Modes: Summary/mini modes and floating skins for lightweight monitoring. [1](https://www.youtube.com/watch?v=L3LB9bLoHdI), [2](https://daily.dev/posts/ex-microsoft-dev-builds-a-new-task-manager-for-linux-n0fqzfog6)
- Accessibility Controls: Adjustable UI text scaling (100% to 200%), system high-contrast support, and keyboard/screen-reader navigation for graphs and controls. [1](https://tmog.org/release-notes.html)
- Flight Recorder (Pro): Telemetry recording and scrubbing UI for reviewing past system slowdowns. [1](https://daily.dev/posts/ex-microsoft-dev-builds-a-new-task-manager-for-linux-n0fqzfog6), [2](https://www.praveentechworld.com/blog/tmog-dave-plummer-cross-platform-task-manager-guide), [3](https://www.sabaoon.dev/blog/open-task-manager-vs-tmog)

**Assistant:** The following is the previously exported full nine-section revised architecture (Markdown adaptation).

# PSP Performance Studio — Native UI and Revised Architecture Inspired by TMOG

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
| **raylib4PSP** | High-performance graphics and game development |
| **PSPLink Next** | USB communication and remote debugging |
| **PSPProfiler** | On-device performance instrumentation |
| **PSP-GPLab** | Graphics and hardware benchmarks |
| **PSP Performance Studio** | Unified desktop development environment |

**My preference would now be to adopt TMOG's native UI architecture for the production application**, while retaining Dear ImGui for rapid prototyping.

The important architectural principle is that the profiler core must never depend on the GUI. This allows us to start improving USBHostFS, instrumenting PSPSDK and benchmarking the graphics libraries immediately, while independently developing a professional Windows interface.

Ultimately, we could build something the PSP homebrew community has never had: a unified native development environment combining hardware monitoring, CPU profiling, graphics debugging, USB diagnostics, remote execution and reproducible performance benchmarking.

## 6. Master plan of action

**User:** I like this... so summarize here plan of action

**Assistant:** Build a modern PSP development ecosystem: optimized PSPSDK; feature-rich high-performance raylib4PSP; modern PSPLink and USBHostFS; real-time hardware profiling; reproducible graphics library comparisons; professional native Windows development environment. Measure, analyze, optimize, validate and repeat on physical hardware.

```mermaid
flowchart TD
    A[PSP Performance Studio] --> B[Profiler / Debugger / Benchmarks]
    B --> C[Shared C++20 Studio Core]
    C --> D[PSPLink Next / USBHostFS Next]
    D -->|USB 2.0| E[PSPProfiler + Enhanced PSPSDK]
    E --> F[raylib4PSP / GPLab / other engines]
```

| Project | Responsibility |
|---|---|
| PSPSDK | Hardware access, system libraries and instrumentation |
| raylib4PSP | High-performance 2D/3D and game development |
| PSPLink Next | Remote execution, debugging and communication |
| USBHostFS Next | USB transport and host filesystem |
| PSPProfiler | Low-overhead device instrumentation |
| PSP-GPLab | Hardware and graphics benchmarks |
| PSP Performance Studio | Native desktop environment |

### Workstream 1 — Research and repository consolidation

Clone, inventory, build and study PSPSDK, raylib4PSP, PSPGL, OSLib MODv2, openTRI, AMGLib-Plus, M3D, ya2d, gLib2D, SDL2 PSP, PSP-Forge, JGE++, intraFont, pspla, LTE, Tilengine PSP; advanced references DaedalusX64, Star Fox 64, Quake PSP, PPSSPP, uOFW, PSP Survival Guide, PSPLink forks, Tracy, Perfetto, RenderDoc. Pin commits, licenses/provenance, standard toolchain, separate patches, preserve originals, automate builds/audits and record failures. Deliver reproducible research workspace.

### Workstream 2 — USBHostFS and PSPLink modernization

Audit endpoints, bulk protocol, async channels, copies/DMA, cache, threads, blocking, packet size, queues, Windows drivers, RemoteJoy, GDB, filesystem overhead. Develop USBMark RX, TX, duplex, latency, CPU, GE, DMA, Bulk, HostFS, Queue, Stress, Contention. Test hardware/clocks/transfer sizes and concurrent graphics. Implement validated async requests, buffering, fewer copies, cache-aligned buffers, binary telemetry, prioritization, backpressure, reconnect, negotiation, native Windows transport and legacy compatibility. Deliver measured communication infrastructure.

### Workstream 3 — PSPProfiler

Reusable profiling SDK with frame begin/end, function zones, counters, allocations, GE events. CPU, validated Allegrex counters, VFPU, GE, Media Engine, RAM/VRAM, cache, threads and USB measurements. Preallocated rings, compact binary, no allocations or blocking USB in hotpaths, background transmission, loss detection, levels, compile-out, offline recording. Overhead targets: disabled 0%, counters <0.5%, sampling <1%, instrumented <3%, deep unrestricted. Deliver measured SDK.

### Workstream 4 — PSPSDK instrumentation and optimization

Instrument GU/GUM: draws, vertices/indices, commands/redundancies, list sizes, matrices, texture switches, vertex copies, cache bytes, waits, exhaustion, submission/completion. Investigate hardware profiling, allocation, VRAM, VFPU, cache, DMA, ME, threads, USB. GE decoder for redundant state/texture/matrix commands, primitive/vertex inefficiency, list jumps/calls, sync and actual command bytes versus embedded geometry. Deliver instrumented SDK.

### Workstream 5 — PSP Graphics Performance Lab

Equivalent workloads via native adapters; benchmark 2D, 3D, geometry, draws, textures, tilemaps, animation, particles, mathematics, memory, display lists, synchronization, fill rate, USB and mixed scenes. Physical PSP 1000/2000/3000/Go/Street at 222/333 MHz; RGB565/RGBA8888; VSync on/off; O2/O3/LTO; disabled/local/streamed instrumentation; multiple complexities; five repeats. Frame distributions, throughput, memory and waits. PPSSPP for functional validation.

### Workstream 6 — Rendering hotpath research

Identify techniques in upstream code; understand hardware; measure original; isolate A/B; implement equivalent; validate correctness; measure speed/memory; regression-test and document.

| Experiment | Investigation |
|---|---|
| EXP001 | GU_SPRITES fast paths |
| EXP002 | Compact 16-bit vertices |
| EXP003 | Indexed batching |
| EXP004 | Embedded vs external vertices |
| EXP005 | Single/double/triple arenas |
| EXP006 | Persistent meshes |
| EXP007 | Per-list synchronization |
| EXP008 | List size and locality |
| EXP009 | Reusable lists |
| EXP010 | VFPU raymath |
| EXP011 | Redundant GE commands |
| EXP012 | Swizzling |
| EXP013 | CLUT4/CLUT8 |
| EXP014 | Hardware skinning |
| EXP015 | Targeted cache writebacks |
| EXP016 | VRAM residency |
| EXP017 | CPU/GE overlap |
| EXP018 | Media Engine |
| EXP019 | Async asset streaming |
| EXP020 | Hardware bounding-box tests |

Deliver documented verified optimization catalog.

### Workstream 7 — PSP Performance Studio

Native Windows application following TMOG. C++20/23 core; Win32, Direct2D 1.1, DirectWrite, DirectComposition, D3D11/DXGI; libusb/WinUSB; UI Automation; custom PSP Studio UI; SQLite; Zstandard; ELF/DWARF; Perfetto/Chrome Trace/CSV; CMake/Visual Studio; ImGui/ImPlot for prototypes. Future Qt 6/Linux and native macOS frontends. Retro LED meters, phosphor displays, accelerated plots and themes.

Modules: overview, CPU profiler, GE profiler, VFPU profiler, ME, RAM/VRAM inspector, cache inspector, USB monitor, frame debugger, Flight Recorder, benchmark manager, regression analyzer, RemoteJoy, PSPLink console, source inspector, disassembly, system info. Advanced CPU sampling, symbolication, flame graphs, execution timelines, draw-call and texture inspection, replay with memory snapshots, bottleneck detection, configurable recorder triggers, crash telemetry and automated commit comparisons.

### Workstream 8 — raylib4PSP evolution

| Subsystem | Focus |
|---|---|
| rlgl | Native GE and batching |
| raymath | VFPU |
| rtextures | Swizzling, CLUT, VRAM |
| rshapes | Native sprites/primitives |
| rmodels | Persistent meshes, indexing, skinning |
| rtext | Glyph caching/batching |
| raudio | Audio and potential ME |
| rcore | Scheduling/synchronization |

After graphics foundation, extend with tilemaps, 2D/3D physics, collision detection/response, spatial partitioning, scenes, skeletal animation, particles, assets/streaming, PSP lighting/shadows, render-to-texture and GE effects, integrated profiling. Keep raylib API simplicity.

### Master repository structure

```text
PSP-Development/
  pspsdk/
  raylib4psp/
  psplink-next/{psplink,usbhostfs,host-transport,protocol}/
  pspprofiler/{runtime,instrumentation,hardware-counters,transport}/
  psp-graphics-lab/{adapters,benchmarks,usbmark,experiments,assets,results}/
  psp-performance-studio/{core,platform,widgets,profiler,debugger,recorder,benchmarks}/
  research/{graphics-libraries,game-engines,emulators,firmware,usb,profiling-tools}/
  toolchains/
  hardware-tests/
  documentation/
  automation/
```

### Execution roadmap

- [ ] Phase 0: Research and consolidation — clone, inventory, audit, build.
- [ ] Phase 1: USB performance baseline — USBMark.
- [ ] Phase 2: PSPLink communication infrastructure — Windows transport, protocol, telemetry channel.
- [ ] Phase 3: PSPProfiler MVP — counters, timestamps, event buffering and streaming.
- [ ] Phase 4: Performance Studio MVP — Win32/Direct2D, graphs, monitor, recording.
- [ ] Phase 5: SDK instrumentation — GU/GUM, memory, cache, hardware profiling.
- [ ] Phase 6: Graphics benchmark foundation — GU, raylib, PSPGL, OSLib, openTRI.
- [ ] Phase 7: Advanced transport — throughput, latency, rendering coexistence.
- [ ] Phase 8: Advanced profiling — sampling, symbols, flame graphs, timelines.
- [ ] Phase 9: GE frame analysis — decode, inspect, capture.
- [ ] Phase 10: Cross-library research — more adapters and isolated techniques.
- [ ] Phase 11: SDK and raylib optimization — integrate and benchmark.
- [ ] Phase 12: Game engine expansion — tilemaps, physics, scenes, particles, animation.
- [ ] Phase 13: Production ecosystem — stability, documentation, releases, community.

### First end-to-end milestone

1. Launch BunnyMark on physical PSP via PSPLink.
2. Collect frame times, draws, vertices and GE waits.
3. Stream binary telemetry via USBHostFS.
4. Decode in Windows C++20 core.
5. Show live metrics in native Direct2D UI.
6. Record and reopen session.
7. Repeat equivalent workloads in GU, raylib and OSLib.
8. Compare and identify optimization opportunity.
9. Implement and demonstrate improvement on hardware.

### Engineering principles and immediate priorities

Measurement first; real hardware; reproducibility; low overhead; modularity; compatibility; hardware awareness; licensing; correctness; regression testing. Start three parallel streams: research (clone/build/audit); communication (USBHostFS/PSPLink audit and USBMark); desktop (native Windows core and Direct2D widgets). Converge into profiler and first benchmark.

Ultimately combine TMOG monitoring, Tracy profiling, RenderDoc frame debugging, PSPLink remote development, GPLab reproducible benchmarks and raylib accessible high-performance development, adapted to PSP hardware.

## 7. Earlier Markdown export requests

**User:** Give me in downloadable .md file the **1. Revised architecture inspired by TMOG**

**Assistant:** Provided `psp-performance-studio-architecture.md`, with the first architecture section and Mermaid diagram.

**User:** The whole doc.. u just gave me 1st secion

**Assistant:** Provided `psp-performance-studio-full-architecture.md`, including all nine architecture sections. Interactive previews were adapted to Markdown.

**User:** Can Export All this chat as .md ?

This document is the reconstructed export of the discussion up to that request.
