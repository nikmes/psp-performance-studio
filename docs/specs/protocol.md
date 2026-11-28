# Host↔Device Protocol

> **Status:** **Frozen v0** · **Last updated:** 2026-11-28

This is the intended wire contract between the host core and the PSP target agent. It is not implemented. The layout may change before v0 is frozen in Phase 0.

## 1. Scope

Covers:

- framing and integrity;
- session lifecycle and version negotiation;
- capability advertisement;
- telemetry stream registration and sample encoding;
- flow control and priority classes;
- error reporting and recovery.

Does not cover:

- the PSPLink USB device API itself;
- file transfer semantics (owned by PSPLink Next / USBHostFS Next);
- trace file layout (see [`trace-format.md`](trace-format.md));
- metric definitions (see [`measurement-methods.md`](measurement-methods.md)).

## 2. Design goals

- Work over a stream-like USB transport with no assumption of low latency.
- Never block the PSP application waiting for the host.
- Make loss visible: sequence gaps and drop reports are normal protocol events.
- Allow additive evolution without breaking older agents.
- Keep control traffic small and always ahead of bulk data.
- Validate every length before allocating.

## 3. Transport assumptions

- The link provides an ordered byte stream, but may stall, disconnect or reset.
- Throughput and latency are unknown until measured in Phase 0.
- The device is the data producer for telemetry; the host is the consumer and credit grantor.
- Compression may be applied to bulk payloads, not to control frames.
- Single transfers of 128–512 KiB were measured working on both consoles; a 1 MiB request fails at allocation (`SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED`) because a PSPLink module allocates from a partition with only a few hundred kilobytes free. See [`../transport-audit.md`](../transport-audit.md).
- The target agent must clamp every transport request to a configured maximum (v0: 64 KiB, a deliberate safety margin, not a hardware limit) and must treat a caller-supplied block size as untrusted. Raising the clamp is a per-feature decision backed by a measurement.
- The hostfs driver writes back the data cache (`sceKernelDcacheWritebackRange`) before DMA. The target agent must do the same before handing buffers to USB.

## 4. Primitives

- Little-endian.
- Unsigned integers only unless stated.
- `u8`, `u16`, `u32`, `u64` are fixed-width.
- CRC is CRC-32C (Castagnoli), stored little-endian. Parameters: reflected polynomial `0x82F63B78`, initial value `0xFFFFFFFF`, final XOR `0xFFFFFFFF`. Check value: the ASCII string `123456789` hashes to `0xE3069283`. An empty input hashes to `0x00000000`.
- Timestamps are microseconds. Device timestamps use the device monotonic clock; the method is recorded in the session metadata.

## 5. Frame format

Every frame begins with a fixed 36-byte header.

| Field | Width | Notes |
|---|---|---|
| `magic` | 4 bytes | ASCII `PSP1`. |
| `version_major` | u8 | Incompatible changes. |
| `version_minor` | u8 | Additive changes. |
| `type` | u8 | See frame types. |
| `flags` | u8 | Bit 0 ACK requested, bit 1 response, bit 2 drop report follows, bit 3 compressed payload. Bits 4–7 are reserved: a sender must zero them, and a receiver **ignores** them so that a future minor version can use one without breaking an older peer. |
| `header_len` | u16 | 36 in v0. A receiver accepts any value ≥ 36 and skips `header_len − 36` extension bytes; a smaller value is `ERROR(BAD_FRAME)`. |
| `stream_id` | u16 | 0 for control frames. |
| `seq` | u32 | Per stream; wraps. |
| `device_ts_us` | u64 | Device monotonic time at send. |
| `payload_len` | u32 | 0 allowed. |
| `header_crc32c` | u32 | Over the preceding 28 header bytes. |
| `payload_crc32c` | u32 | Over the payload; 0 when `payload_len` is 0. |

Size limits:

| Class | Maximum payload |
|---|---|
| Control | 4 KiB |
| Telemetry | 64 KiB per frame |
| Bulk | 1 MiB per chunk |

A receiver that sees a length above its class limit treats the frame as corrupt and resynchronizes.

### Frame class resolution

A receiver needs the class before it can apply a limit, including for types it does not know:

| Type range | Class |
|---|---|
| `0x00`–`0x0F` | Control |
| `0x10`–`0x1F` | Telemetry |
| `0x20`–`0x2F` | Bulk |
| `0x70`–`0x7F` | Control |

An unknown type inside a control range produces `ERROR(UNKNOWN_TYPE)`; an unknown type inside a data class is skipped by its length. `0x7E` and `0x7F` are control frames despite their range, and the table above places the whole `0x70`–`0x7F` block in control for that reason.

