# Sprint 26 — Stable C ABI and a C consumer

> **Status:** Done · **Phase:** 7 · **Dates:** 2026-12-05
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
| Struct convention | the caller sets `size = sizeof(struct)` and `version = PSPSTUDIO_CAPI_VERSION`; the API writes only inside `size` and returns `PSP_ERR_CAPACITY` when it is too small |
| Export macro | `PSPSTUDIO_API` empty on ELF; a `__declspec` branch is added when the Win32 shell is built (Sprint 25), not guessed now |
| Status codes | `PSP_OK`, `PSP_ERR_PATH`, `PSP_ERR_PARSE`, `PSP_ERR_MEMORY`, `PSP_ERR_CAPACITY`, `PSP_ERR_STATE` — an enum in the header |

The header in this sprint, written concretely so the implementation has no
decisions left:

```c
#define PSPSTUDIO_CAPI_VERSION 1u

typedef enum psp_status {
  PSP_OK = 0, PSP_ERR_PATH = -1, PSP_ERR_PARSE = -2,
  PSP_ERR_MEMORY = -3, PSP_ERR_CAPACITY = -4, PSP_ERR_STATE = -5
} psp_status;

typedef struct psp_frames_summary {
  uint32_t size, version;
  uint32_t iterations, malformed, uninstrumented;
  uint32_t p50_us, p99_us;
  uint64_t total_draws;
  uint32_t slowest_index, slowest_us;
} psp_frames_summary;

typedef struct psp_counts_row {
  uint32_t size, version;
  char name[64];          /* truncated names are reported, not silently cut */
  uint64_t calls, ticks_us;
} psp_counts_row;

typedef struct psp_memory_summary {
  uint32_t size, version;
  uint64_t free_before, free_after, max_block_before, largest_ok, edram_ge_size;
  char edram_me[32];      /* "not_exposed" when no API supplies it */
} psp_memory_summary;

typedef struct psp_bench_row {
  uint32_t size, version;
  char bench[8], adapter[16], window[24];
  uint64_t preswap_us, frame_us;
  int32_t delta_percent;
  uint32_t verdict;       /* psp_bench_verdict */
} psp_bench_row;

typedef struct psp_live_status {
  uint32_t size, version;
  uint32_t state;         /* 0 stopped, 1 live, 2 stale */
  uint64_t frames, records, quarantined, age_ms;
} psp_live_status;

PSPSTUDIO_API int  psp_capi_version(void);
PSPSTUDIO_API int  psp_frames_view_open(const char *path, psp_frames_view **out,
                                        char *err, uint32_t err_size);
PSPSTUDIO_API int  psp_frames_view_read(psp_frames_view *view, psp_frames_summary *out);
PSPSTUDIO_API void psp_frames_view_free(psp_frames_view *view);
PSPSTUDIO_API int  psp_counts_view_open(const char *path, psp_counts_view **out,
                                        char *err, uint32_t err_size);
PSPSTUDIO_API int  psp_counts_view_read(psp_counts_view *view, psp_counts_row *rows,
                                        uint32_t capacity, uint32_t *total,
                                        uint32_t *written, uint32_t *name_truncated);
PSPSTUDIO_API void psp_counts_view_free(psp_counts_view *view);
PSPSTUDIO_API int  psp_memory_view_open(const char *path, psp_memory_view **out,
                                        char *err, uint32_t err_size);
PSPSTUDIO_API int  psp_memory_view_read(psp_memory_view *view, psp_memory_summary *out);
PSPSTUDIO_API void psp_memory_view_free(psp_memory_view *view);
PSPSTUDIO_API int  psp_bench_view_open(const char *results_dir, const char *baseline_dir,
                                       psp_bench_view **out, char *err, uint32_t err_size);
PSPSTUDIO_API int  psp_bench_view_read(psp_bench_view *view, psp_bench_row *rows,
                                       uint32_t capacity, uint32_t *total, uint32_t *written);
PSPSTUDIO_API void psp_bench_view_free(psp_bench_view *view);
PSPSTUDIO_API int  psp_live_create(const char *dir, const char *trace,
                                   psp_live_session **out, char *err, uint32_t err_size);
PSPSTUDIO_API int  psp_live_poll(psp_live_session *session, uint64_t now_ms,
                                 psp_live_status *out);
PSPSTUDIO_API int  psp_live_stop(psp_live_session *session, char *err, uint32_t err_size);
PSPSTUDIO_API void psp_live_free(psp_live_session *session);
```

