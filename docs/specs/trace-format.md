# Trace Format

> **Status:** **Frozen v0** · **Last updated:** 2026-11-28

This spec defines the on-disk recording produced by the Flight Recorder and consumed by replay and analysis. It is not implemented. The layout may change before v0 is frozen in Phase 0.

## 1. Goals

- **Immutable.** A finalized recording is never rewritten.
- **Self-describing.** Device, firmware, clocks, streams and symbol references travel with the data.
- **Crash-safe.** An interrupted write leaves a recoverable prefix, not a corrupt container.
- **Seekable.** Analysis can jump to a time range without decompressing everything.
- **Compressed.** Chunk-level compression without losing random access.
- **Loss-honest.** Gaps, drops and truncated tails are represented explicitly.
- **Versioned.** Older readers reject or skip what they do not understand; newer readers handle older files.

## 2. Non-goals

- A universal trace format for other tools. Export adapters may exist, but the native format is optimized for this project.
- Storing symbol tables inline. Recordings store build identifiers and symbol hashes; symbol files live separately.
- Real-time editing of a recording.

## 3. Container layout

```text
[ File header ]
[ Metadata block ]
[ Chunk 0 ]
[ Chunk 1 ]
...
[ Chunk N ]
[ Index ]
[ Footer ]
```

All integers are little-endian. Offsets are absolute byte offsets unless stated.

### 3.1 File header

| Field | Type | Notes |
|---|---|---|
| `magic` | 8 bytes | ASCII `PSPTRACE`. |
| `format_major` | u16 | Incompatible changes. |
| `format_minor` | u16 | Additive changes. |
| `header_len` | u16 | |
| `flags` | u16 | Compressed, partial, replay-derived, synthetic. |
| `created_utc_us` | u64 | Wall-clock metadata only; not used for ordering. |
| `device_clock_id` | u32 | Identifies the device time base. |
| `chunk_count` | u32 | 0 until finalized. |
| `header_crc32c` | u32 | |

### 3.2 Metadata block

The metadata block is prefixed by a 12-byte header so that a reader can find chunk 0 without scanning. In v0 the block is **opaque bytes** with a checksum: the writer stores what the caller supplies and the reader returns it unchanged. Typed metadata records are added when something needs to query them.

| Field | Type | Notes |
|---|---|---|
| `magic` | 4 bytes | ASCII `META`. |
| `metadata_len` | u32 | Bytes of metadata records that follow. |
| `metadata_crc32c` | u32 | Over the metadata records. |

The first chunk begins at `header_len + 12 + metadata_len`. The records are a sequence of typed records:

- device model, firmware version, CFW/HEN identity;
- CPU/GPU clock configuration;
- application title, build ID, ELF/PBP hash;
- module list with load addresses and hashes;
- symbol file references and hashes;
- session configuration: streams, rates, capture modes, provenance defaults;
- tool and protocol versions;
- environment notes supplied by the user.

Metadata is decoded before any chunk is analysed. Missing metadata is a valid but degraded state and must be visible to the user.

### 3.3 Chunk

| Field | Type | Notes |
|---|---|---|
| `magic` | 4 bytes | ASCII `CHNK`. |
| `chunk_type` | u8 | Telemetry, event, bulk, metadata, gap, snapshot. |
| `codec` | u8 | None, zstd. |
| `flags` | u16 | Truncated, synthetic, recovered. |
| `chunk_seq` | u32 | Monotonic. |
| `first_ts_us` | u64 | Device time of first record. |
| `last_ts_us` | u64 | Device time of last record. |
| `uncompressed_len` | u32 | |
| `stored_len` | u32 | |
| `uncompressed_crc32c` | u32 | |
| `stored_crc32c` | u32 | |
| `payload` | bytes | |

A reader must validate lengths and checksums before decoding. A chunk with a bad checksum is reported and skipped; analysis continues with a gap.

### 3.4 Records

Chunks contain normalized records, not raw USB frames. Normalization happens once, at capture, so replay is independent of the protocol version.

Common record header:

| Field | Type | Notes |
|---|---|---|
| `record_type` | u16 | Sample, stream info, event, drop, gap, marker. |
| `record_len` | u16 | Bytes of payload that follow the 30-byte record header. |
| `stream_id` | u16 | 0 for non-stream records. |
| `device_ts_us` | u64 | |
| `host_ts_us` | u64 | Arrival time at the host; 0 if unavailable. |
| `seq` | u32 | Source sequence. |
| `provenance` | u8 | See [ADR-0004](../decisions/0004-measurement-provenance.md). |
| `quality` | u8 | |
| `flags` | u16 | Drop, stale, synthetic, truncated. |

Sample records carry the typed payload. Bulk records carry opaque application/trace bytes. Gap records carry the missing sequence range and reason.

### 3.5 Index

The index maps time ranges and chunk sequences to file offsets.

| Field | Type | Notes |
|---|---|---|
| `chunk_seq` | u32 | |
| `offset` | u64 | |
| `stored_len` | u32 | |
| `first_ts_us` | u64 | |
| `last_ts_us` | u64 | |
| `record_count` | u32 | |

The index is written at finalization. If it is missing or corrupt, the reader rebuilds it by scanning chunk headers. Rebuilding is slower but must produce the same result.

### 3.6 Footer

The footer is a fixed **32 bytes at the end of the file**, so a reader can locate the index with one tail read.