### Resynchronisation

After a corrupt header, a receiver scans forward for the next occurrence of `PSP1` whose header CRC validates, and resumes there. It must not accept a candidate whose `header_len`, `payload_len` or class limit fails validation, because a payload can contain the magic by chance.

The telemetry limit is a chosen safety margin. Sprint 1 measured 128–512 KiB transfers working on both consoles, so 64 KiB is comfortably inside verified territory; it also keeps a frame inside one host buffer and one device ring slot. A bulk object must still be chunked by the agent, because the frame type allows 1 MiB but no allocation of that size exists on the consoles tested.

### Compression

v0 has exactly one codec: zstd. A frame with `flags` bit 3 set begins its payload with a little-endian `u32 uncompressed_len`, which the receiver validates against the class limit before decompressing. Any other leading byte pattern is `ERROR(BAD_FRAME)`. Control frames are never compressed; a future codec requires a new flag bit and a minor-version bump. Compression runs on the host in v0 — see [`protocol-trace-v0-review.md`](protocol-trace-v0-review.md) §4.

## 6. Frame types

| Value | Name | Class | Purpose |
|---|---|---|---|
| `0x01` | `HELLO` | Control | Host opens a session, proposes version. |
| `0x02` | `HELLO_ACK` | Control | Device accepts, reports version and identity. |
| `0x03` | `CAPS` | Control | Feature bitmap, limits, metric registry version. |
| `0x04` | `CONFIG` | Control | Host configures streams and rates. |
| `0x05` | `START` | Control | Begin capture. |
| `0x06` | `STOP` | Control | End capture. |
| `0x07` | `HEARTBEAT` | Control | Host liveness and clock sample. |
| `0x08` | `HEARTBEAT_ACK` | Control | Device clock sample. |
| `0x09` | `CREDIT` | Control | **Unused in v1.1** — reserved for a transport with backpressure. See [ADR-0017](../decisions/0017-flow-control-on-file-channel.md). |
| `0x0A` | `CLOSE` | Control | Graceful shutdown. |
| `0x0B` | `STREAM_INFO` | Control | Describes a metric stream. |
| `0x0E` | `ACK` | Control | Acknowledges a specific `seq`, carries a status code. |
| `0x10` | `TELEMETRY` | Telemetry | A batch of samples for one stream. |
| `0x11` | `EVENT` | Telemetry | Timestamped discrete event. |
| `0x12` | `DROP_REPORT` | Telemetry | Explicit gap declaration. |
| `0x20` | `BULK_BEGIN` | Bulk | Starts a bulk object. |
| `0x21` | `BULK_CHUNK` | Bulk | Carries bulk bytes. |
| `0x22` | `BULK_END` | Bulk | Ends a bulk object, carries its digest. |
| `0x7E` | `ERROR` | Control | Error with code and detail. |
| `0x7F` | `RESET` | Control | Abort the session and resynchronize. |

## 7. Session lifecycle

```mermaid
sequenceDiagram
    participant H as Host
    participant D as Device
    H->>D: HELLO (version, nonce)
    D->>H: HELLO_ACK (version, device type, device info)
    H->>D: CAPS? (or device sends CAPS)
    D->>H: CAPS (features, limits)
    H->>D: CONFIG (streams, rates)
    D->>H: ACK
    H->>D: START
    D->>H: ACK
    loop capture
        D->>H: TELEMETRY / EVENT
        H->>D: HEARTBEAT
        D->>H: HEARTBEAT_ACK
        H->>D: CREDIT
    end
    H->>D: STOP
    D->>H: ACK
    H->>D: CLOSE
```

Rules:

- A device may send `CAPS` immediately after `HELLO_ACK`.
- The host must not send `START` before `CONFIG` is acknowledged.
- `RESET` may be sent by either side at any time. It discards the session; the host reconnects.
- `CLOSE` finalizes the session gracefully; the device must stop streaming before acknowledging.
- `ACK` is addressed by the pair (`stream_id`, `seq`); control frames use `stream_id = 0`. An `ACK` for an unknown `stream_id` is `ERROR(BAD_CONFIG)`.
- `HEARTBEAT` carries `t1_host_send_us` (u64). `HEARTBEAT_ACK` echoes `t1_host_send_us` and adds `t2_device_recv_us` and `t3_device_send_us` (u64 each). The host pairs the echo with its own `t4_host_recv_us` and stores the clock offset in session metadata. Without the echo the sample is unusable and no offset may be invented.

## 8. Version negotiation and capabilities

