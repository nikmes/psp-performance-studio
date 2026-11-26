# External References

> **Status:** Living · **Last updated:** 2026-11-24

External sources are evidence, not project decisions. This page records which references the project trusts for hardware background, what each is good for, and which maintained documents they inform. A hardware fact still has to be validated on the target device before it becomes a measured claim.

## 1. Rules

- Cite the source when a fact comes from outside the project.
- Distinguish **documented** from **verified on hardware**.
- Prefer primary technical sources over summaries, and summaries over forum posts.
- Wiki pages can be incomplete or stale; record the date checked.
- Respect source licenses; link, do not copy large extracts.
- If a live site blocks automated access, record the archive link and note the block.
- Do not turn a reference into a decision. Decisions belong in [`decisions/`](decisions/README.md).

## 2. Reference shelf

| Reference | Best for | Confidence and caveats |
|---|---|---|
| [PSDevWiki — PSP](https://www.psdevwiki.com/psp/) | Motherboard revisions (TA-079 through TA-097 family), pinouts, memory maps, hardware registers, security/exploit history | Comprehensive community wiki (138 articles at check time). The live site returns an HTTP 403 Cloudflare challenge to automated fetches; use a browser. The [archived main page](https://web.archive.org/web/20260709162727/https://www.psdevwiki.com/psp/) was read on 2026-11-24. |
| [Copetti — PlayStation Portable Architecture](https://www.copetti.org/writings/consoles/playstation-portable/) | Orientation and architecture: Tachyon SoC, dual Allegrex, GE and Media Engine memory, GPU pipeline, audio, security | High-quality technical analysis with diagrams and sources. Best for understanding; not a register-level reference. Checked 2026-11-24. |
| [uPSPD — unofficial PSP documentation](https://uofw.github.io/upspd/) | Hardware components, memory-mapped registers, cache behaviour, SysCon/battery communication, kernel/firmware modules | Maintained with the uOFW reverse-engineering project. Work in progress; check page dates and cross-check with PSDevWiki. |
| [PSP Reverse Engineering HQ](https://psp-re.github.io/) | Quick-start guides, reverse-engineering workflows, tools, blog posts | Community hub run by @sajattack and the PSP Homebrew Discord. Useful for method, not normative for hardware facts. |
| [Retro Reversing — Official Sony PSP SDK](https://www.retroreversing.com/pspsdk) | Structure, tools and documentation layout of Sony's original SDK | Historical/archival; checked 2026-11-24. Covers SDK 1.5.0 and 6.6.0, ProDG, docs and samples. Useful for symbol and build background; not a runtime reference. The supplied `/official-sony-psp-sdk` slug returns 404; `/pspsdk` is the live article. |
| [Retro Reversing — Official PSP Development Kit](https://www.retroreversing.com/official-psp-devkit) | Original development hardware and kit context | Historical/archival. Checked 2026-11-24. |
| [PPSSPP source](https://github.com/hrydgard/ppsspp) | Practical reference for undocumented GE commands, timing quirks, syscall behaviour and debugger implementation | An emulator, not hardware. HLE behaviour can differ from a real PSP; use it to form hypotheses, then verify on device. |
| [Squeezing FLOPS out of a PlayStation Portable](https://skhattak.dev/posts/psp-neural-networks/) | VFPU matrix math, I-cache geometry, USBHostFS throughput, profiler registers, audio and Rust tooling | Detailed real-hardware project write-up. Useful as a case study and hypothesis source; single project, not a hardware specification. Checked 2026-11-25. |

### Tooling and inspiration from the discussion

These are cited in the project discussion as UI, profiling or transport references. They are not separate vendor documentation for the PSP; verify before relying on them.

| Reference | Best for |
|---|---|
| [TMOG](https://tmog.org/) | Native UI architecture, instrument-panel aesthetic, Flight Recorder concept |
| [Tracy](https://github.com/wolfpld/tracy) | Timeline, flame graph and large trace dataset design |
| [Perfetto](https://github.com/google/perfetto) | Trace visualization and export target |
| [RenderDoc](https://github.com/baldurk/renderdoc) | Frame debugger and capture workflow inspiration |
| [libusb](https://github.com/libusb/libusb) | Host-side USB transport |
| [Dear ImGui](https://github.com/ocornut/imgui) / [ImPlot](https://github.com/epezent/implot) | Internal diagnostic tools and rapid prototypes |

## 3. Verified hardware facts used by this project

These facts are documented by the sources above and are reflected in the maintained docs. They are still subject to on-device verification in Phase 0.

| Fact | Source | Status |
|---|---|---|
| The SoC is called **Tachyon** and contains the main CPU, GE and security blocks. | [Copetti](https://www.copetti.org/writings/consoles/playstation-portable/) | Documented |
| **Allegrex** is a MIPS32 4K-derived core running from 33 MHz to 333 MHz. | Copetti | Documented |
| Allegrex has a 7-stage pipeline and **32 KB of L1 cache**: 16 KB instruction + 16 KB data. | Copetti | Documented |
| The main CPU has **16 KB of scratchpad SRAM**. | Copetti | Documented |
| The **Media Engine** contains a second Allegrex CPU, without the VFPU, plus its **own 2 MB eDRAM**. | Copetti | Documented |
| The **GE** has **2 MB of eDRAM** used for framebuffer, z-buffer and texture storage. | Copetti | Documented |
| PSP-1000 has **32 MB DDR SDRAM** and **32 MB NAND**. The Slim models double both to **64 MB**. | Copetti | Documented |
| On the 32 MB model the kernel reserves **4 MB main RAM + 4 MB volatile**, leaving about **24 MB for user programs**. | Copetti | Documented; re-check the 64 MB split per firmware |
| Security blocks include **KIRK** (cryptographic accelerator), **Lepton** (UMD controller/decryption) and **SPOCK** (UMD sector decryption). | Copetti | Documented; background only, not performance metrics |
| A profiler register block is reported at **`0xBC400000`**. | [skhattak.dev case study](https://skhattak.dev/posts/psp-neural-networks/) | Reported; verify access, semantics and privilege; PPSSPP does not back it |
| USB throughput and latency. | Project assumption | **Unverified**; measure with `usbmark` in Phase 0 |

### 3.1 Case-study observations

These come from a single project and are hypotheses until reproduced on our hardware.

| Observation | Detail | Status |
|---|---|---|
| I-cache geometry | 16 KiB, 2-way, 64-byte lines; 128 sets; 16 instructions per line | Reported; verify |
| VFPU register file | 128 32-bit registers, eight primitive 4×4 matrices | Reported; verify |
| VFPU timing | `vmmul.q` about 16 cycles throughput, about 22 cycles latency | Reported; verify |
| VFPU throughput | 348 MFLOP/s on a 4×4 workload; about 3.2 GFLOP/s theoretical peak | Measured on one setup; verify |
| VFPU enablement | Requires `THREAD_ATTR_VFPU` | Reported; verify |
| USBHostFS blocks | 64 KiB maximum read, 1 MiB maximum write | Reported; verify |
| USB throughput | 22.81 MiB/s read, 14.90 MiB/s write for a 4 MiB transfer | One setup; measure ours |
| Cache before DMA | `sceKernelDcacheWritebackRange` before USB DMA | Reported; verify |
| Profiler block | `0xBC400000`; not backed by PPSSPP | Reported; verify on hardware |
| No MMU / loader stubs | PRX loader resolves library names and NIDs and patches syscall stubs at load time | Reported; verify |
| User-mode audio | `sceAudioInputBlocking` worked in user mode on modern CFW | Reported; verify per firmware |

## 4. Which documents use which reference

| Reference | Maintained documents |
|---|---|
| PSDevWiki | [`specs/measurement-methods.md`](specs/measurement-methods.md) (memory maps, registers), [`specs/target-runtime.md`](specs/target-runtime.md) (motherboard revisions, firmware), [`project-overview.md`](project-overview.md) |
| Copetti | [`project-overview.md`](project-overview.md), [`specs/measurement-methods.md`](specs/measurement-methods.md), [`architecture.md`](architecture.md), [`glossary.md`](glossary.md) |
| uPSPD | [`specs/target-runtime.md`](specs/target-runtime.md), [`specs/measurement-methods.md`](specs/measurement-methods.md) |
| PSP Reverse Engineering HQ | [`specs/target-runtime.md`](specs/target-runtime.md), [`risks.md`](risks.md) |
| Retro Reversing | Future symbol pipeline, [`specs/target-runtime.md`](specs/target-runtime.md) |
| PPSSPP | [`specs/measurement-methods.md`](specs/measurement-methods.md) (GE commands, timing hypotheses), [`specs/trace-format.md`](specs/trace-format.md) |
| skhattak.dev case study | [`analysis/psp-neural-networks.md`](analysis/psp-neural-networks.md), [`specs/measurement-methods.md`](specs/measurement-methods.md), [`specs/benchmarking.md`](specs/benchmarking.md), [`specs/target-runtime.md`](specs/target-runtime.md), [`risks.md`](risks.md) |

## 5. Corrections captured here

- The project previously described "2 MB eDRAM" as if there were a single pool. There are **two separate 2 MB eDRAM pools**: one for the GE and one for the Media Engine.
- The L1 cache split is now stated as **16 KB instruction + 16 KB data**, not merely "small".
- The Allegrex clock range is **33–333 MHz**, not only the 222/333 MHz operating points used by applications.
- The Slim models double **NAND and SDRAM** to 64 MB each.
- The RetroReversing SDK reference was corrected from the unsupported `/official-sony-psp-sdk` slug to [`/pspsdk`](https://www.retroreversing.com/pspsdk).
- PSDevWiki blocks automated fetches; the archive link is recorded rather than treating the 403 as a dead source.
- The "no performance counter" assumption is refined: a profiler register block at `0xBC400000` is reported by a case study, but its access and semantics remain unverified and PPSSPP does not emulate it.

## 6. Verification log

| Source | Date | Result |
|---|---|---|
| PSDevWiki, live | 2026-11-24 | HTTP 403 Cloudflare challenge; no content served to the automated client |
| PSDevWiki, archive | 2026-11-24 | HTTP 200; main page content read (138 articles; Hardware, Motherboards and Cache sections present) |
| Retro Reversing `/official-sony-psp-sdk` | 2026-11-24 | HTTP 404 |
| Retro Reversing `/pspsdk` | 2026-11-24 | HTTP 200; "Official Sony PSP SDK" content read |
| Retro Reversing `/official-psp-devkit` | 2026-11-24 | HTTP 200; title verified |
| Copetti PSP Architecture | 2026-11-24 | HTTP 200; CPU, cache, memory and security details read |
| uPSPD | 2026-11-24 | HTTP 200; documentation landing page read |
| PSP Reverse Engineering HQ | 2026-11-24 | HTTP 200; landing page read |
| PPSSPP GitHub | 2026-11-24 | HTTP 200; repository page read |
| skhattak.dev — PSP neural networks | 2026-11-25 | HTTP 200; full article read |

## 7. Maintenance

When adding a reference:

1. Add it to the shelf with its best use and caveats.
2. Record the date checked and whether it was live or archived.
3. If it changes a hardware fact, update the owning spec and this page.
4. If it changes a product decision, write an ADR instead.
