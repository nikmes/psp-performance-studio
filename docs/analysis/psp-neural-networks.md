# Case Study — PSP Neural Networks

> **Status:** Reference study · **Reviewed:** 2026-11-25 · **Source:** [Squeezing FLOPS out of a PlayStation Portable](https://skhattak.dev/posts/psp-neural-networks/)

A project write-up about running BirdNET inference on real PSP hardware. It covers VFPU matrix math, I-cache geometry, USB throughput, profiler registers, audio capture and Rust tooling. It is a **single-project case study**, not a hardware specification; its numbers are hypotheses for Studio until reproduced on our own device and firmware.

## 1. Why it matters

The article provides concrete, measured data on problems Studio is designed to explain:

- how much the VFPU actually buys over scalar code;
- how instruction-cache footprint affects hot code;
- what USBHostFS transfers look like in practice;
- whether the PSP profiler registers are usable;
- where emulator behavior diverges from hardware.

## 2. Reported measurements

| Measurement | Value | Context |
|---|---|---|
| Scalar 4×4 matrix multiply | 48,024 µs / 10,000 calls | Real PSP |
| VFPU 4×4 inline-asm multiply | 2,853 µs / 10,000 calls | Real PSP |
| Scalar→VFPU speedup | 16.8× | Real PSP |
| Effective VFPU throughput | 348 MFLOP/s | Derived from the 4×4 workload |
| VFPU theoretical peak | ~3.2 GFLOP/s | Cited as headroom, not achieved |
| USBHostFS read | 22.81 MiB/s | 4 MiB in 175 ms, 64 KiB blocks |
| USBHostFS write | 14.90 MiB/s | 4 MiB in 268 ms |

Do not treat these as universal limits. The device model, firmware, host controller, cable and host load are not all specified, and USB throughput varies with all of them.

## 3. Techniques observed

### VFPU
- 128 32-bit registers, treated as eight primitive 4×4 matrices.
- Sub-vectors and sub-matrices cannot cross primitive matrix boundaries; some instructions require non-overlapping inputs and outputs.
- VFPU is naturally column-major while C arrays are row-major. A library implementation may pay transpose-in/transpose-out costs; an inline-asm implementation can load and store row-major data directly.
- Reported `vmmul.q` throughput is about 16 cycles and latency about 22 cycles.
- VFPU instructions require `THREAD_ATTR_VFPU`; without it the first instruction raises “Coprocessor unusable”.

### Instruction cache and code size
- The Allegrex I-cache is reported as 16 KiB, 2-way set-associative, 64-byte lines: 256 lines, 128 sets, 16 instructions per line.
- Removing dead guards and zero-fill paths reduced `mat_mul` from 172 to 124 bytes, fitting it in two cache lines instead of three.
- `__builtin_unreachable` removed branches that were impossible for the benchmark’s positive dimensions.
- Loop unrolling was deliberately rejected: the delay slot already overlapped work, MIPS32 has no `madd.s`, and unrolling increased code size and register pressure.

### USB and I/O
- USBHostFS reports a 64 KiB maximum read block and a 1 MiB maximum write block.
- Before DMA, the driver calls `sceKernelDcacheWritebackRange` so USB does not read stale dirty-cache data.
- The author measured 4 MiB transfers on real hardware and recorded both bandwidth and elapsed time.

### Profiler registers
- The article reports a profiler register block at **`0xBC400000`**.
- PPSSPP does not back this block; calling `pspDebugProfilerEnable` under the emulator crashed.
- The author therefore used `sceKernelGetSystemTimeLow` around loops for emulator timing.

### Other findings
- User-mode audio capture worked on modern CFW with `sceAudioInputBlocking`; the older kernel-module recorder was not required.
- PSP error codes follow `0x8XYYNNNN`; `0x8001XXXX` maps to POSIX errno values.
- Rust is viable through `cargo-psp`, but the project remained a C++/C measurement engine here.

## 4. What Studio should adopt

- Add a **VFPU 4×4 matrix multiply microbenchmark** to the benchmark suite, with scalar and VFPU modes and transpose cost reported separately.
- Add **code-size / I-cache footprint** analysis to the CPU profiler: bytes and cache lines per function, derived from the ELF, not presented as a runtime counter.
- Use **64 KiB read / 1 MiB write** as the starting USBHostFS block sizes in `usbmark`, then measure the real matrix.
- Investigate the **`0xBC400000` profiler block** as a possible low-overhead counter source, with privilege and firmware checks.
- Record the **PPSSPP caveat**: emulator timing and profiler behavior are not hardware evidence.
- Model VFPU performance as **workload throughput**, not theoretical peak.

## 5. What must be verified

- Device model, motherboard revision, firmware/CFW and clocks for every number above.
- Whether the `0xBC400000` block is readable, what it measures, and at what privilege.
- Whether the I-cache geometry and VFPU cycle estimates hold on our hardware.
- USB throughput across host controllers, cables, packet sizes and concurrent control traffic.
- Whether the VFPU speedup reproduces in a PSPSDK/C++ build, not only in the author’s toolchain.

## 6. Work items suggested

| Item | Where |
|---|---|
| Add 64 KiB / 1 MiB block sizes and 4 MiB transfer cases to `usbmark` | [Sprint 1](../sprints/sprint-01-usb-baseline.md) |
| Probe the `0xBC400000` profiler block and record access requirements | Phase 0 / Phase 2 |
| Add VFPU 4×4 microbenchmark and code-size view | Phase 2 |
| Add `THREAD_ATTR_VFPU` and cache-writeback checks to target runtime | [Target runtime](../specs/target-runtime.md) |
| Add PPSSPP timing caveat to testing strategy | [Testing strategy](../testing-strategy.md) |

## 7. Links

- [Reference analysis index](README.md)
- [Checkout matrix](../checkouts.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Benchmarking](../specs/benchmarking.md)
- [Target runtime](../specs/target-runtime.md)
- [Risks](../risks.md)
- [Open questions](../open-questions.md)
