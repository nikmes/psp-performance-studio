# Protocol and Trace v0 Review

> **Status:** Accepted · **Last updated:** 2026-11-28
> **Owner:** Sprint 0, task S0-07
> **Reviews:** [`protocol.md`](protocol.md) draft v0.1, [`trace-format.md`](trace-format.md) draft v0.1
> **Related:** [ADR-0002](../decisions/0002-host-side-recording.md), [ADR-0004](../decisions/0004-measurement-provenance.md), [ADR-0011](../decisions/0011-trace-format.md), [ADR-0012](../decisions/0012-transport-reliability.md), [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md)

This review freezes the parts of the two drafts that must not move once code is written against them, fixes five ambiguities that would otherwise be resolved by accident in the first implementation, and closes the open questions that the existing decisions already answer. Items that genuinely need hardware evidence stay open and are named as such.

## 1. Arithmetic and framing checks

Checked by hand against the field tables:

| Check | Result |
|---|---|
| Protocol header: 4 + 1 + 1 + 1 + 1 + 2 + 2 + 4 + 8 + 4 + 4 + 4 | 36 bytes, matches the stated fixed size |
| `header_crc32c` covers "the preceding 28 bytes" | 36 − 8 (both CRC fields) = 28, consistent |
| Trace record header: 2 + 2 + 2 + 8 + 8 + 4 + 1 + 1 + 2 | 30 bytes, no padding needed for little-endian packed encoding |
| Chunk `uncompressed_len` as u32 | 4 GiB ceiling, far above any legitimate chunk |

Framing is sound: a receiver that validates `magic` plus the header CRC cannot be desynchronised by payload bytes containing `PSP1` with useful probability, and lengths are validated before allocation in both specs.

## 2. Ambiguities to close before implementation

### 2.1 A compressed frame declares no codec and no uncompressed size

`flags` bit 3 says "compressed payload" and §12 says "compression is applied per bulk chunk with a declared uncompressed size limit", but the frame header has no codec field and no uncompressed length. A decoder therefore cannot distinguish zstd from anything else, and cannot refuse a decompression bomb without an arbitrary cap.

**Adopted:** v0 has exactly one codec, zstd. A frame with `flags` bit 3 set must begin its payload with a little-endian `u32 uncompressed_len` that the receiver validates against the class limit (4 KiB / 64 KiB / 1 MiB) before decompressing. Any other leading byte pattern is `ERROR(BAD_FRAME)`. A future codec requires a new flag bit and a minor-version bump.

### 2.2 `ACK` carries only `seq`, which is ambiguous across streams

`seq` is defined per stream, control uses `stream_id = 0`, and `ACK` says it "acknowledges a specific `seq`". Two streams can legitimately hold the same `seq` at the same moment.

**Adopted:** `ACK` is addressed by the pair (`stream_id`, `seq`). Control frames use `stream_id = 0`. An `ACK` for an unknown `stream_id` is `ERROR(BAD_CONFIG)`, not a silent drop.

### 2.3 `HEARTBEAT_ACK` does not carry the clock sample needed to estimate offset

The lifecycle uses `HEARTBEAT`/`HEARTBEAT_ACK` for "clock sample", and §4 says the device clock method is recorded in session metadata, but no payload is specified, so there is nothing to compute an offset from.

**Adopted:** `HEARTBEAT` payload is `t1_host_send_us` (u64, host monotonic). `HEARTBEAT_ACK` payload is `t1_host_send_us` (u64, echoed), `t2_device_recv_us` (u64), `t3_device_send_us` (u64). The host pairs the echo with its own `t4_host_recv_us` and stores the resulting offset and round-trip estimate in session metadata. Without the echo the sample is unusable; the host must not guess an offset.

### 2.4 The trace metadata block has no length and no start marker

The container layout puts "a sequence of typed records" between the file header and chunk 0, but nothing states how many bytes that occupies, so a reader cannot find chunk 0 without assuming a scan.

**Adopted:** the metadata block is prefixed with a 12-byte header: `magic` `META`, `metadata_len` u32, `metadata_crc32c` u32. The first chunk begins at `header_len + 12 + metadata_len`.

### 2.5 The footer cannot be located by a tail read

`index_offset` lives in the footer, which lives at the end of the file, and the footer's size and position are unstated; a reader would have to scan the file to find the index.