- Major versions are incompatible. A receiver rejects a different major with `ERROR(BAD_VERSION)`.
- Minor versions are additive. Unknown frame types in the data classes are skipped; unknown control types produce `ERROR(UNKNOWN_TYPE)`.
- Capabilities are a 64-bit feature bitmap plus a metric-registry version.
- Feature bits cover: streaming telemetry, events, bulk objects, compression, crash flush, Memory Stick fallback, per-stream configurable rates, kernel-assisted collection.
- The metric registry is versioned separately from the protocol. A host that does not know a metric ID may record it as opaque bytes but must not invent semantics.

### Device identity and target scope

`HELLO_ACK` carries:

| Field | Type | Notes |
|---|---|---|
| `device_type` | u16 | `1` = PSP, `2` = PS Vita, `0` = unknown. |
| `device_model` | string | Human-readable model or motherboard revision; not used for identity. |
| `firmware` | string | Firmware/CFW/HEN identity. |
| `backend_version` | u32 | Target-agent or backend version. |

Rules:

- `device_type` is session metadata. The host stores it in the trace, UI and benchmark manifest.
- Metric IDs are **target-scoped**: the pair `(device_type, metric_id)` identifies semantics. The same numeric ID on PSP and Vita does not imply the same metric.
- The host must not merge or compare samples across device types unless `method_id` and the metric definition match.
- A device type may advertise only a subset of the capability bitmap.
- The Vita transport and privilege model are defined in Phase 9; until then, `device_type=2` is reserved but not implemented.

## 9. Telemetry schema

### Stream registration

`STREAM_INFO` fields:

| Field | Type | Notes |
|---|---|---|
| `stream_id` | u16 | Non-zero, unique per session. |
| `metric_id` | u32 | Registry identifier, interpreted within the session `device_type`. |
| `source_id` | u16 | CPU, GE, ME, memory, USB, or subsystem-specific. |
| `unit` | u8 | Registry code (percent, nanoseconds, bytes, count, …). |
| `value_type` | u8 | `u8/u16/u32/u64/f32/f64/TLV`. |
| `nominal_rate_hz` | u32 | 0 for event streams. |
| `provenance` | u8 | Default for the stream; samples may override. |
| `method_id` | u32 | Method registry identifier. |
| `name_len` | u16 | UTF-8 bytes. |
| `name` | bytes | Human-readable, not used for identity. |

### Sample batch

`TELEMETRY` payload for one stream:

| Field | Type | Notes |
|---|---|---|
| `sample_count` | u16 | |
| `sample_bytes` | u16 | Bytes per fixed-size sample, or 0 for variable. |
| `samples` | records | Each record starts with timestamp, sequence, quality, provenance. |

Sample record header, 14 bytes fixed:

| Field | Type | Notes |
|---|---|---|
| `device_ts_us` | u64 | |
| `seq` | u32 | Per stream. |
| `quality` | u8 | Confidence or validity flags. |
| `provenance` | u8 | Overrides the stream default. |

The payload encoding is chosen per batch and declared once, not per sample:

| `sample_bytes` | Layout |
|---|---|
| non-zero | Every sample carries exactly `sample_bytes` bytes after the 14-byte header. |
| 0 | Variable: each sample carries a `u16 payload_len` followed by that many bytes. |

A batch of all-empty payloads uses the variable form, because `sample_bytes = 0` already means "variable". A batch whose encoded size exceeds 64 KiB is refused rather than split, so the sender keeps control of batching.

### Drops

A producer that drops samples must send `DROP_REPORT` with `stream_id`, `first_missing_seq`, `count` and a reason code. The consumer also detects gaps from `seq`; an explicit report is authoritative and prevents double counting.

## 10. Flow control and QoS

**In v1.1, flow control is drop-and-report only.** The transport in use — one
file per frame on `host0:` — applies no backpressure, so a credit grant could
neither be honoured nor refused. Credits are kept in the protocol for a future
transport that can act on them; see [ADR-0017](../decisions/0017-flow-control-on-file-channel.md).

- **`CREDIT` is unused in v1.1.** A sender must not emit it; a receiver that
  meets one ignores it and continues.
- **Telemetry** is best effort. When the device ring is full it drops the oldest
  sample, increments its counter, and reports the gap once as `DROP_REPORT`.
- **Control** traffic is small and never queued behind telemetry: it is written
  by the agent as its own frame, and the host never waits on bulk data to send
  a command.
- **Bulk** objects are bounded by a published rate budget. A feature that would
  exceed the measured budget is refused or reduced by the recorder, not silently
  degraded.
