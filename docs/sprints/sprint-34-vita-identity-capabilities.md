# Sprint 34 — Vita device identity and capability negotiation

> **Status:** In progress — S34-01..S34-03 done · **Phase:** 9 · **Dates:** after Sprint 33
> **Previous:** [Sprint 33 — toolchain, deploy, transport](sprint-33-vita-toolchain-transport.md) · **Next:** Sprint 35 — Vita telemetry live session

## Goal

Make a Vita session identify itself through the shared protocol — device type,
model, firmware, backend version and capabilities — and make the host store
that identity, show it, and refuse cross-target comparisons.

## Readiness, after Sprint 33

- `core/protocol/handshake.hpp` already encodes/decodes `HELLO`, `HELLO_ACK`
  (`device_type`, model, firmware, backend version) and `CAPS`.
- **Correction:** the trace metadata block is currently **opaque bytes**
  (`docs/specs/trace-format.md` §3.2); there is no typed device record yet, and
  the benchmark manifest has `model`/`cfw` but no `device_type`. Both are work
  in this sprint, not existing features.
- **Correction:** the host has no `--device` option and no identity reader.
- The Vita transport is the **FTP file channel** (ADR-0021), not a live socket,
  so the “handshake” is file-based: the host writes/reads session files and the
  agent answers by writing `HELLO_ACK`/`CAPS`.
- Sprint 33 proved build, promote, launch and file read/write over
  VitaCompanion; the agent is currently C.

## How it will work

| Concern | Decision |
|---|---|
| Agent language | keep `main.c`; add `src/session.cpp` compiled as C++ and link only `core/src/protocol/handshake.cpp` (no whole-core dependency) via an `extern "C"` entry |
| Handshake request | `hello.bin` written by the host (`psp-studio-cli identity-request --dir <dir>`) with a nonce; for the first version a fixed nonce 0 is allowed and recorded |
| Agent answer | `hello-ack.bin` and `caps.bin` written to `ux0:data/pspstudio/session/`, encoded by the shared protocol functions, plus `identity.txt` for humans |
| Device type | `2`; never inferred from an IP or a file extension |
| Capabilities | only what ADR-0021 userland can deliver: streaming telemetry, events, crash flush; kernel bit stays 0 |
| Host fetch | `scripts/vita-fetch-session.sh <dir>` downloads the three files over FTP; no ad-hoc curl in tests |
| Host reader | `psp-studio-cli identity --dir <dir> [--device auto\|psp\|vita]` decodes and prints; a mismatch is a named error |
| Session metadata record | new `core/protocol/session_meta.hpp`: `SESS` + version + `device_type` + model + firmware + backend + capabilities, written into the trace metadata block (opaque by spec, so **no trace-header change**) |
| Capture | `psp-studio-cli capture … --identity <dir>` embeds the `SESS` record; replay prints it; a trace without it still loads |
| Manifest | `scripts/bench.sh` writes `device_type=1` for PSP; Vita runs write `2`, with model/firmware from the identity files |
| Comparison guard | `compare_benchmarks` refuses rows whose `device_type` differs, returning `incomparable` with the reason; the Benchmarks view renders that verdict |
| UI | the status bar and trace view read the target from the `SESS` record, never from a page default |
| Tests | fixture Vita `hello-ack.bin`/`caps.bin`; round-trip `SESS`; mixed-comparison refusal; a PSP trace still loads |

## Files touched

| File | Change |
|---|---|
| `target/vita/agent/src/main.c` | call the session writer after the identity read |
| `target/vita/agent/src/session.cpp` | read `hello.bin`, write `hello-ack.bin`, `caps.bin`, `identity.txt` |
| `target/vita/agent/CMakeLists.txt` | C++ source, include `core/include`, compile `handshake.cpp` |
| `core/include/pspstudio/protocol/session_files.hpp` + `core/src/protocol/session_files.cpp` | shared reader/writer for the four session files, named failure codes |
| `core/include/pspstudio/protocol/session_meta.hpp` + `core/src/protocol/session_meta.cpp` | `SESS` record encode/decode |
| `core/src/trace/trace.cpp` or capture path | write the `SESS` record into metadata |
| `tools/cli/main.cpp` | `identity` and `identity-request` commands; `capture --identity`; `replay` prints target |
| `core/src/analysis/bench_results.cpp` | parse/compare `device_type`, return `incomparable` |
| `platform/linux/main.cpp` | target label from the trace metadata |
| `scripts/vita-session-request.sh` | write `hello.bin` and upload it |
| `scripts/vita-fetch-session.sh` | FTP fetch of the session files |
| `scripts/bench.sh` | manifest `device_type`/model/firmware |
| `tests/protocol_session_files_test.cpp`, `tests/fixtures/vita/` | decode the hardware capture, refusal cases |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S34-01 | Agent `HELLO_ACK`/`CAPS` files | vita | M | S33-04 | Done 2026-12-06 | agent reads `hello.bin` and writes valid `hello-ack.bin`/`caps.bin` (`device_type=2`, model, firmware, backend, caps); `identity.txt` agrees; no field invented when the device cannot provide it |
| S34-02 | Host identity reader and `--device` | host | M | S34-01 | Done 2026-12-06 | `psp-studio-cli identity --dir` decodes the files and matches the agent's values; `--device psp` on Vita data fails with a named error; `--device auto` prints Vita |
| S34-03 | `SESS` trace metadata and manifest | host | M | S34-01 | Done 2026-12-06 | `capture --identity` writes a `SESS` record; replay prints `device_type/model/firmware`; a trace without `SESS` still loads; `bench.sh` writes `device_type` and model/firmware |
| S34-04 | Comparison guard and tests | host | S | S34-03 | Ready | a PSP-vs-Vita comparison returns `incomparable` with the reason; a same-target comparison still works; doctest/CTest cover identity decode, `SESS` round-trip and the refusal |

