# Measurements and Evidence

> **Status:** Living · **Last updated:** 2026-11-24

This directory holds measured evidence: USB baselines, overhead measurements, benchmark runs and other results that must not be reconstructed from memory. One file per baseline, named `YYYY-MM-DD-<subject>.md`.

Entries exist from the USB baseline onwards; each carries its environment,
provenance and raw artifacts. The newest gates are the Phase 2–6 reviews.

## 1. Rules

- A measurement is not a guess. If a value was estimated, label it **estimated** and explain the method.
- Synthetic data is labelled **synthetic**, even in a measurement file.
- A result without its environment is not reproducible and is not accepted as evidence.
- Raw logs and traces live next to the summary or are linked; do not delete the raw data.
- A failed or noisy run is still evidence. Record it and explain why it was excluded.
- Update the sprint file that produced the measurement.

## 2. Required header

Every measurement file starts with:

| Field | Value |
|---|---|
| Date | |
| Device model | |
| Motherboard revision | |
| Firmware / CFW / HEN | |
| CPU / GPU clock | |
| Storage medium | |
| Host OS and version | |
| PSPLink / USBHostFS revision | |
| Measurement (repository) commit | |
| Checkout commit hashes | |
| Method | |
| Provenance | Measured / Derived / Estimated / Synthetic |
| Raw artifacts | |
| Related sprint | |

## 3. Template

```markdown
# YYYY-MM-DD — Subject

> **Status:** Measured · **Sprint:** NN · **Phase:** N

## Environment

| Field | Value |
|---|---|
| Device | |
| Motherboard revision | |
| Firmware / CFW | |
| Clocks | |
| Storage | |
| Host | |
| PSPLink revision | |
| Repository commit | |
| Checkout hashes | |

## Method

What was run, how many repetitions, what was excluded, and why.

## Results

| Metric | Value | Unit | Notes |
|---|---|---|---|
| | | | |

## Interpretation

What the result means, and what it does **not** support.

## Raw artifacts

- Logs:
- Traces:
- Scripts:

## Provenance

Measured / Derived / Estimated / Synthetic. State any uncertainty.
```

## 4. Naming

```text
measurements/
├── README.md
├── 2026-11-24-usb-baseline.md
├── 2026-12-01-recorder-overhead.md
└── ...
```

Do not use names like `final.md` or `latest.md`. The date and subject make the file stable.

## 5. Where results are used

- Sprint files link the evidence.
- Specs are updated when a measurement changes a limit or method.
- Benchmarks store their own artifact bundles; this directory holds the summary and environment manifest.

## 6. Related documents

- [`../specs/benchmarking.md`](../specs/benchmarking.md) — environment contract and statistics.
- [`../specs/measurement-methods.md`](../specs/measurement-methods.md) — metric definitions and provenance.
- [`../sprints/README.md`](../sprints/README.md) — sprint process.
- [`../references.md`](../references.md) — external sources, as distinct from project measurements.