- Device-side queues are bounded and preallocated. The device never blocks the
  application for the host.
- When a transport with backpressure arrives, credits become meaningful and
  this section is amended by a new ADR rather than reinterpreted.

### Reliability rules

- No generic transport-level retransmission. Control uses the PSPLink reliable channel (or bounded ACK/retry if unavailable); telemetry and bulk are drop-and-report.
- Sequence numbers and explicit drop reports represent gaps. Reconnect starts a new session; the host never fabricates samples.
- See [ADR-0012](../decisions/0012-transport-reliability.md).

### Session defaults

Measured capacity (Sprint 1, 4 MiB per point, median of five):

| Console | Read 64 KiB | Write 64 KiB | Read 4 KiB | Write 4 KiB |
|---|---|---|---|---|
| PSP Street, 333/166 MHz | 27.0 MiB/s | 10.6 MiB/s | 14.5 MiB/s | 8.1 MiB/s |
| PSP-1000, 222/111 MHz | 23.0 MiB/s | 8.8 MiB/s | 10.5 MiB/s | 6.4 MiB/s |

Defaults:

- Scalar telemetry: 60 Hz per stream. At 64 bytes per sample this is ~4 KiB/s per stream — four orders of magnitude below capacity.
- Events: up to 1 kHz, configurable.
- UI snapshots: 30 Hz.
- Device ring buffer: 512 KiB default; 128–256 KiB low-memory profile. **Measured constraint (Sprint 1):** a PSPLink-loaded agent gets one 512 KiB block to share between code and buffers, so a 512 KiB ring is not achievable on that load path. S2-05 confirms the usable size in situ; S2-07 revises the default.
- **Design budget:** 8 MiB/s read and 4 MiB/s write total, i.e. roughly a third of the slowest measured console. Any feature that needs more is a capacity decision, not a tuning detail.
- Throughput is latency-bound: 1 KiB costs ~180–260 µs per call. Batching into 64 KiB frames is the primary lever; compression is secondary.
- See [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md) and the baselines under [`../measurements/`](../measurements/README.md).

## 11. Errors and recovery

| Code | Name | Meaning |
|---|---|---|
| `0x0001` | `BAD_VERSION` | Incompatible major version. |
| `0x0002` | `BAD_FRAME` | Header invalid. |
| `0x0003` | `CRC` | Header or payload checksum failed. |
| `0x0004` | `UNKNOWN_TYPE` | Control frame type not supported. |
| `0x0005` | `UNSUPPORTED_CAP` | Requested capability unavailable. |
| `0x0006` | `BAD_CONFIG` | Invalid stream, rate or limit. |
| `0x0007` | `NO_CREDIT` | Bulk send attempted without credit. |
| `0x0008` | `BUSY` | Device cannot accept the command now. |
| `0x0009` | `INTERNAL` | Target agent fault. |
| `0x000A` | `TRUNCATED` | Object ended early. |
| `0x000B` | `TIMEOUT` | Expected frame did not arrive. |

Recovery:

- Resynchronize on `magic` plus a valid header CRC.
- A corrupt payload may be skipped if framing is intact; report the drop.
- Repeated CRC failures trigger `RESET` and reconnect.
- A reconnect starts a new session; recordings record the session boundary.

## 12. Safety limits

- Validate `payload_len`, `header_len`, counts and string lengths before allocation.
- No unbounded recursion or allocation from untrusted fields.
- The host protocol decoder is a fuzz target.
- The device validates host commands and rejects writes outside declared buffers. Arbitrary memory access is a separate, explicit debug capability, not part of telemetry.
- Compression is applied per bulk chunk with a declared uncompressed size limit.

## 13. Open questions

Resolved in [`protocol-trace-v0-review.md`](protocol-trace-v0-review.md); do not reopen them here.

| Question | Resolution |
|---|---|
| Compression on the device | Host-side only in v0 (ADR-0002); zstd is the sole codec |
| Metric ID namespacing | Target-scoped pair `(device_type, metric_id)`, §8 |
| `EVENT` and `TELEMETRY` sequence space | Per `stream_id`; events use an event stream |
| Multi-device sessions | Out of scope for v1; one session = one device |
| Transport-level retransmission | Assume it does not exist; bounded ACK/retry for control (ADR-0012) |
| Vita pairing and authentication | Phase 9; `device_type = 2` reserved |

Still open, owned by hardware evidence:

