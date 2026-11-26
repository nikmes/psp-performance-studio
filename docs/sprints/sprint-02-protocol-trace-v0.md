# Sprint 2 — Protocol and Trace v0

> **Status:** Planned · **Phase:** 0 · **Dates:** TBD
> **Previous:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md) · **Next:** Phase 1 sprint (TBD)

## Goal

Freeze the minimum host↔device and trace contracts, and prove the headless capture → record → replay pipeline with measured overhead.

## Demo

`psp-studio-cli capture --simulator` records a labelled synthetic session, `trace-analyzer` summarizes it, and replay produces identical results. If hardware is ready, the same pipeline runs against a minimal target telemetry stream at the measured rate.

## Committed scope

| ID | Task | Owner | Size | Acceptance |
|---|---|---|---|---|
| S2-01 | Implement frame encode/decode | TBD | M | Magic, version, lengths, CRC and limits; round-trip and malformed-input tests |
| S2-02 | Implement trace writer/reader v0 | TBD | M | Chunks, checksums, index and footer; partial-file recovery |
| S2-03 | Add the simulator source | TBD | S | Deterministic synthetic streams with provenance marks, drops and gaps |
| S2-04 | Implement CLI capture and replay | TBD | M | Capture to trace, reopen, summarize; deterministic output |
| S2-05 | Target telemetry spike | TBD | M | Minimal stream at the measured rate; explicit drop reporting |
| S2-06 | Measure overhead | TBD | M | Telemetry-only and recorder modes measured against the agreed budgets |
| S2-07 | Freeze protocol/trace v0 | TBD | S | Specs updated; decisions and open questions resolved or deferred |
| S2-08 | Run the Phase 0 gate review | TBD | S | Phase 0 exit criteria demonstrated; Phase 1 backlog Ready |

## Protocol/trace review checklist

- [ ] Frame header fields, versioning and maximum sizes are final for v0.
- [ ] Sequence and drop reporting are unambiguous.
- [ ] Provenance is present on every stream and sample.
- [ ] Trace chunks, index and footer are specified.
- [ ] Partial files are recoverable and marked partial.
- [ ] Compression decision is recorded (per chunk, optional).
- [ ] Conformance test vectors exist for every implemented frame type.
- [ ] Unknown major versions fail clearly.

## Stretch

- Probe the reported `0xBC400000` profiler block for readable counters; record access requirements and whether it works without kernel privileges.
- Add fuzz targets for the frame decoder and trace reader.
- Add a `trace-analyzer verify` command that rebuilds the index and compares summaries.

## Out of scope

- Full telemetry catalogue.
- CPU, GE or memory analysis.
- UI work.
- Long-duration recording; that is Phase 1.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| USB baseline unavailable or unstable | Rates are guesses | Block S2-05 on Sprint 1 evidence | Open |
| Protocol scope grows | Phase 0 slips | Freeze only what Phase 1 needs; defer optional frames | Open |
| Trace format over-designed | Delays pipeline | Implement the minimum in `trace-format.md`; add later by version | Open |
| Simulator diverges from real data | False confidence | Reuse the same normalized record types; replay hardware traces later | Open |
| Overhead exceeds budget | Recorder not viable | Measure early; reduce rate or mark mode as high-cost | Open |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Trace compression default | Uncompressed, zstd, adaptive | S2-02 | Record in trace spec |
| Simulator determinism contract | Seeded, recorded, both | S2-03 | Record in testing strategy |
| Protocol freeze exception process | New minor version, ADR, both | S2-07 | Record in protocol spec |

## Evidence and artifacts

- Measurement file under [`../measurements/`](../measurements/README.md):
- Protocol round-trip and fuzz results:
- Trace recovery test:
- Replay determinism summary:
- Phase 0 gate review notes:

## Definition of Done

- [ ] Protocol v0 encode/decode implemented and tested.
- [ ] Trace v0 writer/reader implemented; partial recovery tested.
- [ ] CLI capture/replay works headlessly with the simulator.
- [ ] Hardware telemetry spike runs at the measured rate, if hardware is available.
- [ ] Overhead measured and documented.
- [ ] Protocol and trace specs updated and frozen as v0.
- [ ] Phase 0 gate review completed with evidence.
- [ ] Phase 1 backlog is Ready.
- [ ] `mkdocs build --strict` passes if docs changed.

## Retrospective

### Worked

-

### Did not work

-

### Actions

-

## Links

- [Sprint process](README.md)
- [Phase 0](../phases.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Testing strategy](../testing-strategy.md)
- [Measurement policy](../measurements/README.md)
