# Graphics Library and Rendering Research

> **Status:** Proposed research backlog · **Last updated:** 2026-11-25
> **Source:** `psp-development-chat.md` (reconstructed discussion). Library URLs and performance claims are discussion material; verify before cloning or citing as measured results.

## 1. Purpose

Find out why a PSP graphics library is fast, under which workload, and whether the technique can be adopted into PSPSDK, raylib-psp or a native renderer. The goal is not to merge every library; it is to isolate and prove techniques.

This research program serves the product commitment in [`../raylib-psp.md`](../raylib-psp.md): raylib-psp must keep raylib's API simplicity while shipping measured improvements. The first comparison set is: **native GU/GUM, raylib-psp, PSPGL, OSLib MODv2 and openTRI**.

## 2. Library research matrix

| Library / engine | Focus | Priority | Link status |
|---|---|---|---|
| **OSLib MODv2** | Hardware-accelerated 2D | Very high | URL not recorded in discussion |
| **M3D** | Complete 2D/3D game engine | Very high | [`mills32/M3D-for-PlayStation-Portable`](https://github.com/mills32/M3D-for-PlayStation-Portable) |
| **AMGLib-Plus** | Native 3D graphics | Very high | [`joneqdaniel/AMGLib-Plus`](https://github.com/joneqdaniel/AMGLib-Plus) |
| **openTRI** | PSP-native game engine | Very high | [`albe/openTri`](https://github.com/albe/openTri) |
| **PSPGL** | OpenGL implementation | Very high | [PSDevWiki PspGL](https://www.psdevwiki.com/psp/index.php/PspGL) |
| **libGU / libGUM** | Low-level hardware access | Essential | Part of PSPSDK |
| **ya2d** | Lightweight 2D rendering | High | URL not recorded in discussion |
| **JGE++** | Hardware-accelerated 2D | High | URL not recorded in discussion |
| **PSP-Forge** | Native micro-engine | Experimental | [`Hauntlight/psp-forge`](https://github.com/Hauntlight/psp-forge) |
| **intraFont** | Text rendering | Specialized | [`tpimh/intraFont`](https://github.com/tpimh/intraFont) |
| **LTE Game Engine** | Irrlicht-based 3D | Medium | URL not recorded in discussion |
| **Tilengine-PSP** | Retro graphics and tilemaps | Medium | URL not recorded in discussion |

What to examine per library is in [`analysis/README.md`](README.md): sprite slicing and swizzling, VRAM allocation, blending, submission overhead, texture caching, VFPU math, display-list management, state tracking and synchronization.

## 3. Known performance references

| Project | Why it matters |
|---|---|
| [BunnyMark PSP](https://github.com/antim0118/bunnyMark-psp) | Community sprite benchmark; cited ranking of OSLib MODv2, SDL2, LuaPlayer variants, Phoenix, ONElua, GameMaker and Godot. Not exhaustive. |
| [Star Fox 64 PSP](https://github.com/TheMrIron2/sf64-psp) | Developer-reported 8.8× VFPU matrix speedup and 2.4× scene speedup (112.5 → 46.6 ms). Audit raymath and rendering. |
| DaedalusX64 | N64 graphics translation, VFPU, Media Engine and memory management. |
| [ioQuake3-PSP](https://github.com/Mayo1970/ioQuake3-PSP) | Complex scenes, BSP, visibility and lighting. |
| [vril-engine / NZ:P](https://github.com/nzp-team/vril-engine) | Quake-derived engine work on PSP. |
| ADQuake / dQuakePlus | Quake-family engines with PSP-specific tuning. |
| [pspla](https://github.com/Jayanky/pspla) | VFPU vectors, matrices and quaternions. |
| [intraFont](https://github.com/tpimh/intraFont) | Glyph caching and text batching. |
| [PSP Survival Guide](https://github.com/TheMrIron2/psp-survival-guide) | Hardware performance research. |
| [Box3D-PSP](https://github.com/Saymond/box3d-psp) | VFPU-accelerated 3D physics research. |

## 4. raylib-psp subsystem mapping

Use the local checkout at `/home/psp/raylib-psp`; the discussion refers to it as raylib4PSP. The subsystem promises and acceptance criteria are in [`../raylib-psp.md`](../raylib-psp.md).

| raylib-psp subsystem | Reference candidates |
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
| Scenes / particles | Quake, openTRI |

## 5. Priority techniques

- VFPU raymath and VFPU copying.
- GE skinning and hardware transformations.
- Persistent mesh buffers and compact 16-bit indexed vertices.
- `GU_SPRITES` and specialized native GE paths.
- Redundant command elimination and dirty-state tracking.
- Indexed batching and render-state reduction.
- CPU/GE overlap and per-list synchronization.
- CLUT4/CLUT8 textures, swizzling and VRAM residency.
- Reusable display lists and external vertex arenas.
- Media Engine offload and asynchronous asset streaming.
- Bounding-box testing and post-processing.

Vertex-arena paths to investigate: dynamic transient arenas; persistent GPU-readable meshes; specialized native paths for sprites, skinning and primitives. The current double-buffered 512 KiB arenas are a starting point, not a conclusion.

## 6. Benchmark suite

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

## 7. Controlled experiments

| ID | Experiment |
|---|---|
| EXP001 | `GU_SPRITES` fast paths |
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

Each experiment records baseline, alternative, correctness check, measured frame distribution, memory and synchronization cost, and a recommendation.

## 8. Instrumentation

The discussion proposed optional libGU/libGUM statistics, compiled out in production:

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

Instrument `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuGetMemory`, `sceGuStart`, `sceGuFinish`, `sceGuSync`, `sceGeListSync`, `sceGeDrawSync`, `sceGuTexImage`, `sceGuTexMode`, `sceGumUpdateMatrix`, cache writebacks and internal command emitters. PSPGL may bypass libGU and needs separate instrumentation.

GE analysis should flag redundant state changes, texture configuration, matrices, excessive primitive submission, vertex formats, poor batching, cache flushing, jumps/calls, synchronization and command bytes versus embedded geometry.

Export a CPU/GE timeline to Perfetto. Proposed events: FrameBegin, UpdateScene, VFPUTransform, BuildVertices, CopyVertices, CacheWriteback, BuildDisplayList, SubmitDisplayList, WaitForList, GECompletion, SwapBuffers, WaitVBlank, FrameEnd. Completion callbacks are boundaries, not exact internal GE counters.

## 9. Hardware test matrix and method

- PSP-1000, 2000, 3000, Go and Street where available.
- 222 MHz and 333 MHz, with actual clock verification.
- RGB565 and RGBA8888; 480×272; VSync on and off.
- Pinned toolchain; O2, O3 and LTO variants.
- 120 warm-up frames, 600 measured frames or a fixed duration.
- At least five repetitions, fixed seed and identical assets.
- Record firmware, model, motherboard revision, storage, build flags and checkout commits.
- PPSSPP for functional and visual checks; physical hardware for performance.

## 10. PSP-GPLab deliverables

- A pinned, buildable research workspace with licenses recorded.
- One EBOOT per backend and adapter-based equivalent-workload tests.
- Native GU/GUM reference plus raylib-psp, PSPGL, OSLib and openTRI adapters.
- Benchmark runner, results store, dashboard and regression history.
- Static audit tooling for VFPU assembly, GE commands, GU primitives, vertex formats, cache operations, RAM/VRAM, lists, synchronization, swizzling, DMA/ME, allocators and skinning.
- A verified optimization catalog and recommendations for PSPSDK and raylib-psp.
- Evidence for the raylib-psp promise acceptance criteria in [`../raylib-psp.md`](../raylib-psp.md).

## 11. Licensing and verification

- Review every library license before incorporating code or assets.
- Preserve upstream implementations; keep compatibility patches separate.
- Pin commits and record provenance.
- Treat developer-reported speedups as hypotheses until reproduced.
- Do not compare emulator and hardware numbers as equivalent.

## 12. Links

- [`../ecosystem.md`](../ecosystem.md) — program-level aim and workstreams.
- [`README.md`](README.md) — reference study plan and template.
- [`../checkouts.md`](../checkouts.md) — verified repositories.
- [`../specs/benchmarking.md`](../specs/benchmarking.md) — benchmark methodology.
- [`../specs/measurement-methods.md`](../specs/measurement-methods.md) — metric definitions.
