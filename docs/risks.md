# Risks

> **Status:** Living · **Last updated:** 2026-11-24

Impact and likelihood are **H**igh, **M**edium or **L**ow. Status is **Open**, **Mitigating** or **Closed**. This register is reviewed at every phase gate.

| ID | Risk | Impact | Likelihood | Mitigation | Status |
|---|---|---|---|---|---|
| R-01 | USB throughput is too low for live telemetry plus bulk capture. | H | M | Measure first in Phase 0; enforce QoS classes; make bulk capture opt-in and bounded. | Open |
| R-02 | The Allegrex exposes no usable performance counters, making CPU/cache metrics estimates. | H | M | Define sampling/instrumentation methods; carry provenance; report unavailable honestly. | Open |
| R-03 | PSPLink requires specific CFW/HEN versions that exclude some users or models. | H | M | Establish a supported matrix in Phase 0; fail clearly; document alternatives. | Open |
| R-04 | PSPLink or the target agent is unstable under sustained capture. | H | M | Soak test; watchdog; bounded buffers; crash-safe recording. | Open |
| R-05 | The crash path cannot flush before the system dies. | H | M | Bounded ring buffer; hard timeout; Memory Stick fallback; mark traces partial. | Mitigating |
| R-06 | Full GE command capture exceeds link capacity. | H | H | Triggered N-frame windows; size estimates; credit gating; refuse oversized captures. | Mitigating |
| R-07 | Custom Direct2D widgets make accessibility expensive and incomplete. | M | H | Treat UIA and keyboard as Phase 6 exit criteria; consider standard controls where appropriate. | Open |
| R-08 | Supporting three native UIs triples UI cost. | M | H | Windows first; defer other front ends; stable C ABI before Phase 7. | Mitigating |
| R-09 | Clock drift or missing timestamps break the unified timeline. | M | M | Store device and host timestamps; estimate offset/drift; test with adversarial clocks. | Mitigating |
| R-10 | Measurement overhead changes the behaviour being measured. | M | M | Measure overhead; show mode cost; opt-in instrumentation; A/B validation. | Open |
| R-11 | Symbol/build mismatch produces wrong function names. | M | M | Build-ID and hash matching; explicit unknown bucket; refuse mismatched symbolization. | Open |
| R-12 | Continuous recording fills the host disk. | M | M | Retention policy; warnings; clean stop; never delete crash evidence silently. | Open |
| R-13 | Synthetic or estimated values are mistaken for measured hardware data. | H | L | Provenance in the data model; UI tests; labelled exports; no bare numbers. | Mitigating |
| R-14 | USB driver installation/signing is difficult on Windows or macOS. | M | M | Document requirements; test installers early; prefer supported libusb/WinUSB paths. | Open |
| R-15 | Scope creeps into a debugger, game engine or store. | M | H | Non-goals in overview and vision; phase gates; explicit ADR for scope changes. | Open |
| R-16 | Qt or other dependencies impose licensing constraints. | L | L | Record licenses; dynamic linking where required; review before distribution. | Open |
| R-17 | The target agent competes with the application for scarce RAM. | M | M | Fixed small budget; configurable ring; report footprint; tune on 32 MB devices. | Open |
| R-18 | Remote Screen and telemetry make each other unusable. | M | M | QoS classes; declared bandwidth; no concurrent bulk by default. | Open |
| R-19 | External hardware documentation is incomplete, stale or wrong for a specific revision. | M | M | Keep sources in `references.md`; cross-check PSDevWiki/uPSPD/Copetti; verify on hardware in Phase 0; record revision. | Mitigating |
| R-20 | The reported `0xBC400000` profiler block is inaccessible, undocumented or not emulated, making a low-overhead counter path unavailable. | H | M | Probe it on hardware in Phase 0; verify privilege and semantics; fall back to sampling; never treat PPSSPP behavior as evidence. | Open |
| R-21 | USB throughput assumptions come from one setup and do not generalize. | M | M | Run the Sprint 1 matrix across packet sizes, directions and concurrency; record host, cable, device and firmware. | Open |
| R-22 | VFPU throughput claims are workload-specific and get mistaken for peak performance. | M | M | Report FLOP/s with the workload and transpose cost; compare like-for-like; keep theoretical peak separate. | Mitigating |
| R-23 | Vita toolchain, transport and privilege model are unproven. | H | M | Run a feasibility spike before Phase 9; keep Vita out of v1; keep the core device-agnostic. | Open |
| R-24 | Dual-target scope creep delays PSP v1. | M | M | PSP-first gate; Vita gets toolchain, stub and protocol identity only until Phase 9. | Mitigating |

## Review questions

At each phase gate, ask:

- Which risks became facts?
- Which mitigations are now implemented and tested?
- Which risks are accepted, and by whom?
- Did a new risk appear from a decision made in the phase?
- Does any risk invalidate a later phase's premise?