Build details the implementation needs and the sprint now fixes:

- the C ABI lives in its own static library `pspstudio_capi`, so `cmake --install`
  can ship it without the whole C++ surface;
- the consumer target is C source but links C++ code, so it sets
  `LINKER_LANGUAGE CXX` (otherwise the C linker cannot resolve libstdc++);
- `project(... LANGUAGES C CXX)` or `enable_language(C)` is required; no C++
  target changes.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S26-01 | Header, frames and memory views | host | M | S24-04 | **Done** | A C program reads the frames fixture (`iterations=3`, `p50=35`, `p99=36`, `uninstrumented=3`) and the memory fixture (`free_before=786432`, `largest_ok=524288`, `edram_ge_size=2097152`, `edram_me=not_exposed`); a bad path returns `PSP_ERR_PATH` and a message, and a short `size` returns `PSP_ERR_CAPACITY` |
| S26-02 | Counts and benchmark views | host | M | S26-01 | **Done** | Counts fixture yields 2 rows ranked `hot_loop` then `light_loop` with calls 10/40 and ticks 1000/200; bench fixture yields the B01 native row with verdict `pass` and delta 0; capacity 1 writes 1 row, reports `total=2 written=1`, and returns `PSP_ERR_CAPACITY` |
| S26-03 | Live session C API | host | M | S26-02 | **Done** | With a temp directory: poll at t=1000 reports live, at t=3000 stale with age ≥ 1000, after stop stopped; a missing directory returns `PSP_ERR_PATH` from create |
| S26-04 | C consumer, policy and Linux install | host | M | S26-03 | **Done** | `tests/capi_consumer.c` compiles as C11 (with `LINKER_LANGUAGE CXX`) and runs in CTest, exiting nonzero on any value mismatch; `docs/specs/c-abi.md` states version, size-checking, append-only and ownership rules; `cmake --install --prefix` places `pspstudio.h`, `libpspstudio_capi.a` and, when Qt is present, `psp-studio-ui` |
| S26-05 | Record macOS as deferred | host | S | S26-04 | **Done** | Phase 7 table says macOS production front end is deferred with the reason; no claim is made without a build |

## Results

Implemented 2026-12-05:

- `core/include/pspstudio/capi/pspstudio.h` with the structs and status enum
  from this sprint; `core/src/capi/pspstudio.cpp` wraps the existing analysis,
  transport and memory code with `try/catch(...)` at every entry point.
- `tests/capi_consumer.c` is compiled as **C11** (with `LINKER_LANGUAGE CXX`) and
  runs as CTest `capi-consumer`. It checks: version 1; frames fixture
  `iterations=3, p50=35, p99=36`; a short struct returns `PSP_ERR_CAPACITY`; a
  missing path returns `PSP_ERR_PATH` with a message and a null handle; counts
  fixture ranks `hot_loop` then `light_loop` with 10/40 calls and 1000/200 ticks;
  capacity 1 reports `total=2 written=1` and `PSP_ERR_CAPACITY`; memory fixture
  `free_before=786432, largest_ok=524288, edram_ge_size=2097152,
  edram_me=not_exposed`; bench B01 native `pass` with delta 0; live
  live → stale → stopped with an injected clock; a missing watch directory is an
  error.
- `docs/specs/c-abi.md` states the nine rules (size/version, append-only, no C++
  types, no callbacks, error codes, ownership, capacity reporting, symbol
  prefixing, Windows macro untested until Sprint 25).
- `cmake --install --prefix` ships `include/pspstudio/capi/pspstudio.h`,
  `libpspstudio_capi.a`, `libpspstudio_core.a` and the Qt app.
- macOS production front end remains deferred, as the Phase 7 table states.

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
| A C target linking C++ fails without the C++ linker | Build error that looks like a code fault | `LINKER_LANGUAGE CXX` on the consumer target | Resolved |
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
