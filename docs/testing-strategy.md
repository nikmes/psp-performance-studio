# Testing Strategy

> **Status:** Proposed · **Last updated:** 2026-11-24

One doctest test runs under CTest for the version skeleton. The rest of this document defines the intended verification approach so that the headless core can be trusted before any UI is built.

## 1. Principles

- The core is testable without hardware, without a display and without a network.
- Every measurement path has a synthetic or recorded equivalent.
- Loss, gaps, truncation and unavailable metrics are tested as normal cases, not edge cases.
- A test that needs a PSP is separated from a test that does not, so CI stays useful on a laptop.
- Tests assert provenance, not only values.

## 2. Test layers

| Layer | Scope | Runs |
|---|---|---|
| **Unit** | Ring buffer, time mapping, quality gate, frame parser, trace reader/writer, statistics | Every change, headless |
| **Property/fuzz** | Protocol decoder, trace reader, length handling, malformed metadata | Every change, headless |
| **Golden traces** | Decode → normalize → summarize determinism; snapshot summaries | Every change, headless |
| **Integration** | Simulator → core → recorder → replay → analyzer | Every change, headless |
| **Hardware-in-the-loop** | Real PSP: throughput, capture, crash flush, benchmark | Scheduled or on demand |
| **UI** | Snapshot/state tests, keyboard navigation, DPI, provenance rendering | When UI exists |

## 3. Simulator and replay

- **Simulator** produces deterministic streams with configurable rates, drops, gaps and provenance. It is labelled synthetic at the source and must never be mistaken for hardware data.
- **Replay** feeds stored traces through the same analysis path as live capture.
- **Profiler-block caveat:** PPSSPP does not back the reported `0xBC400000` profiler block. Use the emulator for functional tests, not for validating profiler or timing behavior.
- **Fault injection** covers: corrupted frame, oversized length, missing chunk, truncated tail, clock drift and out-of-order host timestamps.

These let the team build and test the entire pipeline before Phase 1 hardware work is complete.

## 4. Golden data

- Keep small, sanitized traces under `tests/data/` (proposed) for decode and summary tests.
- Large recordings are not committed; use generated or environment-provided fixtures.
- Golden summaries are versioned with the analysis code. An intentional change updates them in the same change and explains why.
- No proprietary game assets in test data.

## 5. Protocol and trace testing

- Round-trip: encode → decode → compare.
- Conformance vectors for each frame type and error code.
- A reference decoder that is independent of the production encoder.
- Fuzzing with memory and time limits.
- Compatibility: current reader opens previous minor versions; rejects incompatible majors with a clear error.
- Trace rebuild: deleting the index still yields the same analysis.

## 6. Hardware-in-the-loop

- A small, stable scenario set per supported model.
- Preflight checks: device present, firmware supported, clock known, link healthy.
- Tests: sustained capture, link reconnect, forced crash, benchmark reproducibility.
- Results include the environment manifest; a hardware test without one is invalid.
- Hardware absence fails the job explicitly; it never reports a silent pass.

## 7. UI testing (when UI exists)

- Provenance rendering: estimated, synthetic, unavailable and stale values are visually and textually distinct.
- CLI/UI parity: the same capture produces the same values in both paths.
- Keyboard-only navigation for primary tasks.
- High-DPI at 100%, 150% and 200%.
- Windows UI Automation smoke test for the main views.
- Color is never the only status signal.

## 8. CI jobs (proposed)

| Job | Trigger | Contents |
|---|---|---|
| `build-headless` | Every change | Compile core and CLI with warnings as errors. |
| `unit-and-fuzz` | Every change | Unit tests, property tests, short fuzz runs. |
| `golden-replay` | Every change | Golden traces, determinism, parser compatibility. |
| `analysis-regression` | Every change | Summaries against stored baselines. |
| `hil-smoke` | Scheduled/on demand | Device preflight, short capture, crash flush. |
| `hil-benchmark` | Scheduled/on demand | Benchmark gate against baseline. |
| `ui-smoke` | When UI exists | Keyboard, DPI, provenance, UIA baseline. |

## 9. Test data policy

- Treat traces as developer artifacts; they may contain application memory.
- Sanitize metadata before committing fixtures.
- Do not commit `ai-memory.db*` or other local tool state.
- Document the origin of every committed fixture.

## 10. Phase mapping

| Phase | Required tests |
|---|---|
| 0 | Unit, protocol/trace round-trip, simulator, headless capture/replay, pinned checkouts |
| 1 | Transport QoS and reconnect, golden replay, drop/gap handling, crash flush, M1 workload |
| 2 | SDK counter correctness, hotpath stability, symbol resolution, code-size view, profiler-block verdict |
| 3 | Capture-size enforcement, stall classification, timeline alignment |
| 4 | Provenance coverage, memory-map correctness, unavailable paths |
| 5 | Adapter equivalence, reproducibility, regression gate, artifact completeness |
| 6 | UI parity, keyboard, DPI, provenance rendering, UIA |
| 7 | ABI compatibility, second front end, release artifacts |
| 8 | Before/after optimization evidence, catalog accuracy, regression baselines |
| 9 | Vita toolchain/build, device identity, capture/replay parity, no PSP regression |

## 11. Not covered yet

- Performance testing of the host UI under extreme update rates.
- Long-duration soak tests beyond the Phase 1 target.
- Multi-device concurrency.
- Security testing beyond protocol fuzzing and command validation.
