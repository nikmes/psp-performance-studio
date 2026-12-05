# Sprint 26 — Stable C ABI and a C consumer

> **Status:** Ready · **Phase:** 7 · **Dates:** after Sprint 24
> **Previous:** [Sprint 24 — Live transport](sprint-24-live-transport-ui.md) · **Next:** Sprint 27 — plugin API, Remote Screen, installer and gate

## Goal

Expose the core through a versioned C boundary that a non-C++ front end can use,
and prove it with a consumer compiled as **C**, not C++. The boundary is what the
Win32 shell and later Swift/AppKit work will link against.

## Review of the original row

Phase 7 listed "stable C ABI and Linux/macOS production front ends". Three
problems:

1. **No sprint file existed** — the row was a hope, not a plan.
2. **macOS cannot be verified here**, and a production macOS front end is a
   project of its own. Bundling it would produce the same unverifiable document
   ADR-0020 rejected.
3. **CMake declares `LANGUAGES CXX`**, so a C consumer test cannot even compile
   until the C language is enabled.

This sprint keeps the ABI and the C consumer; Linux packaging is a small install
rule; macOS is recorded as deferred, not pretended.

## Readiness

- `core/analysis` and `core/transport` already produce the values views show:
  frames, counts, memory, benchmarks, live session state.
- The Qt front end proves those semantics; the C consumer is the second consumer
  the Phase 7 gate asks for.
- Fixtures exist for frames, counters and memory; the live session has tests with
  an injected clock.
- Enabling the C language in CMake is a one-line change with no effect on C++
  targets.

## The boundary

| Concern | Decision |
|---|---|
| Header | `core/include/pspstudio/capi/pspstudio.h`, C11, `extern "C"`, no C++ types |
| Version | `PSPSTUDIO_CAPI_VERSION 1`; a call reports the version it was built against |
| Opaque handles | `psp_frames_view`, `psp_counts_view`, `psp_memory_view`, `psp_bench_view`, `psp_live_session`; created and freed by the API |
| Values | fixed-width integers only; results written into caller structs that begin with `size` and `version` |
| Strings | copied into caller buffers with explicit capacity; truncation reported, never silent |
| Errors | `psp_status` code plus a message buffer; no exceptions cross the boundary |
| Ownership | the caller frees each handle once; views do not borrow caller memory |
| No callbacks | poll-based only, matching the current transport |
| ABI rules | append-only structs, no field removal, no symbol reuse; documented in `docs/specs/c-abi.md` |
| Threading | none promised; handles are not thread-safe |

Functions in this sprint (vertical slice, not the whole core):

```
int  psp_capi_version(void);
int  psp_frames_view_open(const char *path, psp_frames_view **out, char *err, size_t err_size);
int  psp_frames_view_read(psp_frames_view *view, psp_frames_summary *out);
void psp_frames_view_free(psp_frames_view *view);
int  psp_counts_view_open(...);   /* ranked rows, caller-supplied array */
int  psp_memory_view_open(...);   /* the keys the memory page shows */
int  psp_live_create(const char *dir, const char *trace, psp_live_session **out, ...);
int  psp_live_poll(psp_live_session *session, uint64_t now_ms, psp_live_status *out);
int  psp_live_stop(psp_live_session *session, ...);
void psp_live_free(psp_live_session *session);
```

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S26-01 | Header, frames and memory views | host | M | S24-04 | Ready | A C program opens the frames and memory fixtures and reads values identical to `trace-analyzer`; a bad path returns a code and a message, not a null dereference |
| S26-02 | Counts and benchmark views | host | M | S26-01 | Ready | Ranked counts and bench rows match the CLI on fixtures; the caller array is filled with the documented count, and a short capacity truncates with a reported number |
| S26-03 | Live session C API | host | M | S26-02 | Ready | start/poll/stop transitions match the C++ tests with an injected clock; a missing directory is an error code |
| S26-04 | C consumer, policy and Linux install | host | M | S26-03 | Ready | `tests/capi_consumer.c` compiles as C11 and runs in CTest; `docs/specs/c-abi.md` states append-only/version rules; `cmake --install` places header, library and the Qt app |
| S26-05 | Record macOS as deferred | host | S | S26-04 | Ready | Phase 7 table says macOS production front end is deferred with the reason; no claim is made without a build |

## Out of scope

- Exposing every analysis type. The slice is what a front end needs first.
- Callbacks, threads or async APIs.
- MSVC verification: the header avoids compiler-specific types, but it can only
  be compiled with MSVC on a Windows machine (Sprint 25).
- A production macOS front end.

## Verification

- CTest builds and runs the C consumer against fixtures; the C compiler is
  enabled in CMake, so a C++-only header mistake fails the build.
- Parity: consumer output compared with the CLI values for the same fixtures.
- The policy document is checked for the three rules the gate names: version,
  append-only structs, no C++ types.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Struct layout drifts between front ends | ABI break | `size` + `version` at the head of every struct; consumer checks the version | Resolved |
| Exceptions cross `extern "C"` | Undefined behaviour | every entry point wraps its body in `try/catch(...)` and returns a code | Resolved |
| Caller frees twice or frees a borrowed pointer | Crash | creation/free pairs, no borrowed pointers in the API | Known |
| C compiler enabled in CMake changes other targets | Build noise | only the consumer target is C; C++ targets untouched | Known |
| MSVC behaviour untested until Sprint 25 | A late surprise | header uses fixed-width types and no GNU extensions | Known |

## Definition of Done

- [ ] Header, implementation, C consumer in CTest.
- [ ] Policy document and install rule.
- [ ] Parity against the CLI on fixtures.
- [ ] Phase 7 table marks 26 done and macOS deferred.

## Links

- Phase: [`phase-7.md`](phase-7.md)
- ADR-0020: [`../decisions/0020-ui-order-model-first.md`](../decisions/0020-ui-order-model-first.md)
- Previous: [`sprint-24-live-transport-ui.md`](sprint-24-live-transport-ui.md)