**Realignment (2026-12-08).** S34-03 landed the prerequisites this task was written against:
`core/include/pspstudio/protocol/session_meta.hpp` (the `SESS` record), `scripts/bench.sh` writing
`device_type` and the identity's model/firmware, and the measurement record. The guard can therefore read
`device_type` from the benchmark manifest rows and, when present, from a trace's `SESS` metadata — no new host
option is needed for the comparison itself. The transport facts are as ADR-0021 recorded: FTP file channel,
fixed nonce 0 for v1, `--device auto|psp|vita`. Touch points: `core/src/analysis/bench_results.cpp`
(manifest parse and verdict), `tools/cli/main.cpp` (comparison output), `platform/linux/main.cpp` (Benchmarks
view), `tests/` for the refusal and same-target cases.

## Out of scope

- Telemetry streams and frame capture; Sprint 35.
- A Vita metric registry beyond the fields the agent actually measures.
- GUI redesign; the existing status bar and trace pages are enough.
- Kernel capability; ADR-0021 keeps the agent userland.
- A live TCP handshake; the file channel is the transport.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Identity silently defaults to PSP | A Vita trace labelled as PSP poisons comparisons | the agent must write `device_type=2`; the host rejects a missing field in a Vita session rather than defaulting | Planned |
| Trace metadata is opaque | adding typed records could break old readers | records are versioned and readers skip unknown records; a trace without `SESS` loads as before | Planned |
| `hello.bin` missing at launch | agent writes no handshake | the agent writes a named error file; the host reports it instead of inventing identity | Planned |
| Fixed nonce 0 | no replay protection | acceptable for a file channel; record the nonce and revisit when a live transport lands | Accepted |
| Capability bits exceed userland | host waits for data that never comes | caps derived from ADR-0021; a test that an unadvertised feature is refused | Planned |

## Verification

- Host: doctest for `HELLO_ACK`/`CAPS`/`SESS` decode and the comparison guard; CTest.
- Device: `identity-request`, launch, `vita-fetch-session.sh`, `identity`; the printed values match `identity.txt`.
- Traces: a Vita trace and a PSP trace both load; `replay` prints the correct target.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- **S34-01 (done):** [`2026-12-06-vita-session-handshake.md`](../measurements/2026-12-06-vita-session-handshake.md)
  — agent answers `HELLO` with `device_type=2`, model `PS Vita`, firmware `3.70`,
  caps `0x13`; a missing `hello.bin` leaves only `code=hello-missing`.
- **S34-02 (done):** hardware fixtures in `tests/fixtures/vita/` decode to the reported
  identity; a fresh nonce 7 round-trips through `vita-session-request.sh` →
  `launch` → `vita-fetch-session.sh` → `identity`; `--device psp` exits 1 with
  `device-mismatch` and a missing ack is `hello-ack-missing`.
- **S34-03 (done):** `capture --identity /tmp/vita-session` on the UI fixture traces
  replays with `device_type: vita`, `model: PS Vita`, `firmware: 3.70`; the same
  trace without `--identity` prints no target lines and keeps the same
  `content_hash`; an invalid identity directory fails before writing a trace.
- Vita and PSP trace metadata side by side (S34-03).
- Comparison-guard test output (S34-04).

## Definition of Done

- [x] Vita identity round-trips through `HELLO_ACK`/`CAPS` files (2026-12-06).
- [x] `SESS` metadata recorded and replayable; old traces unchanged (2026-12-06).
- [ ] Manifest carries `device_type`; mixed comparison refused.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
