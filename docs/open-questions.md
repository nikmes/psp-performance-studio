# Open Questions

> **Status:** Living · **Last updated:** 2026-11-24

Each question names the phase that needs an answer. A question is closed by an ADR or by an accepted spec, not by preference in a chat.

| ID | Question | Options | Recommendation | Needed by |
|---|---|---|---|---|
| Q-01 | Are arbitrary retail binaries in scope, or only homebrew built with PSPSDK and an instrumented runtime? | (a) SDK-built homebrew only; (b) any binary via kernel interception | (a) for v1: reliable, honest and achievable; revisit later. | Phase 0 |
| Q-02 | Is a kernel PRX required for the target agent? | (a) user-mode only; (b) user + optional kernel module | (b): user-mode first, kernel only for exception/scheduling/pool data. | Phase 0 |
| Q-03 | What is the supported PSP model, motherboard revision and CFW/HEN matrix? | Various | Measure in Phase 0; support what can be tested, fail clearly elsewhere. | Phase 0 |
| Q-04 | Is the core an in-process library, a service process, or both? | (a) in-process; (b) service; (c) library plus optional service | (c): library first, service boundary for crash isolation and multi-front-end later. | Phase 1 |
| Q-05 | Sampling or instrumentation for CPU hotpaths? | (a) PC sampling; (b) instrumentation; (c) both | (a) default, (c) opt-in instrumentation; decide with measured overhead in Phase 2. | Phase 2 |
| Q-06 | Custom trace format or an existing trace ecosystem? | (a) custom binary; (b) Perfetto; (c) Chrome trace JSON; (d) hybrid | (a) for the native core with export adapters; validate in Phase 0. | Phase 0 |
| Q-07 | What is the minimum viable host OS baseline? | Windows 10/11; Linux distributions; macOS versions | Windows 10+ first; decide Linux/macOS in Phase 7. | Phase 6 |
| Q-08 | Is Remote Screen in v1? | (a) yes; (b) later; (c) out of scope | (b): it competes with telemetry for USB and needs its own bandwidth budget. | Phase 7 |
| Q-09 | Should the protocol support transport-level retransmission? | (a) yes; (b) drop-and-report only | (b) for telemetry, (a) only if PSPLink exposes a reliable channel for control. | Phase 0 |
| Q-10 | What is the default telemetry rate and ring-buffer size? | Various | Measure in Phase 0; defaults must fit a 32 MB PSP. | Phase 0 |
| Q-11 | Should Studio and PSPProfiler share one target agent? | (a) yes; (b) separate agents; (c) shared core, separate loaders | (a) or (c); two agents will diverge. | Phase 1 |
| Q-12 | Is the 64 MB configuration of PSP-2000/3000 supported? | (a) yes; (b) only default memory | (a) where firmware permits; record the actual pool per session. | Phase 0 |
| Q-13 | What is the licensing and distribution model? | Open source, source-available, commercial | Decide before distributing binaries; record dependency licenses. | Phase 6 |
| Q-14 | Does a plugin API belong in v1? | (a) yes; (b) after 1.0 | (b): a stable ABI is a prerequisite, not a first release feature. | Phase 7 |
| Q-15 | What are the default retention and disk-pressure policies? | Time window, size cap, manual | Time window plus hard size cap; never delete crash evidence silently. | Phase 1 |
| Q-16 | What does the reported profiler block at `0xBC400000` expose, and at what privilege? | Read-only counters, configurable counters, unavailable | Probe on hardware in Phase 0; if usable, prefer it to sampling for CPU/stall counters. | Phase 0 |
| Q-17 | Which VFPU workload should be the canonical microbenchmark? | 4×4 matmul, vector ops, mixed workload | Start with 4×4 matmul (scalar vs VFPU, transpose cost separate), then add a representative vector workload. | Phase 2 |
| Q-18 | What is the Vita transport and privilege model? | VitaShell/udcd, taiHEN plugin, custom agent | Run a feasibility spike before Phase 9; no v1 commitment. | Phase 9 |
| Q-19 | Are metric IDs global or namespaced per target? | Global IDs, per-device namespace | Namespace per `device_type`; the same numeric ID does not imply the same metric. | Phase 0 |

## How to close a question

1. Write an ADR with the options, evidence and consequences.
2. Update the affected spec or phase.
3. Mark the question **Closed** here with a link to the ADR.
4. Update [`memory-map.md`](memory-map.md) if a document was added or moved.
