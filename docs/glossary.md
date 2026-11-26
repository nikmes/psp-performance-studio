# Glossary

> **Status:** Living · **Last updated:** 2026-11-24

## Project terms

**ADR** — Architecture Decision Record. One binding decision with context, consequences and alternatives; see [`decisions/`](decisions/README.md).

**Baseline** — An accepted benchmark artifact bundle for a device, firmware, clock and scenario. Candidate runs are compared against it.

**Chunk** — A compressed, checksummed block of records inside a trace file; the unit of random access and integrity checking.

**Flight Recorder** — Continuous capture of telemetry into a rolling host buffer, preserving recent history for later inspection.

**Gate** — A phase exit criterion or a CI benchmark threshold. A gate must be demonstrated, not asserted.

**Hotpath** — The code path consuming a disproportionate share of CPU time. On PSP, usually identified by sampling the program counter.

**Host** — The PC running Studio. The original memo sometimes says "Windows PC"; the maintained docs say "host" because the core is portable.

**Provenance** — How a value was obtained: measured, derived, estimated, synthetic or unavailable. Required on every sample; see [ADR-0004](decisions/0004-measurement-provenance.md).

**PSP Studio Core** — The headless C++20 measurement engine. It has no GUI dependency.

**Replay** — Re-analysis of a recorded trace through the same pipeline as live data.

**Ring buffer** — A fixed-size circular buffer. Used on the host for history and on the PSP for crash/link-gap protection.

**Synthetic** — Generated data, not measured from hardware. Must be labelled everywhere, including in exports.

**TMOG** — The reference project cited by the original memo for the separation between measurement engine and presentation layer, and for the instrument-panel style. The memo does not expand the acronym.

**Trace** — An immutable recording in the project's native container format; see [`specs/trace-format.md`](specs/trace-format.md).

**USB QoS** — Priority scheduling of control, telemetry and bulk traffic over the single shared link; see [ADR-0005](decisions/0005-usb-link-qos.md).

## PSP hardware and platform terms

**Allegrex** — The PSP's MIPS32 4K-derived CPU core family. The main CPU runs from 33 MHz to 333 MHz with a 7-stage pipeline and 32 KB L1 (16 KB instruction + 16 KB data); a second Allegrex without the VFPU drives the Media Engine.

**CFW / HEN** — Custom firmware or a homebrew enabler. PSPLink historically requires one; the supported matrix is a Phase 0 deliverable.

**eDRAM** — Embedded DRAM. The PSP has two separate 2 MB pools: one on the Graphics Engine (framebuffer, z-buffer, textures) and one on the Media Engine. "VRAM" must name the GE pool explicitly; it does not include the ME pool.

**GE** — Graphics Engine. The PSP's fixed-function GPU, driven by display lists. It has its own 2 MB eDRAM.

**Tachyon** — Sony's system-on-chip used in the PSP; it contains the main CPU, GE and security blocks.

**Memory Stick** — The PSP's removable storage medium; also a fallback target for crash dumps.

**Media Engine (ME)** — A media subsystem built around a second Allegrex CPU without the VFPU, with its own 2 MB eDRAM. Profiling it requires a cooperating ME-side component.

**NID** — A 32-bit identifier for a PSP library function. The loader resolves library names and NIDs and patches syscall stubs at load time.

**PRX** — A PSP loadable module (analogous to a shared library). Recordings must capture module load addresses and NID/stub mappings for symbolization.

**raylib-psp** — The high-performance raylib fork for PSP. The local checkout is `/home/psp/raylib-psp`; the discussion also calls it raylib4PSP.

**Scratchpad** — 16 KB of fast SRAM on the main CPU, also accessible to the GE.

**PSP-1000 / 2000 / 3000** — Hardware models. PSP-1000 has 32 MB DDR SDRAM and 32 MB NAND; the Slim models (2000/3000) double both to 64 MB. On the 32 MB model the kernel reserves 4 MB main RAM plus 4 MB volatile, leaving about 24 MB for user programs.

**PSP-GPLab** — The graphics and hardware benchmark laboratory. It owns adapters, equivalent workloads, the B01–B30 benchmark suite and the verified rendering-optimization catalog.

**PSPProfiler** — The low-overhead on-device instrumentation SDK. It provides frame, zone, counter, allocation and GE events to the transport.

**PSPLink Next** — The USB communication and remote-debugging project used by Studio. The master plan treats USBHostFS Next as its transport subproject.

**USBHostFS Next** — The host filesystem transport component of PSPLink Next.

**VFPU** — The PSP's vector floating-point unit, part of the main CPU. Profiling it is instrumentation- or sampling-based, not a separate hardware counter. The Media Engine's Allegrex core does not include it.

## Security background

These blocks are documented for orientation only. They are not performance metrics and are not in scope for profiling.

**KIRK** — Hardware cryptographic accelerator inside Tachyon.

**Lepton** — UMD drive controller and decryption SoC.

**SPOCK** — UMD sector-decryption block.

## Measurement terms

**Derived** — Computed from measured values by a documented formula, for example FPS from frame times.

**Estimated** — Inferred rather than directly measured; carries uncertainty and must be displayed as an estimate.

**Instrumentation** — Adding hooks or counters to code to observe it. Accurate for call counts, but changes timing.

**PC sampling** — Periodically recording the program counter to estimate where time is spent. Lower overhead than instrumentation, with sampling skid.

**Sampling skid** — The delay between the event of interest and the captured program counter, which blurs attribution.

**Symbolization** — Mapping addresses to function and source names using ELF/DWARF data. Host-side and build-matched.

**Unavailable** — No validated method exists for this metric on this device/firmware. Never rendered as zero.

## Storage and protocol terms

**CRC-32C** — Castagnoli checksum used for frame and chunk integrity.

**ELF / DWARF** — Executable and debug-information formats used for symbols.

**EBOOT.PBP** — The PSP application container. The embedded executable and build identity matter for reproducible measurement.

**WAL** — SQLite write-ahead log mode, used for crash-safe catalog writes.

**Zstandard (zstd)** — Compression algorithm used per trace chunk.

## Process terms

**HIL** — Hardware-in-the-loop testing on a physical PSP.

**Phase gate** — The checkpoint where a phase's exit criteria are demonstrated.

**Proof / evidence** — A measurement, trace, test result or artifact that demonstrates a claim. Documentation must distinguish evidence from intent.
