# Specifications

> **Status:** Living · **Last updated:** 2026-11-24

Specs are the normative contracts of the project. They are drafts until the phase that depends on them accepts them. An accepted spec outranks prose and the original memo; an accepted ADR outranks a spec.

## Index

| Spec | Owns | Status |
|---|---|---|
| [`protocol.md`](protocol.md) | Host↔device framing, session lifecycle, telemetry schema, flow control, error handling | Draft v0.1 |
| [`measurement-methods.md`](measurement-methods.md) | Metric definitions, acquisition methods, overhead, fidelity, provenance, fallbacks | Draft |
| [`trace-format.md`](trace-format.md) | Recording container, chunks, compression, index, crash safety, catalog, replay | Draft v0.1 |
| [`target-runtime.md`](target-runtime.md) | PSP-side agent, privilege, memory budget, threads, crash handling, firmware matrix | Draft |
| [`benchmarking.md`](benchmarking.md) | Environment contract, harness, statistics, artifacts, baselines, CI | Draft |

## Rules

- One topic per spec.
- Normative language is intentional: `must`, `must not`, `should`.
- Every limit and version has a reason, or is marked for validation.
- Unknown or provisional values are labelled, not presented as settled.
- A spec change that alters a decision requires an ADR.
- Add every new spec to this index and to [`../memory-map.md`](../memory-map.md).

## Not yet written

- Protocol conformance test vectors.
- Trace format formal grammar and reference reader.
- Symbol pipeline (ELF/DWARF, PRX load addresses, build matching).
- UI component specification (per-widget behaviour, layout tokens, final typography); direction is in [`../ui.md`](../ui.md).
- Remote Screen integration and bandwidth contract.
- Plugin/extension API.
