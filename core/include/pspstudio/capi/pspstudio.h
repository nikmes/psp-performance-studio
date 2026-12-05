#ifndef PSPSTUDIO_CAPI_H
#define PSPSTUDIO_CAPI_H

/*
 * PSP Performance Studio - stable C boundary (version 1).
 *
 * Rules, also stated in docs/specs/c-abi.md:
 *   - every struct starts with `size` and `version`; the caller sets both
 *     before a call, and the library writes only inside `size`;
 *   - structs are append-only; fields are never removed or reordered;
 *   - no C++ types, no exceptions, no callbacks;
 *   - the caller frees each handle exactly once.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PSPSTUDIO_CAPI_VERSION 1u

#if defined(_WIN32) && defined(PSPSTUDIO_CAPI_BUILD)
#define PSPSTUDIO_API __declspec(dllexport)
#elif defined(_WIN32)
#define PSPSTUDIO_API __declspec(dllimport)
#else
#define PSPSTUDIO_API
#endif

typedef enum psp_status {
  PSP_OK = 0,
  PSP_ERR_PATH = -1,
  PSP_ERR_PARSE = -2,
  PSP_ERR_MEMORY = -3,
  PSP_ERR_CAPACITY = -4,
  PSP_ERR_STATE = -5
} psp_status;

typedef enum psp_bench_verdict {
  PSP_BENCH_PASS = 0,
  PSP_BENCH_WARN = 1,
  PSP_BENCH_FAIL = 2,
  PSP_BENCH_MISSING = 3,
  PSP_BENCH_INCOMPARABLE = 4
} psp_bench_verdict;

typedef enum psp_live_state {
  PSP_LIVE_STOPPED = 0,
  PSP_LIVE_LIVE = 1,
  PSP_LIVE_STALE = 2
} psp_live_state;

typedef struct psp_frames_view psp_frames_view;
typedef struct psp_counts_view psp_counts_view;
typedef struct psp_memory_view psp_memory_view;
typedef struct psp_bench_view psp_bench_view;
typedef struct psp_live_session psp_live_session;

typedef struct psp_frames_summary {
  uint32_t size, version;
  uint32_t iterations, malformed, uninstrumented;
  uint32_t p50_us, p99_us;
  uint64_t total_draws;
  uint32_t slowest_index, slowest_us;
} psp_frames_summary;

typedef struct psp_counts_row {
  uint32_t size, version;
  char name[64];
  uint64_t calls, ticks_us;
} psp_counts_row;

typedef struct psp_memory_summary {
  uint32_t size, version;
  uint64_t free_before, free_after, max_block_before, largest_ok, edram_ge_size;
  char edram_me[32];
} psp_memory_summary;

typedef struct psp_bench_row {
  uint32_t size, version;
  char bench[8], adapter[16], window[24];
  uint64_t preswap_us, frame_us;
  int32_t delta_percent;
  uint32_t verdict;
} psp_bench_row;

typedef struct psp_live_status {
  uint32_t size, version;
  uint32_t state;
  uint64_t frames, records, quarantined, age_ms;
} psp_live_status;

PSPSTUDIO_API int psp_capi_version(void);

PSPSTUDIO_API int psp_frames_view_open(const char *path, psp_frames_view **out, char *err,
                                       uint32_t err_size);
PSPSTUDIO_API int psp_frames_view_read(psp_frames_view *view, psp_frames_summary *out);
PSPSTUDIO_API void psp_frames_view_free(psp_frames_view *view);

PSPSTUDIO_API int psp_counts_view_open(const char *path, psp_counts_view **out, char *err,
                                       uint32_t err_size);
PSPSTUDIO_API int psp_counts_view_read(psp_counts_view *view, psp_counts_row *rows,
                                       uint32_t capacity, uint32_t *total, uint32_t *written,
                                       uint32_t *name_truncated);
PSPSTUDIO_API void psp_counts_view_free(psp_counts_view *view);

PSPSTUDIO_API int psp_memory_view_open(const char *path, psp_memory_view **out, char *err,
                                       uint32_t err_size);
PSPSTUDIO_API int psp_memory_view_read(psp_memory_view *view, psp_memory_summary *out);
PSPSTUDIO_API void psp_memory_view_free(psp_memory_view *view);

PSPSTUDIO_API int psp_bench_view_open(const char *results_dir, const char *baseline_dir,
                                      psp_bench_view **out, char *err, uint32_t err_size);
PSPSTUDIO_API int psp_bench_view_read(psp_bench_view *view, psp_bench_row *rows,
                                      uint32_t capacity, uint32_t *total, uint32_t *written);
PSPSTUDIO_API void psp_bench_view_free(psp_bench_view *view);

PSPSTUDIO_API int psp_live_create(const char *dir, const char *trace, psp_live_session **out,
                                  char *err, uint32_t err_size);
PSPSTUDIO_API int psp_live_poll(psp_live_session *session, uint64_t now_ms, psp_live_status *out);
PSPSTUDIO_API int psp_live_stop(psp_live_session *session, char *err, uint32_t err_size);
PSPSTUDIO_API void psp_live_free(psp_live_session *session);

#ifdef __cplusplus
}
#endif

#endif /* PSPSTUDIO_CAPI_H */