| Field | Type | Notes |
|---|---|---|
| `magic` | 4 bytes | ASCII `FTR!`. |
| `index_offset` | u64 | |
| `chunk_count` | u32 | |
| `duration_us` | u64 | |
| `partial` | u8 | 1 if the session ended abnormally. |
| `reserved` | 3 bytes | Must be zero. |
| `footer_crc32c` | u32 | Over the preceding 28 bytes. |

A reader that finds `FTR!` in the last 32 bytes and validates the CRC has a finalized file. A file without a footer is a partial recording. Readers must still open it and mark it partial.

## 4. Compression

- zstd per chunk, chosen because chunk boundaries give random access.
- The uncompressed length is always stored and validated before decompression.
- A dictionary may be generated per project or per workload; its identifier is stored in metadata.
- Control and metadata chunks may be stored uncompressed for fast startup.
- Compression is optional. A reader must handle uncompressed chunks in any file.
- v0 writes `codec = none` only. A reader that meets `zstd` without a decoder must report "unsupported codec" rather than skipping the chunk silently.

## 5. Crash safety and partial files

- Write to `<name>.psptrace.partial`.
- Append chunks and flush periodically.
- On normal stop: write the index and footer, fsync, then rename to `.psptrace`.
- On abnormal termination: leave the `.partial` file. The reader scans chunks, uses whatever index it can rebuild, and marks the trace **partial**.
- Never overwrite an existing finalized trace. Use a new name or an explicit user action.
- Disk-full is reported to the user; the recorder stops cleanly and finalizes what it has when possible.

## 6. Catalog

SQLite stores metadata and search indices, not the sample stream:

| Table | Contents |
|---|---|
| `recordings` | Path, format version, start/end, duration, device, firmware, partial flag, tags. |
| `sessions` | Protocol version, capability set, capture configuration. |
| `benchmarks` | Scenario, environment, statistics, baseline linkage. |
| `symbols` | Symbol file paths, hashes, build IDs. |
| `triggers` | Thresholds, automatic preservation events. |

The catalog is rebuildable from trace files; it is an index, not the source of truth. Use WAL mode and crash-safe writes.

## 7. Replay

Replay feeds the same analysis pipeline as live capture:

- normalize records into the same in-memory types;
- apply the stored clock mapping, with an option to recompute it;
- reproduce summaries and rankings exactly;
- refuse to replay a file with an incompatible major version;
- mark replay-derived exports as replay, not live.

Determinism is a test requirement: the same trace plus the same analysis version produces identical results.

## 8. Retention and disk policy

| Policy | Behaviour |
|---|---|
| Default retention | 7 days or 20 GiB, whichever comes first; configurable. |
| Rolling window | Keep the last N minutes/hours; drop oldest finalized traces first. |
| Threshold preservation | A benchmark crossing a configured frame-time threshold preserves its trace. |
| Crash preservation | A partial trace is promoted and tagged, never deleted automatically. |
| Disk pressure | Warn at a configurable threshold; stop recording cleanly at the hard limit. |
| User deletion | Explicit only. Never silently delete crash evidence or pinned traces. |

Defaults are provisional until measured on the host; see [ADR-0013](../decisions/0013-telemetry-and-retention-budgets.md).

## 9. Versioning

- Major version changes when a reader cannot safely interpret older files.
- Minor version changes for additive record types or metadata fields.
- Unknown chunk types are skipped using their stored length.
- Unknown record types inside a known chunk are skipped using `record_len`.
- A file records the tool version that wrote it, but readers must not depend on it for layout.

The native container is the custom PSPTRACE format; Perfetto, Chrome trace JSON and CSV are export adapters, not the storage format. See [ADR-0011](../decisions/0011-trace-format.md).

## 10. Open questions

Resolved in [`protocol-trace-v0-review.md`](protocol-trace-v0-review.md); do not reopen them here.

| Question | Resolution |
|---|---|
| Custom format versus Perfetto or Chrome trace JSON | Custom `PSPTRACE` container; those are export adapters (ADR-0011) |
| Raw protocol frames beside normalized records | No; capture-side debug logging is a separate file |
| Chunk size versus seek latency | Provisional 256 KiB uncompressed per chunk, validated in Sprint 2/3 |
| Derived summaries in the catalog | No; the catalog is a rebuildable index |
| Multi-device recordings | One file per device; out of scope for v1 |

Still open: whether a zstd dictionary is worth generating per project, and the measured cost of a chunk decode on the target host. Both need real recordings.

## 11. Freeze record

**Frozen as v0 on 2026-11-28, at the Phase 0 gate.**

Frozen here:

- file header, `META` prefix and checksum rules;
- the 44-byte chunk header, both checksums, and the 256 KiB chunk target;
- the 32-byte `FTR!` footer and its position as the last 32 bytes;
- 32-byte index entries and the rule that a rescan must reproduce the index;
- record header and `record_len` meaning;
- partial-file behaviour: `.partial`, scan on open, mark partial;
- `codec = none` for v0.

Deferred:

| Item | Deferred to | Reason |
|---|---|---|
| zstd chunks | Phase 1+ | No codec in the build; readers already refuse unsupported codecs |
| Typed metadata records | Phase 1 | Opaque bytes with a checksum carry what exists so far |
| Derived summaries in the catalog | Phase 1 | The catalog stays rebuildable |
| Record types for GE and CPU streams | Phases 2–3 | The record envelope already carries unknown types by length |

Change rule: as for the protocol — additive is a minor version, breaking needs an ADR.
