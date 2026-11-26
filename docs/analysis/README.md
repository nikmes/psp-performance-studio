# Reference Implementation Analysis

> **Status:** Living · **Last updated:** 2026-11-24

The original memo names the ecosystem projects and calls for cross-library benchmarking, but it does not specify what to study in each codebase. This page defines that study and where the findings belong.

The goal is not to copy code. It is to learn how proven PSP code gets performance, turn those observations into hypotheses, and verify the ones that matter on hardware.

## 1. What to study

| Repository | Techniques to examine | Why Studio cares |
|---|---|---|
| **PSPSDK** | GE list submission and state, VFPU intrinsics, scratchpad and cache use, DMA, thread scheduling, display/vblank timing | Defines what the SDK exposes and where instrumentation can attach |
| **raylib-psp** | GU backend, batching, texture upload, render-state changes, frame pacing, memory footprint | Baseline for draw-call reduction and cross-library comparison |
| **PSPLink Next / USBHostFS Next** | Transfer sizes, host/device buffering, throughput, loader behavior | Determines the measurement channel and its overhead |
| **PSPProfiler** | Instrumentation hooks, sampling method, trace encoding, on-device overhead | Informs the target agent and recorder design |
| **PSP-GPLab** | Benchmark scenes, metrics, statistics, environment capture, reporting | Provides reusable scenes and comparison methodology |
| **PPSSPP** | GE command semantics, timing quirks, HLE behavior, GE debugger implementation | Helps form GE hypotheses; must be verified on real hardware |
| **uOFW** | Syscalls, memory pools, kernel modules, cache behavior, firmware structure | Shows what is observable and at what privilege |
| **PSP Ghidra scripts** | PRX/ELF analysis, symbolization workflow | Informs the symbol pipeline and module mapping |

Priority for the first study pass: **PSPSDK, raylib-psp, PSP-GPLab, PSPProfiler and the PSPLink stack**. The remaining checkouts are reference material.

## 2. Analysis questions

Use these questions for every repository; answer only what the code can support.

### Graphics Engine
- How are display lists built and submitted?
- Is drawing batched? How are state changes sorted or reduced?
- How are textures uploaded, cached and evicted?
- How is synchronization with the GE handled?
- How is frame time measured, and does it include vsync wait?

### CPU and VFPU
- Where is the VFPU used, and how is data laid out for it?
- Is the scratchpad used? For what?
- Are cache write-back and coherency handled manually?
- How are threads and scheduling used?
- What instrumentation points exist, and what do they cost?

### Memory
- What allocator or pool strategy is used?
- How is fragmentation avoided or measured?
- How are main RAM and GE/ME eDRAM treated?
- What is the peak footprint and the failure behavior?

### USB and measurement
- What transfer sizes and buffering does the link use?
- What happens under saturation or reconnection?
- What can be observed without changing application timing?

### Benchmark methodology
- What scenes are used, and are they deterministic?
- Which statistics are reported?
- How is the environment captured?
- What is compared, and what differences are declared?

## 3. Findings template

Copy this into `analysis/<repository>.md` when a study produces useful results.

```markdown
# Repository Name — Performance Study

> **Status:** Draft · **Date:** YYYY-MM-DD · **Commit:** `<hash>`

## Scope
What was studied, and what was not.

## Observed techniques
| Technique | Evidence (path/line) | Claimed benefit | Verified? |
|---|---|---|---|
| | | | |

## What Studio should adopt
- 

## What Studio should measure
- 

## What Studio should reject
- 

## Open questions
- 

## License and attribution
License reviewed: yes/no. No code copied without review.
```

## 4. Rules

- Study a recorded commit; include the hash.
- Cite file paths or line references for every technique.
- Separate **observed behaviour** from **recommended action**.
- A performance claim from a library author is a hypothesis until measured on target hardware.
- Do not copy code before a license review.
- Do not present a technique from an emulator as hardware behavior without verification.
- Update the owning spec or architecture document when a finding changes a decision.

## 5. Where findings go

| Finding | Destination |
|---|---|
| A technique worth adopting | [`../architecture.md`](../architecture.md), relevant spec, or ADR |
| A measured benefit | [`../measurements/README.md`](../measurements/README.md) |
| A new risk | [`../risks.md`](../risks.md) |
| An unresolved question | [`../open-questions.md`](../open-questions.md) |
| A work item | [`../sprints/README.md`](../sprints/README.md) |
| A metric definition | [`../specs/measurement-methods.md`](../specs/measurement-methods.md) |

## 6. Case studies and research backlogs

- [PSP neural networks](psp-neural-networks.md) — VFPU matrix throughput, I-cache geometry, USBHostFS block sizes and throughput, profiler registers at `0xBC400000`, and the PPSSPP timing caveat.
- [Graphics libraries](graphics-libraries.md) — library research matrix, raylib-psp subsystem mapping, benchmark suite B01–B30, experiments EXP001–EXP020 and PSP-GPLab deliverables.

## 7. Related documents

- [`../checkouts.md`](../checkouts.md) — verified repositories and sibling layout.
- [`../references.md`](../references.md) — documentation sources.
- [`../architecture.md`](../architecture.md) — where adopted techniques are reflected.
- [`../specs/benchmarking.md`](../specs/benchmarking.md) — how claimed benefits are tested.
