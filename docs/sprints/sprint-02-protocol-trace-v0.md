# Sprint 2 — Protocol and Trace v0

> **Status:** Ready (after Sprint 1) · **Phase:** 0 · **Dates:** TBD (one week)
> **Previous:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md) · **Next:** Phase 1 sprint (TBD)

## Goal

Freeze the minimum host↔device and trace contracts, and prove the headless capture → record → replay pipeline with measured overhead.

## Readiness

- Sprint 0 delivers the CMake skeleton, doctest, CLI shell and `usbmark` contract.
- Sprint 1 delivers the measured USB baseline and revised protocol limits.
- The contracts are already drafted:
  - [`../specs/protocol.md`](../specs/protocol.md) — frames, session, device type, flow control.
  - [`../specs/trace-format.md`](../specs/trace-format.md) — chunks, checksums, index, recovery.
  - [`../decisions/0011-trace-format.md`](../decisions/0011-trace-format.md) — custom PSPTRACE container.
  - [`../decisions/0013-telemetry-and-retention-budgets.md`](../decisions/0013-telemetry-and-retention-budgets.md) — provisional rates and retention.
- Decisions adopted:
  - Trace compression: zstd optional per chunk.
  - Simulator determinism: seeded and recorded.
  - Protocol freeze: additive minor versions; breaking changes need an ADR.
- Primary hardware: PSP Street on port 10000. The PSP-1000 is optional for the telemetry spike, not required for the gate.

## Demo

```bash
psp-studio-cli capture --simulator --output build/sim.psptrace --duration 10s --seed 1
psp-studio-cli replay build/sim.psptrace --summary
trace-analyzer verify build/sim.psptrace
```

If the target probe is ready, the same pipeline runs against a minimal telemetry stream on the Street at the measured rate.

## CLI contract

| Command | Acceptance |
|---|---|
| `psp-studio-cli capture --simulator --output <file> --duration <time> --seed <n>` | Writes a valid PSPTRACE with labelled synthetic provenance |
| `psp-studio-cli capture --device psp-street --port 10000 --output <file>` | Captures a minimal hardware telemetry stream |
| `psp-studio-cli replay <file> --summary` | Reopens the trace and prints a deterministic summary |
| `trace-analyzer verify <file>` | Rebuilds the index and compares summaries |
| `psp-studio-cli --version` | Prints version and target information |

The exact flag spelling may change during implementation, but the four operations above are the contract.

## Committed scope

| ID | Task | Owner | Size | State | Acceptance |
|---|---|---|---|---|---|
| S2-01 | Implement frame encode/decode | psp | M | Ready | Magic, version, lengths, CRC and limits; round-trip and malformed-input tests |
| S2-02 | Implement trace writer/reader v0 | psp | M | Ready | Chunks, checksums, index and footer; partial-file recovery |
| S2-03 | Add the simulator source | psp | S | Ready | Deterministic seeded streams with provenance marks, drops and gaps |
| S2-04 | Implement CLI capture and replay | psp | M | Ready | All four operations in the CLI contract work headlessly |
| S2-05 | Minimal target telemetry spike | psp | M | Ready | Street at the measured rate; explicit drop reporting; PSP-1000 optional |
| S2-06 | Measure overhead | psp | M | Ready | Telemetry-only and recorder modes measured against ADR-0013 budgets |
| S2-07 | Freeze protocol/trace v0 | psp | S | Ready | Specs updated; conformance vectors; deferred items listed |
| S2-08 | Run the Phase 0 gate review | psp | S | Ready | Phase 0 exit criteria demonstrated; Phase 1 backlog Ready |

## Protocol/trace review checklist

- [ ] Frame header fields, versioning and maximum sizes are final for v0.
- [ ] Sequence and drop reporting are unambiguous.
- [ ] Provenance is present on every stream and sample.
- [ ] Device type and target-scoped metric identity are final.
- [ ] Trace chunks, index and footer are specified.
- [ ] Partial files are recoverable and marked partial.
- [ ] Compression decision is recorded (zstd optional per chunk).
- [ ] Conformance test vectors exist for every implemented frame type.
- [ ] Unknown major versions fail clearly.
- [ ] The simulator exercises drops, gaps and malformed input.

## Stretch

- Probe the reported `0xBC400000` profiler block for readable counters; record access requirements and whether it works without kernel privileges.
- Add fuzz targets for the frame decoder and trace reader.
- Add a `trace-analyzer verify` command that rebuilds the index and compares summaries.

## Out of scope

- Full telemetry catalogue.
- CPU, GE or memory analysis.
- UI work.
- Long-duration recording; that is Phase 1.
- Vita telemetry.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Sprint 1 baseline unavailable or unstable | Rates are guesses | Block S2-05 on Sprint 1 evidence | Open |
| Protocol scope grows | Phase 0 slips | Freeze only what Phase 1 needs; defer optional frames | Open |
| Trace format over-designed | Delays pipeline | Implement the minimum in `trace-format.md`; add later by version | Open |
| Simulator diverges from real data | False confidence | Reuse normalized record types; replay hardware traces later | Open |
| PSP-1000 low free memory | Probe allocation may fail | Use the primary Street; keep the probe small | Open |
| Overhead exceeds budget | Recorder not viable | Measure early; reduce rate or mark mode as high-cost | Open |

## Decisions needed

| Decision | Adopted | Needed by | ADR |
|---|---|---|---|
| Trace compression | zstd optional per chunk | S2-02 | [ADR-0011](../decisions/0011-trace-format.md) |
| Simulator determinism | Seeded and recorded | S2-03 | Record in testing strategy |
| Protocol freeze exception | Additive minor; breaking needs an ADR | S2-07 | Record in protocol spec |

## Evidence and artifacts

- Measurement file under [`../measurements/`](../measurements/README.md):
- Protocol round-trip and fuzz results:
- Trace recovery test:
- Replay determinism summary:
- Hardware telemetry spike log:
- Phase 0 gate review notes:

## Definition of Done

- [ ] Protocol v0 encode/decode implemented and tested.
- [ ] Trace v0 writer/reader implemented; partial recovery tested.
- [ ] CLI capture/replay works headlessly with the simulator.
- [ ] Trace verify rebuilds the index and matches the summary.
- [ ] Hardware telemetry spike runs on the Street at the measured rate; PSP-1000 optional.
- [ ] Overhead measured and compared with ADR-0013.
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
- [Hardware matrix](../hardware.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Trace decision](../decisions/0011-trace-format.md)
- [Telemetry budget decision](../decisions/0013-telemetry-and-retention-budgets.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Testing strategy](../testing-strategy.md)
- [Measurement policy](../measurements/README.md)
