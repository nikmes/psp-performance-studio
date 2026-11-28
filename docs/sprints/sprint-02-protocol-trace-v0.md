# Sprint 2 — Protocol and Trace v0

> **Status:** Ready · **Phase:** 0 · **Dates:** TBD (one week)
> **Previous:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md) · **Next:** Phase 1 sprint (TBD)

## Goal

Freeze the minimum host↔device and trace contracts, and prove the headless capture → record → replay pipeline with measured overhead.

## Readiness

| Item | State |
|---|---|
| Frame and trace drafts | Reviewed and frozen where they must be: [`../specs/protocol-trace-v0-review.md`](../specs/protocol-trace-v0-review.md) |
| Transport evidence | [`../measurements/2026-11-28-usb-baseline-psp-street.md`](../measurements/2026-11-28-usb-baseline-psp-street.md) and the PSP-1000 file |
| Probe and runner | `target/psp/usbmark` builds; `usbmark` orchestrates a point end to end on both consoles |
| Host tooling | CMake host presets, doctest (27 cases), `scripts/ci-local.sh` |
| Console access | **Requires the user's approval for each use.** See `AGENTS.md` working agreement 14 |
| Primary hardware | Street, port 10000. PSP-1000 optional for the spike |
| Decisions | ADR-0011 (trace format), ADR-0013 (budgets), ADR-0012 (reliability) |

## Fixed decisions

Sprint 1 replaced guesses with measurements. These are settled and must not be re-litigated in this sprint:

| Decision | Value | Source |
|---|---|---|
| Telemetry frame payload | ≤ 64 KiB, a chosen safety margin; 512 KiB transfers were measured working | Protocol §3, transport audit §3 |
| Design budget | 8 MiB/s read, 4 MiB/s write total | Protocol §10 |
| Batching | Mandatory: per-call cost is ~180–260 µs, so per-sample frames waste the link | Measurement file |
| Compression | Host-side only in v0; the device never compresses | ADR-0011, review §4 |
| Trace chunk target | 256 KiB uncompressed, provisional | Review §4 |
| Block-size clamp | The agent clamps every transfer; caller sizes are untrusted | Protocol §3 |
| Failed agent start | Not a clean failure: a failed load can leave a module resident and fill the partition | Transport audit §3 |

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

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S2-01 | Implement frame encode/decode | psp | M | — | Ready | Magic, version, lengths, CRC-32C and class limits enforced; round-trip tests plus malformed input: bad magic, bad header CRC, oversize length, unknown control type, truncated frame |
| S2-02 | Implement trace writer/reader v0 | psp | M | S2-01 | Ready | Chunks, both CRCs, index and the fixed 32-byte footer; `META` prefix honoured; a file truncated mid-chunk opens as partial with a gap |
| S2-03 | Add the simulator source | psp | S | S2-01 | Ready | Seeded deterministic streams with provenance marks, explicit drops and gaps; the same seed replays identically |
| S2-04 | Implement CLI capture and replay | psp | M | S2-02, S2-03 | Ready | All four operations work headlessly; replay reproduces the capture summary bit for bit |
| S2-05 | Minimal target telemetry spike | psp | M | S2-04, S1 evidence | Ready | Street at the measured rate; frames stay under the 64 KiB clamp; drops reported explicitly; **runs only with the user's approval** |
| S2-06 | Measure overhead | psp | M | S2-04 | Ready | Simulator and hardware modes reported against ADR-0013 budgets, with the measurement file linked |
| S2-07 | Freeze protocol/trace v0 | psp | S | S2-05, S2-06 | Ready | Specs carry conformance vectors, the deferred list and the measured limits; the review doc is the record |
| S2-08 | Run the Phase 0 gate review | psp | S | S2-07 | Ready | Phase 0 exit criteria demonstrated with evidence; Phase 1 backlog Ready |

## Implementation order

1. **S2-01 first, with its conformance vectors.** The frame codec is the only artifact every later task depends on, and vectors written afterwards tend to describe the bugs.
2. **S2-02** next: the trace container consumes frames, not raw bytes.
3. **S2-03** before any hardware work, so the pipeline can be proven without a console.
4. **S2-04** wires capture and replay over the simulator; nothing here needs approval.
5. **S2-06 simulator half** immediately after S2-04: overhead of the host pipeline is measurable with no device.
6. **S2-05** last among the code tasks, and only with approval. It depends on S1's measured rates and the probe pattern.
7. **S2-07, S2-08** close the phase.

