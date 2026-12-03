# Acceleration backends

> **Status:** Living catalogue · **Last updated:** 2026-12-03

This page records the set of hardware-exploiting **backends** a PSP project can
build, what each one actually produces, and what the profiler must measure
before any of them can claim a win. It exists because a priority list without
evidence quietly becomes a wish list.

## What the list is, and what it is not

A backend here means code or data produced specifically for one PSP block:
generated instructions, generated display lists, generated transfers, or assets
prepared for the hardware's native formats. The profiler does not implement
these backends. It is the instrument that proves whether one worked — on the
console, against the same workload without it.

The original list mixed three different kinds under one priority column:

| Kind | Members | What "priority" means for them |
|---|---|---|
| Code generators | `CPUCC`, `VFPUCC`, `GECC`, `MECC` | How much of a frame's cost they can remove, and whether the toolchain can express them |
| Runtime services | `DMACC`, `MEMCC` | Whether the SDK exposes the control, and whether a workload is bound by that cost |
| Fixed-function blocks | `VMECC`, `AVCCC`, `CSCCC`, `CRYPTCC` | Whether the product needs that block at all; none is a general speed lever |
| Offline pipeline | `ASSETCC` | Value realised at run time, produced before the console boots |

Comparing a compiler backend with a crypto engine on one scale is not a
judgement anyone can defend.

## Corrected catalogue

| Backend | Block | Produces | Kind | Priority | What the profiler must show | Status here |
|---|---|---|---|---|---|---|
| `CPUCC` | Allegrex | Optimised MIPS32 code: scheduling, branch layout, no-VFPU scalar paths | Code generator | High | Function time and code size under instrumentation; I-cache footprint from the ELF | `psp-gcc` is the current generator; no custom backend planned |
| `VFPUCC` | VFPU | 4-lane vector code for maths, transforms, copying | Code generator | **Very high** | VFPU kernel time against the scalar path, same workload, three runs | Phase 4 canonical benchmark is planned ([ADR-0015](decisions/0015-vfpu-canonical-benchmark.md)) |
| `GECC` | GE | Display lists: batching, state deduplication, list reuse | Code generator | **Very high** | Draw and command counts per list, iteration time, redundant commands | Counts, list capture and the draw opcode are measured; redundancy analysis is not built |
| `MECC` | Media Engine | Code for the second core: audio mixing, decode, offloaded loops | Code generator | **High, conditional** | ME-side timing needs its own timestamp; host-visible effect alone is not enough | Planned in Phase 4; blocked on a cooperating ME component |
| `DMACC` | DMA / transfer engine | Asynchronous copies without CPU involvement | Runtime service | **Medium until the SDK surface is verified** | Transfer time and overlap; PSPSDK's usable DMA surface is unverified | Unverified; do not promise |
| `MEMCC` | Main RAM, scratchpad, caches | Placement, alignment, writeback discipline, pools instead of heap | Runtime service | **Very high** | Allocation map, free blocks, cache writeback bytes, footprint | Allocation probe exists; the map is Phase 4 |
| `ASSETCC` | Storage → VRAM/RAM | CLUT/swizzled textures, 16-bit meshes, packed UVs | Offline pipeline | **Very high** | Runtime load and draw cost of the packed asset against the naive one | Not started; belongs to the offline pipeline, not the profiler |
| `VMECC` | VME (reconfigurable DSP) | Microcode for the DSP | Fixed-function block | **Experimental** | End-to-end time only; no counters known | Research only; documentation is thin |
| `AVCCC` | AVC decoder | Hardware video decode integration | Fixed-function block | **Medium, if the product plays video** | Decode time and ME load; otherwise irrelevant | Not started |
| `CSCCC` | Colour-space conversion | YUV→RGB paths | Fixed-function block | **Low unless video** | GE texture conversion cost | Not started |
| `CRYPTCC` | KIRK | Hashes, encryption, signatures | Fixed-function block | **Low** | Only if a workload is crypto-bound; measure first | Not started; security and legal review applies |

## Priority, with reasons

- **Very high — VFPU, GE, memory, assets.** These are the levers the ecosystem's
  fast libraries actually pull: vector maths and copying, display-list quality,
  VRAM residency, and assets in native formats. Each has a measurable effect on
  frame time that the profiler can attribute.
- **High but conditional — Media Engine.** Real gains exist for audio and decode,
  but only with a cooperating ME-side component and a timestamp of its own.
  Without those, "ME work" is invisible and any claim is unverifiable.
- **Downgraded from very high — DMA.** The PSP has transfer hardware; what this
  SDK exposes to homebrew, and at what cost in cache maintenance, is not
  established here. A priority cannot be high before the surface exists.
- **Experimental — VME.** Undocumented enough that a benchmark would measure the
  experiment, not the hardware.
- **Medium/low — AVC, colour conversion, crypto.** They only matter if the
  product does video or crypto; none is a general way to make a frame faster.

## What the profiler can prove, block by block

| Block | Evidence available | Evidence missing |
|---|---|---|
| Allegrex | Instrumented function time, call edges, code size | PC samples (deferred, [ADR-0019](decisions/0019-sampling-deferred.md)) |
| VFPU | Instrumented kernel time | Instruction mix and stalls, unless a validated method is found |
| GE | Draws, vertices, list words, per-opcode counts, iteration time | GE busy time; redundant-command analysis |
| Media Engine | Nothing yet | Any timestamp from the ME side |
| Memory | Allocation ladder, free blocks | Full map, fragmentation over time |
| DMA | Nothing yet | Counters or timing of transfers |
| VME, AVC, CSC, KIRK | End-to-end time at best | Block-level counters |

## How this becomes work

1. Each backend gets a benchmark under Phase 5: same workload, with and without
   the backend, three runs, profiler evidence attached.
2. No backend is claimed as a win without a measured delta on hardware, under
   the rule in [measurement methods](specs/measurement-methods.md).
3. The offline pipeline (`ASSETCC`) is developed with a runtime measurement on
   the other side, so "optimised asset" means faster load or draw, not smaller
   files alone.
4. Naming: "CC" implies a compiler collection. Assets and fixed-function blocks
   are not compilers; if this catalogue is kept, split the names rather than
   stretching the word.

## Links

- [Vision](vision.md) — measurement, not code generation, is this project's job
- [Phases](phases.md) — Phase 4 covers VFPU, ME, memory and cache; Phase 5 the graphics lab
- [Ecosystem](ecosystem.md) — the libraries whose techniques these backends would encode
- [ADR-0015](decisions/0015-vfpu-canonical-benchmark.md) — the VFPU benchmark that would price `VFPUCC`