**Adopted:** the footer is a fixed **32 bytes at the end of the file**, starting with magic `FTR!`, and carries `footer_crc32c` over its first 28 bytes. A reader that sees `FTR!` within the last 32 bytes and validates the CRC has a finalized file; anything else is a partial recording (unchanged rule: partials open and are marked partial).

## 3. Decisions confirmed, not reopened

| Draft statement | Confirmation |
|---|---|
| `device_type` scopes metric semantics (§8) | Keep. Metric IDs are target-scoped pairs `(device_type, metric_id)`. This is the identity rule; no further namespacing is introduced. |
| No generic retransmission (§10) | Keep, per ADR-0012. Control may use bounded ACK/retry; telemetry and bulk drop and report. |
| Drop reports are authoritative over `seq` gaps (§9) | Keep. One gap, one report; no double counting. |
| Trace stores normalized records, not raw frames (§3.4) | Keep. Normalisation happens once, at capture. |
| Trace is immutable, chunk-compressed, crash-safe (§1, §5) | Keep. `.partial` → fsync → rename, never overwrite a finalized trace. |
| Recorder is host-side (ADR-0002) | Keep. The PSP never writes a `.psptrace` file; it streams and may fall back according to its ring budget. |

## 4. Open questions closed

These were listed in `protocol.md` §13 and `trace-format.md` §10. Each is now either answered by an existing decision or deliberately deferred with a stated boundary.

| Question | Resolution | Basis |
|---|---|---|
| Is zstd practical on the PSP? | Moot for v0. The recorder is host-side, so compression runs on the host only. The device advertises the `compression` capability only when it can receive compressed control payloads, which v0 does not require. | ADR-0002 |
| Are metric IDs globally unique or namespaced? | Target-scoped pair; already answered in §8. The question contradicted the spec text and is removed. | Protocol §8 |
| Should `EVENT` and `TELEMETRY` share sequence space? | No. Sequence is per `stream_id`, and events belong to an event stream. This keeps gap detection per stream and matches the sample-record `seq` field. | Protocol §9 |
| Multi-device sessions: one namespace per device or global? | Out of scope for v1. One session = one device. A recording carries one `device_type`. If multi-device ever lands, the trace gains device namespaces before the protocol does. | ADR-0007 |
| Should raw frames be stored beside normalized records? | No. A capture-side debug log is a separate file, outside the trace container. The trace stays replay-stable. | Trace §3.4 |
| What chunk size balances compression and seek latency? | Provisional target **256 KiB uncompressed per chunk**, validated in Sprint 2/3 against a real recording. Seek cost is one chunk decode plus index lookup. | Provisional |
| Should the catalog store derived summaries? | No. The catalog is rebuildable; summaries are recomputed on demand and cached in memory only. | Trace §6 |
| Conformance test vectors and a reference decoder | Committed deliverable of [`sprint-02`](../sprints/sprint-02-protocol-trace-v0.md): vectors in `tests/` covering header CRC, resync, truncated frames, partial traces and gap representation, plus a minimal reference decoder used by the tests. | Sprint 2 |
| Exact PSPLink/USBHostFS device API constraints | Remains open, owned by [Sprint 1](../sprints/sprint-01-usb-baseline.md). The protocol is written to tolerate an unknown packet size, so no framing decision depends on it. | Sprint 1 measurement |
| Whether transport-level retransmission exists | Answered: assume it does not. Bounded ACK/retry for control only. | ADR-0012 |
| Vita agent authentication and pairing | Phase 9. `device_type = 2` stays reserved and unimplemented until then. | ADR-0006, ADR-0007 |

## 5. What is deliberately still unfrozen

- The provisional rates in protocol §10 (60 Hz scalars, 1 kHz events, 30 Hz UI) and the ring budgets.
- The 256 KiB chunk target.
- Any decision that requires a measured USB figure: achievable throughput, burst loss behaviour, and whether credit-based flow control is needed at all or is over-engineering for a 60 Hz telemetry load.

Those are answered by Sprint 1 evidence, not by review. Writing code against the frozen parts does not wait for them, because the frame layout does not depend on the rates.

## 6. Consequence for Sprint 2

Sprint 2 can now implement framing, CRC-32C, resync and the trace container without revisiting these five ambiguities. The freeze checklist in [`sprint-02-protocol-trace-v0.md`](../sprints/sprint-02-protocol-trace-v0.md) should reference this document rather than restating it.