- Exact PSPLink/USBHostFS device API constraints (packet size, blocking behaviour, buffer ownership) — [Sprint 1](../sprints/sprint-01-usb-baseline.md).
- Whether credit-based flow control is needed for a 60 Hz telemetry load or is over-engineering — [Sprint 1](../sprints/sprint-01-usb-baseline.md).
- Conformance test vectors and a reference decoder — committed in [Sprint 2](../sprints/sprint-02-protocol-trace-v0.md).

## 14. Handshake payloads

Defined in Sprint 3, where both sides exist. Implementation version: **1.1**
(additive; a 1.0 peer that does not send these frames is still readable).

### Capability bits

Advertised in `CAPS`. Unknown bits are ignored by the receiver, so a newer
device can advertise more than the host understands.

| Bit | Capability |
|---|---|
| 0 | Streaming telemetry |
| 1 | Events |
| 2 | Bulk objects |
| 3 | Compression (zstd) |
| 4 | Crash flush |
| 5 | Memory Stick fallback |
| 6 | Per-stream configurable rates |
| 7 | Kernel-assisted collection |
| 8–63 | Reserved, must be zero |

### `HELLO` — 6 bytes

| Field | Type | Notes |
|---|---|---|
| `version_major` | u8 | Must not be zero. |
| `version_minor` | u8 | |
| `host_nonce` | u32 | Session correlation; echoed by `HELLO_ACK`. |

### `HELLO_ACK` — 12 bytes plus two strings

| Field | Type | Notes |
|---|---|---|
| `version_major` | u8 | Device's version. |
| `version_minor` | u8 | |
| `host_nonce` | u32 | Echo. A host must discard a reply with a different nonce. |
| `device_type` | u16 | 1 PSP, 2 Vita, 0 unknown. |
| `backend_version` | u32 | Agent build number. |
| `model_len` | u16 | UTF-8 bytes. |
| `model` | bytes | Human-readable; not used for identity. |
| `firmware_len` | u16 | UTF-8 bytes. |
| `firmware` | bytes | CFW/HEN identity. |

### `CAPS` — 24 bytes

| Field | Type | Notes |
|---|---|---|
| `features` | u64 | Capability bitmap above. |
| `metric_registry_version` | u32 | |
| `max_control_payload` | u32 | |
| `max_telemetry_payload` | u32 | A receiver clamps this to 64 KiB. |
| `ring_bytes` | u32 | Declared device buffer. |

### `CONFIG` — 4 bytes plus 12 per stream

| Field | Type | Notes |
|---|---|---|
| `stream_count` | u16 | At most 64. |
| `flags` | u16 | Reserved, zero. |
| `streams[count]` | records | See below. |

Per stream: `stream_id` u16 (non-zero, unique), `metric_id` u32, `rate_hz` u32,
`enabled` u8, reserved u8.

A zero or duplicate `stream_id`, more than 64 streams, or a count that does
not match the payload length is `ERROR(BAD_CONFIG)`.

### `ACK` — 2 bytes

| Field | Type | Notes |
|---|---|---|
| `status` | u16 | 0 success; otherwise an error code from §11. |

`ACK` is addressed by the frame header's (`stream_id`, `seq`).

### `ERROR` — 4 bytes plus detail

| Field | Type | Notes |
|---|---|---|
| `code` | u16 | From §11. |
| `detail_len` | u16 | UTF-8 bytes. |
| `detail` | bytes | Human-readable; never parsed for control flow. |

## 15. Freeze record

**Frozen as v0 on 2026-11-28, at the Phase 0 gate.**

Frozen here:

- the 36-byte header, field order and both checksum rules;
- class limits and class resolution, with 64 KiB as a chosen margin below a measured 512 KiB ceiling;
- frame types and error codes;
- `STREAM_INFO`, `TELEMETRY` and `DROP_REPORT` payload bytes, with fixed and variable sample layouts;
- session lifecycle and version rules;
- drop-report semantics: one report per gap, authoritative over `seq`.

Added in Sprint 3, after the freeze, as an additive minor version:

- handshake payload bytes for `HELLO`, `HELLO_ACK`, `CAPS`, `CONFIG`, `ACK` and `ERROR` (§14);
- the capability bit table.

Deferred, and why:

| Item | Deferred to | Reason |
|---|---|---|
| Credit-based flow control | Sprint 3 or later | Measured link is latency-bound at 60 Hz; credits may be unnecessary |
| zstd compression | Phase 1+ | Host-side only; no codec implemented yet |
| Bulk frame usage | Phase 1 | Envelope exists; nothing produces bulk objects yet |
| Multi-device sessions | Phase 9 | v1 is one device per session |

Change rule: an additive change is a minor version and edits this document. Anything that changes a frozen field's meaning needs an ADR.
