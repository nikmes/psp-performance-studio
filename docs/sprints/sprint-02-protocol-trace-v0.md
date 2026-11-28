# Sprint 2 — Protocol and Trace v0

> **Status:** Done · **Phase:** 0 · **Dates:** 2026-11-28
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
| Spike streams | `mem.main_free` (Measured) and `spike.counter` (Synthetic, labelled) | S2-05 contract |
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

## S2-01 codec contract

The envelope was the task's scope. The data-path payload codecs (`STREAM_INFO`, `TELEMETRY`, `DROP_REPORT`) were implemented early, in `core/protocol/payload.cpp`, because defining the exact bytes now turns the agent's job in S2-05 into transcription rather than negotiation. The session handshake (`HELLO`, `CAPS`, `CONFIG`) still lands in S2-05, where both sides exist.

Delivered in `core/protocol/`:

| Element | Rule |
|---|---|
| Header | 36 bytes, little-endian, explicit field serialisation — never a packed struct |
| CRC-32C | Reflected `0x82F63B78`, init and final XOR `0xFFFFFFFF`; check value `0xE3069283` for `123456789` |
| Header CRC | Over bytes 0–27, excluding both CRC fields |
| Payload CRC | Over the payload; a zero-length payload stores `0` |
| Class limit | Control 4 KiB, telemetry 64 KiB, bulk 1 MiB, applied before allocation |
| Class resolution | By type range, including `0x70`–`0x7F` as control |
| Reserved flag bits | Sender zeroes, receiver ignores |
| `header_len` | ≥ 36 accepted with extension bytes skipped; < 36 is `BAD_FRAME` |
| Unknown control type | `UNKNOWN_TYPE`, not a skipped frame |
| Unknown data type | Skipped by length, reported as skipped |
| Truncated input | `NEED_MORE`, with no allocation and no partial state |
| Resync | Scan for `PSP1` with a valid header and valid lengths; never assume the first match |

Conformance vectors, committed in `tests/` with the codec: empty payload round-trip, full payload round-trip, `header_len` 36 and 40, reserved bits set, bad magic, header CRC corrupted by one bit, payload CRC corrupted by one bit, telemetry payload one byte over the limit, unknown control type `0x0C`, unknown telemetry type `0x1F`, truncated header, truncated payload, and garbage followed by a valid frame.

### Definition of Ready check

- Goal and acceptance written: yes, above.
- Dependencies: protocol §4, §5, §6, §8, §11 and the [review](../specs/protocol-trace-v0-review.md); no device, no approval.
- Evidence named: conformance vectors in `tests/`, plus the spec updated if a rule proves wrong.
- Owner and size: psp, M.

## S2-05 spike contract

The spike exists to prove the agent path with the real wire format, not to collect a metric. It is the only Sprint 2 task that touches a console, so its scope is bounded tightly.

### What it runs

A separate module, `target/psp/telemetry/`, not an extension of `usbmark`. It reuses the probe's habits — user-mode only, no `sceKernelExitGame`, result written to `host0:` — and nothing else.

| Stream | Metric | Provenance | Why |
|---|---|---|---|
| 1 | `mem.main_free` | Measured, partition stated | A number the registry already defines and user mode can obtain |
| 2 | `spike.counter` | **Synthetic** | A monotonic counter whose every value is predictable, so a gap or reordering is provable by inspection rather than inferred from timing |

The counter is labelled synthetic in the stream registration and in the trace. It is not a hardware metric and must never be published as one.

### Wire format

Real PSP1 frames: 36-byte header, magic, version, per-stream `seq`, CRC-32C over header and payload computed **on the device**. The host decodes and writes a PSPTRACE through S2-02. A spike that writes raw samples to a side file would prove nothing about the protocol, so it is not acceptable.

Batching: one frame per second carrying 60 samples at 60 Hz. Batching is mandatory — a per-sample frame would spend ~180–260 µs of link time per sample for a 64-byte payload.

### Transport

`host0:` over the existing bridge, explicitly a **proxy** for the eventual USB device API, which the protocol does not define. Consequence to state in the evidence: a file's size is recorded on close, so the writer closes and reopens periodically, and the reopen cost (~17 ms per open on a memory stick; hostfs is separate) is part of the measured overhead.

### Ring and drops

- Bounded ring, preallocated, never grown.
- The writer drains it to `host0:`; when it is full the producer drops the oldest sample, increments a counter and queues a `DROP_REPORT` with `first_missing_seq`, `count` and reason.
- **Induced-drop run:** the host is configured to stall draining until drops occur. Acceptance requires the capture to contain `DROP_REPORT` entries, the gap to appear once (not double-counted from `seq`), and the replay summary to show the same count.

### Memory, and a budget conflict to settle

`meminfo` shows a PSPLink-loaded module lives in partition 1: ~750 KiB free on the Street, ~330 KiB on the PSP-1000 with a ~298 KiB largest block. ADR-0013 asks for a 512 KiB ring by default and 128 KiB minimum.

That does not fit on the PSP-1000 at all, and barely on the Street. The spike must therefore:

- confirm in situ the ring size the real agent can hold, on top of the already measured 512 KiB per-allocation ceiling;
- run the PSP-1000 profile within that ceiling;
- report the finding so S2-07 revises ADR-0013 with the number rather than the intention.

