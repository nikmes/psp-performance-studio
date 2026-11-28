# Benchmarking

> **Status:** Draft · **Last updated:** 2026-11-24

This spec defines how a benchmark is configured, executed, recorded and compared so that a result is reproducible and fair. It is not implemented.

## 1. Goals

- Reproduce a result on the same device and firmware within a stated tolerance.
- Compare libraries and SDK versions without hidden advantages.
- Preserve the evidence behind every number.
- Run unattended in CI, with and without hardware.
- Detect a regression after an SDK or library change reliably enough to gate a change.

## 2. Environment contract

Every run records:

| Item | Why |
|---|---|
| Device model and region | Hardware differences and available memory. |
| Motherboard revision, where determinable | Revisions within a model can change memory and firmware behaviour. |
| Firmware version and CFW/HEN identity | Runtime behaviour and clock policy. |
| CPU and GPU clock configuration | Central to frame time. |
| Vsync setting | Changes frame pacing fundamentally. |
| Storage medium (Memory Stick, ISO, hostfs) | I/O variance. |
| Application build ID and ELF/PBP hash | Exact binary. |
| Library and SDK revisions | What is being compared. |
| Symbol file hashes | Reproducible analysis. |
| Plugins and background processes | Sources of variance. |
| Run order | Detects drift across a session. |
| Cooldown/warm-up policy | Thermal and cache state. |

A result missing any of these is marked **incomplete**, not silently accepted.

## 3. Harness

A benchmark definition contains:

- a fixed scene or workload;
- a warm-up phase (frames or seconds) excluded from statistics;
- a measured phase with a fixed frame or duration count;
- a repetition count;
- the capture mode (telemetry, flight recorder, GE capture);
- pass/fail thresholds relative to a baseline.

Execution rules:

- Set clocks explicitly and verify them. If clock control is unavailable, record the actual value and treat comparisons across different clocks as invalid.
- Run libraries in an interleaved order (A/B/A/B) to reduce drift, rather than all A then all B.
- Keep the scene deterministic: fixed seeds, fixed assets, no wall-clock dependence.
- Do not run other capture features that consume the USB link unless the benchmark explicitly includes them.
- Report the variance, not only the mean.

## 4. Statistics

Report at minimum:

- sample count and duration;
- median, p95 and p99 frame time;
- mean and standard deviation or MAD;
- minimum and maximum;
- dropped frames and their causes;
- CPU/GE/USB counters for context.

Rules:

- Averages alone are not a result.
- Comparisons use the same statistic and the same window.
- A difference smaller than the measurement noise is reported as "no significant difference".
- The provisional reproducibility target is a median frame time within ±2% across runs on the same device and firmware; Phase 0 validates or revises it.

## 5. Artifacts

Every run produces an artifact bundle:

```text
run-<id>/
├── manifest.json        # environment, versions, configuration
├── summary.json         # statistics and pass/fail
├── trace.psptrace       # raw recording (or a reference)
├── symbols.json         # symbol references and hashes
└── log.txt              # console and errors
```

- Artifacts are immutable once finalized.
- The catalog links runs to scenarios and baselines.
- A trace may be omitted only if the run explicitly says so; the reason is recorded.
- Sensitive application assets in traces follow the project's artifact-handling rules.

## 6. Baselines and regression gates

- A baseline is a named artifact bundle accepted for a device, firmware, clock and scenario.
- A candidate run compares against the baseline with a configured tolerance per metric.
- A gate fails when the difference exceeds tolerance and the statistical evidence is sufficient.
- A failed gate preserves its trace automatically.
- Baselines are versioned; updating one is an explicit, reviewed action, never an automatic overwrite.
- The report links the exact baseline artifact used.

## 7. CI

Two complementary jobs:

1. **Host-side analysis job** — no hardware. Replays stored traces, checks determinism, validates parsers, runs summary regressions. Runs on every change.
2. **Hardware-in-the-loop job** — a self-hosted runner with a connected PSP. Runs a small, stable scenario set on schedule or on demand. Hardware availability and flakiness are explicit.

Rules:

- Hardware jobs must fail clearly when no device is present; they must not report a pass by skipping silently.
- CI artifacts include the manifest and summary even when the gate fails.
- A flaky benchmark is a bug in the harness or environment, not a reason to widen tolerance indefinitely.

## 8. Microbenchmarks

Microbenchmarks isolate a technique; they are not product benchmarks.

### VFPU 4×4 matrix multiply

This is the **canonical VFPU microbenchmark**; a representative vector workload is added later. See [ADR-0015](../decisions/0015-vfpu-canonical-benchmark.md).

- Run scalar and VFPU modes on the same data.
- Report cycles per operation, effective FLOP/s and scalar→VFPU speedup.
- State whether transpose cost is included; a library may pay transpose-in/transpose-out while inline asm does not.
- Use fixed data, warm-up and multiple repetitions.
- Keep theoretical peak separate from achieved throughput; never present peak as a result.
- Do not compare emulator and hardware numbers as equivalent.

A published [case study](../analysis/psp-neural-networks.md) measured 348 MFLOP/s on a 4×4 workload and a 16.8× scalar→VFPU speedup on real hardware. Reproduce or refute it on our device before using it as a baseline.

## 9. Cross-library comparison

For raylib-psp, PSPSDK GU and PSP-GPLab scenes:

- use the same scene content, resolution and asset set;
- use equivalent feature settings (vsync, filtering, audio);
- state any unavoidable difference and its expected effect;
- measure both frame time and GE counters (draw calls, state changes, primitives) so the comparison explains the difference, not only reports it;
- report per-library versions and build flags.

A comparison that cannot state its environment or its differences is not published as a result.

## 10. Anti-patterns

- Reporting a single run.
- Comparing runs with different clocks, vsync or storage.
- Using a synthetic or replayed result as hardware evidence.
- Cherry-picking the best run.
- Widening tolerance until a regression passes.
- Measuring only FPS and calling it a performance analysis.
- Running Remote Screen or bulk capture during a benchmark without declaring it.

## 11. Open questions

- What is the achievable run-to-run variance on real hardware per model?
- Is Memory Stick or hostfs the fairer storage baseline for I/O-heavy scenes?
- How many repetitions fit a CI time budget without losing statistical power?
- Should clock control be mandatory for every benchmark, or is the device default acceptable for some scenarios?
- Which PSP-GPLab scenes are stable enough to serve as shared references?