Every code task except S2-05 is verifiable in local CI. Do not block the sprint on hardware.

## Protocol/trace review checklist

The review document already answers the first seven. The checklist tracks only what remains.

- [x] Frame header fields, versioning and maximum sizes are final for v0 — see [review §2](../specs/protocol-trace-v0-review.md).
- [x] Sequence and drop reporting are unambiguous.
- [x] Provenance is present on every stream and sample.
- [x] Device type and target-scoped metric identity are final.
- [x] Trace chunks, index and footer are specified.
- [x] Partial files are recoverable and marked partial.
- [x] Compression decision is recorded.
- [ ] Conformance test vectors exist for every implemented frame type — delivered by S2-01.
- [ ] Unknown major versions fail clearly — tested in S2-01.
- [ ] The simulator exercises drops, gaps and malformed input — delivered by S2-03.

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
- Kernel-side telemetry collection.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Console access needs approval per use | S2-05 and S2-06 hardware halves can stall | Do every device-free task first; ask once with the full run plan | Accepted |
| A failed module load leaves a module resident | Retries fill the PSP-1000 partition and fail with `0x80020190` | Check `modlist`, reset before retrying | Known |
| Session drift ~10 % | Overhead numbers look unstable across sessions | Measure control and variant in the same session | Known |
| No allocation above ~512 KiB | A 1 MiB staging buffer is impossible | Keep buffers small; chunk above 64 KiB as the protocol requires | Known |
| Protocol scope grows | Phase 0 slips | Freeze only what Phase 1 needs; defer optional frames | Open |
| Trace format over-designed | Delays the pipeline | Implement the minimum in `trace-format.md`; add by version | Open |
| Simulator diverges from real data | False confidence | Reuse the normalized record types; replay hardware traces in Phase 1 | Open |
| Overhead exceeds budget | Recorder not viable | Measure the simulator first; reduce rate or mark the mode high-cost | Open |

## Decisions

| Decision | Adopted | Needed by | Record |
|---|---|---|---|
| Trace compression | zstd optional per chunk, host-side | S2-02 | [ADR-0011](../decisions/0011-trace-format.md) |
| Simulator determinism | Seeded and recorded | S2-03 | `testing-strategy.md` |
| Protocol freeze exception | Additive minor; breaking needs an ADR | S2-07 | Protocol spec |
| Telemetry rate | 60 Hz scalars, 1 kHz events, 30 Hz UI | S2-05 | Protocol §10 |
| Conformance vectors | Committed with the codec, not after | S2-01 | Review §4 |

## Evidence and artifacts

Every row filled before S2-08:

| Artifact | Path |
|---|---|
| Conformance vectors | `tests/` next to the codec test |
| Trace recovery test | `tests/` |
| Replay determinism summary | `tests/` plus a note in this sprint |
| Overhead measurement | `docs/measurements/YYYY-MM-DD-recorder-overhead.md` |
| Hardware spike log | `/home/psp/evidence/usbmark/<date>/` or a new directory |
| Protocol and trace updates | `docs/specs/protocol.md`, `docs/specs/trace-format.md` |
| Phase 0 gate notes | `docs/status.md` plus this sprint |

## Definition of Done

- [ ] Frame codec implemented; round-trip, malformed-input and conformance vectors pass.
- [ ] Trace writer/reader implemented; a truncated file opens as partial with a gap.
- [ ] Replay reproduces a capture summary exactly, twice, on the same input.
- [ ] CLI capture and replay work headlessly with the simulator.
- [ ] Overhead measured for the simulator pipeline and compared with ADR-0013.
- [ ] Hardware telemetry spike runs on the Street at the measured rate, with drops reported and the 64 KiB clamp respected.
- [ ] Protocol and trace specs frozen with the measured limits and a deferred list.
- [ ] Phase 0 gate review completed with linked evidence.
- [ ] Phase 1 backlog Ready.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.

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
- [Protocol and trace v0 review](../specs/protocol-trace-v0-review.md)
- [Transport audit](../transport-audit.md)
- [Hardware matrix](../hardware.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Trace decision](../decisions/0011-trace-format.md)
- [Telemetry budget decision](../decisions/0013-telemetry-and-retention-budgets.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Testing strategy](../testing-strategy.md)
- [Measurement policy](../measurements/README.md)