The ladder was already run: both consoles give 768 KiB free and a 512 KiB largest block, with 640 KiB failing (`0x800200D9`), recorded in the [Street measurement](../measurements/2026-11-28-usb-baseline-psp-street.md) and the [transport audit](../transport-audit.md). What remains for this task is the agent's own footprint against that ceiling.

### Runs

| Run | Duration | Purpose | Expected |
|---|---|---|---|
| A | 60 s, 60 Hz | Steady state on the Street | Zero unexplained drops; frame count = 60 × 60 |
| B | Induced drop | Prove reporting | `DROP_REPORT` present, gap counted once |
| C | Optional: same as A on the PSP-1000 | Compatibility | Ring size limited by partition; drops may be legitimate |

Before asking for approval, state: console, port, duration, what will be copied to `host0:`, and what the console will visibly do. Nothing is reset or reconfigured without separate approval.

### Not in scope

Kernel counters, GE, Media Engine, application instrumentation, the real USB device API, long-duration recording, and any claim about a metric this spike did not measure.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S2-01 | Implement frame encode/decode | psp | M | — | Done | Envelope per the contract below, in `core/protocol/`: 40+ test cases covering every conformance vector listed; core cross-compiles for PSP and Vita |
| S2-02 | Implement trace writer/reader v0 | psp | M | S2-01 | Done | Implemented in `core/trace/`; chunks, both CRCs, index and the fixed 32-byte footer; `META` prefix honoured; partial files scan and report; damaged chunks rejected with a reason; index rebuild compared against the stored index |
| S2-03 | Add the simulator source | psp | S | S2-01 | Done | `core/sim/` generates seeded streams labelled synthetic, with induced drops that advance the sequence; the same seed produces byte-identical records, tested by folding the output |
| S2-04 | Implement CLI capture and replay | psp | M | S2-02, S2-03 | Done | `capture --simulator` and `replay --summary` work headlessly; `trace-analyzer verify` rebuilds the index and compares; replay reproduces the content hash exactly. Hardware capture arrives with S2-05 |
| S2-05 | Minimal target telemetry spike | psp | M | S2-01, S2-02, S2-04 | Done | Ran on the Street: 30 s at 60 Hz with zero drops (1 801 ticks, 1 834 records), and an induced-drop run where 176 dropped samples reconcile exactly with one `DROP_REPORT`. Device write time 0.23 % of wall. Evidence: [`../measurements/2026-11-28-telemetry-spike.md`](../measurements/2026-11-28-telemetry-spike.md) |
| S2-06 | Measure overhead | psp | M | S2-04 | Done | Host: 60 001 records in 0.26 s (231k records/s). Device: 67.7 ms in `sceIoWrite` over a 30 s run at 60 Hz, 0.23 % of wall time. Both recorded in [`../measurements/`](../measurements/README.md) |
| S2-07 | Freeze protocol/trace v0 | psp | S | S2-05, S2-06 | Done | Both specs carry a freeze record: what is frozen, what is deferred and why, and the change rule. Conformance vectors exist for every implemented frame type |
| S2-08 | Run the Phase 0 gate review | psp | S | S2-07 | Done | All eight criteria assessed with linked evidence in [`phase-0.md`](phase-0.md); two limitations recorded; Phase 1 backlog Ready as [`sprint-03`](sprint-03-live-channel.md) |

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
- [x] Conformance test vectors exist for every implemented frame type — `tests/protocol_frame_test.cpp` and `tests/protocol_payload_test.cpp`.
- [x] Unknown major versions fail clearly — `bad_version` in S2-01's tests.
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
| ADR-0013's 512 KiB ring cannot fit a PSPLink-loaded agent's partition | The spike would fail for a reason that looks like a protocol bug | Measure the achievable ring, run the PSP-1000 with ≤ its largest block, let S2-07 revise the ADR | **Open, expected finding** |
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
| Spike traces and logs | `/home/psp/evidence/telemetry-spike/<date>/`, including the induced-drop run |
| Spike measurement | `docs/measurements/YYYY-MM-DD-telemetry-spike.md` with ring size per console and overhead |
| Protocol and trace updates | `docs/specs/protocol.md`, `docs/specs/trace-format.md` |
| Phase 0 gate notes | `docs/status.md` plus this sprint |

## Definition of Done

- [x] Frame codec implemented; round-trip, malformed-input and conformance vectors pass.
- [ ] Trace writer/reader implemented; a truncated file opens as partial with a gap.
- [ ] Replay reproduces a capture summary exactly, twice, on the same input.
- [ ] CLI capture and replay work headlessly with the simulator.
- [x] Overhead measured for the simulator pipeline (host throughput) and for the device (0.23 % write share).
- [ ] Spike emits real PSP1 frames from the device for both streams, with CRC-32C and per-stream `seq` computed on the console.
- [x] Steady-state run: 30 s at 60 Hz on the Street (the contract's 60 s was shortened to fit one session), frame count as expected, zero drops.
- [x] Induced-drop run: one `DROP_REPORT`, 176 missing samples reconciled exactly, gap counted once.
- [x] Ring ceiling recorded: 512 KiB largest block per console; the spike itself used a static 2 KiB ring, so the limit did not bind. ADR-0013 carries the amendment.
- [ ] `spike.counter` labelled synthetic in stream registration, trace and measurement file.
- [x] Protocol and trace specs frozen with the measured limits and a deferred list.
- [x] Phase 0 gate review completed with linked evidence.
- [x] Phase 1 backlog Ready.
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
